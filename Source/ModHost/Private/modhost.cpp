#include "modhost/modhost.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>

#include "lua.h"
#include "luacode.h"
#include "lualib.h"

namespace modhost {
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

namespace {

const std::set<std::string> kPermissions = {"inventory", "money", "storage"};
const std::set<std::string> kManifestKeys = {"id",    "name",  "version",     "api",   "authors",
                                             "description", "needs", "permissions", "server"};
constexpr int kMaxDepth = 16;
constexpr int kMaxNodes = 20000;
constexpr int kMaxNesting = 8;             // mods calling mods
constexpr std::size_t kMaxWaiting = 1000;  // events queued at once
constexpr int kMaxChain = 1000;            // events caused by one event

struct Version {
  int major = 0, minor = 0, patch = 0;
};

std::optional<Version> ParseVersion(const std::string& text) {
  int parts[3] = {0, 0, 0}, part = 0, digits = 0;
  for (char c : text) {
    if (c >= '0' && c <= '9' && ++digits <= 5) parts[part] = parts[part] * 10 + (c - '0');
    else if (c == '.' && digits > 0 && part < 2) ++part, digits = 0;
    else return std::nullopt;
  }
  if (part != 2 || digits == 0) return std::nullopt;
  return Version{parts[0], parts[1], parts[2]};
}

// 1.x promises not to break itself. Before 1.0, the middle number carries that promise.
bool Satisfies(const Version& have, const Version& want) {
  if (have.major != want.major) return false;
  if (want.major == 0 && have.minor != want.minor) return false;
  return std::pair(have.minor, have.patch) >= std::pair(want.minor, want.patch);
}

bool ValidId(const std::string& id) {
  if (id.size() < 2 || id.size() > 48 || id[0] < 'a' || id[0] > 'z') return false;
  return std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

bool Inside(const fs::path& folder, const fs::path& file) {
  const fs::path root = fs::weakly_canonical(folder), real = fs::weakly_canonical(file);
  return std::mismatch(root.begin(), root.end(), real.begin(), real.end()).first == root.end();
}

std::string ReadFile(const fs::path& folder, const fs::path& relative, std::size_t limit) {
  const fs::path file = folder / relative;
  if (relative.is_absolute() || !Inside(folder, file)) throw std::runtime_error("path leaves the mod folder: " + relative.generic_string());
  if (!fs::is_regular_file(file)) throw std::runtime_error("missing file: " + relative.generic_string());
  if (fs::file_size(file) > limit) throw std::runtime_error("file is too big: " + relative.generic_string());
  std::ifstream in(file, std::ios::binary);
  std::ostringstream out;
  out << in.rdbuf();
  return out.str();
}

std::string RecordKey(const Json& record) {
  for (const char* field : {"id", "makes"})
    if (record.is_object() && record.contains(field) && record[field].is_string()) return record[field].get<std::string>();
  return {};
}

}  // namespace

struct Host::Mod {
  Manifest manifest;
  Host* host = nullptr;
  lua_State* L = nullptr;
  std::size_t used = 0;
  Clock::time_point deadline = Clock::time_point::max();
  std::map<std::string, std::vector<int>> listeners, filters;
  std::map<std::string, int> exports;
  Json saved = Json::object();
  std::size_t saved_size = 0;
  int errors = 0;
  int guard = 0;       // reference to Api::Guarded, made once so calls never allocate outside protection
  bool busy = false;   // a mod is never entered twice at once
  bool running = false;

  ~Mod() {
    if (L) lua_close(L);
  }

  bool Allowed(const std::string& permission) const {
    return std::find(manifest.permissions.begin(), manifest.permissions.end(), permission) != manifest.permissions.end();
  }

  static void* Allocate(void* self, void* block, std::size_t old_size, std::size_t new_size) {
    auto* mod = static_cast<Mod*>(self);
    if (new_size == 0) {
      mod->used -= old_size;
      std::free(block);
      return nullptr;
    }
    if (new_size > old_size && mod->used + (new_size - old_size) > mod->host->limits_.memory_bytes) return nullptr;
    void* moved = std::realloc(block, new_size);
    if (moved) mod->used += new_size - old_size;
    return moved;
  }

  static void Interrupt(lua_State* L, int gc) {
    if (gc >= 0) return;
    auto* mod = static_cast<Mod*>(lua_callbacks(L)->userdata);
    if (Clock::now() > mod->deadline) luaL_error(L, "took too long and was stopped");
  }

  // Runs the function and arguments on the stack. Never lets a mod's error escape.
  bool Run(int arguments, int results, double budget_ms) {
    const auto outer = deadline;
    const auto mine = Clock::now() + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double, std::milli>(budget_ms));
    deadline = std::min(outer, mine);
    const int status = lua_pcall(L, arguments, results, 0);
    deadline = outer;
    if (status == LUA_OK) {
      errors = 0;
      return true;
    }
    const char* text = lua_tostring(L, -1);
    host->log_(manifest.id, std::string("error: ") + (text ? text : "unknown"));
    lua_pop(L, 1);
    if (++errors >= host->limits_.errors_before_stop && running) {
      running = false;
      host->log_(manifest.id, "stopped after too many errors in a row");
    }
    return false;
  }
};

namespace {

void Push(lua_State* L, const Json& value, int depth = 0) {
  if (depth > kMaxDepth) luaL_error(L, "data is nested too deeply");
  luaL_checkstack(L, 4, "data");
  switch (value.type()) {
    case Json::value_t::boolean: lua_pushboolean(L, value.get<bool>()); break;
    case Json::value_t::number_integer:
    case Json::value_t::number_unsigned:
    case Json::value_t::number_float: lua_pushnumber(L, value.get<double>()); break;
    case Json::value_t::string: {
      const auto& s = value.get_ref<const std::string&>();
      lua_pushlstring(L, s.data(), s.size());
      break;
    }
    case Json::value_t::array: {
      lua_createtable(L, static_cast<int>(value.size()), 0);
      int i = 0;
      for (const auto& item : value) {
        Push(L, item, depth + 1);
        lua_rawseti(L, -2, ++i);
      }
      break;
    }
    case Json::value_t::object:
      lua_createtable(L, 0, static_cast<int>(value.size()));
      for (const auto& [key, item] : value.items()) {
        lua_pushlstring(L, key.data(), key.size());
        Push(L, item, depth + 1);
        lua_rawset(L, -3);
      }
      break;
    default: lua_pushnil(L);
  }
}

Json Pull(lua_State* L, int index, int& nodes, int depth = 0) {
  if (depth > kMaxDepth || ++nodes > kMaxNodes) luaL_error(L, "data is too big or refers to itself");
  luaL_checkstack(L, 4, "data");
  index = lua_absindex(L, index);
  switch (lua_type(L, index)) {
    case LUA_TNIL: return nullptr;
    case LUA_TBOOLEAN: return lua_toboolean(L, index) != 0;
    case LUA_TNUMBER: {
      const double n = lua_tonumber(L, index);
      if (!std::isfinite(n)) luaL_error(L, "numbers must be finite");
      if (n == std::floor(n) && std::abs(n) < 9e15) return static_cast<long long>(n);
      return n;
    }
    case LUA_TSTRING: {
      std::size_t size = 0;
      const char* s = lua_tolstring(L, index, &size);
      return std::string(s, size);
    }
    case LUA_TTABLE: {
      const int length = lua_objlen(L, index);
      Json list = Json::array(), object = Json::object();
      if (length > 0) {
        for (int i = 1; i <= length; ++i) {
          lua_rawgeti(L, index, i);
          list.push_back(Pull(L, -1, nodes, depth + 1));
          lua_pop(L, 1);
        }
        return list;
      }
      lua_pushnil(L);
      while (lua_next(L, index)) {
        if (lua_type(L, -2) != LUA_TSTRING) luaL_error(L, "table keys must be text, or a plain list");
        object[lua_tostring(L, -2)] = Pull(L, -1, nodes, depth + 1);
        lua_pop(L, 1);
      }
      return object;
    }
    default: luaL_error(L, "only plain data can be passed, not a %s", luaL_typename(L, index));
  }
}

Json Pull(lua_State* L, int index) {
  int nodes = 0;
  return Pull(L, index, nodes);
}

}  // namespace

// Everything a mod can call. Adding to this list is a promise to keep it working.
struct Api {
  using Mod = Host::Mod;
  static Mod& Self(lua_State* L) { return *static_cast<Mod*>(lua_callbacks(L)->userdata); }

  static void Need(lua_State* L, const char* permission) {
    if (!Self(L).Allowed(permission)) luaL_error(L, "needs the \"%s\" permission in mod.json", permission);
  }
  static std::string Player(lua_State* L) {
    std::string player = luaL_checkstring(L, 1);
    if (!Self(L).host->world_.PlayerExists(player)) luaL_error(L, "no such player: %s", player.c_str());
    return player;
  }
  static std::string Item(lua_State* L) {
    std::string item = luaL_checkstring(L, 2);
    if (!Self(L).host->HasItem(item)) luaL_error(L, "no such item: %s", item.c_str());
    return item;
  }
  static long long Amount(lua_State* L, int index) {
    const double n = luaL_checknumber(L, index);
    if (!(n >= 1 && n <= 1e9) || n != std::floor(n)) luaL_error(L, "amount must be a whole number from 1 to 1,000,000,000");
    return static_cast<long long>(n);
  }
  static int Keep(lua_State* L, std::map<std::string, std::vector<int>>& where) {
    const std::string name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    if (Self(L).running) luaL_error(L, "register handlers while the script loads, not later");
    where[name].push_back(lua_ref(L, 2));
    return 0;
  }

  static int On(lua_State* L) { return Keep(L, Self(L).listeners); }
  static int Filter(lua_State* L) { return Keep(L, Self(L).filters); }
  static int Export(lua_State* L) {
    const std::string name = luaL_checkstring(L, 1);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    Self(L).exports[name] = lua_ref(L, 2);
    return 0;
  }
  static int Call(lua_State* L) {
    Mod& me = Self(L);
    const std::string id = luaL_checkstring(L, 1), name = luaL_checkstring(L, 2);
    if (!me.manifest.needs.count(id)) luaL_error(L, "list \"%s\" under needs in mod.json before calling it", id.c_str());
    Mod* other = me.host->Find(id);
    if (!other || !other->running || !other->exports.count(name)) luaL_error(L, "%s has no working export called %s", id.c_str(), name.c_str());
    if (me.host->depth_ >= kMaxNesting) luaL_error(L, "mods are calling each other in circles");
    const Json argument = lua_gettop(L) >= 3 ? Pull(L, 3) : Json();
    Json answer;
    std::string problem;
    ++me.host->depth_;
    const bool ok = Invoke(*other, other->exports[name], argument, &answer, me.deadline);
    --me.host->depth_;
    if (!ok) luaL_error(L, "%s failed while running %s", id.c_str(), name.c_str());
    Push(L, answer);
    return 1;
  }

  static int Log(lua_State* L) {
    std::string text = luaL_tolstring(L, 1, nullptr);
    Self(L).host->log_(Self(L).manifest.id, text.substr(0, 1000));
    return 0;
  }
  static int Content(lua_State* L) {
    const Json& all = Self(L).host->content_;
    const std::string kind = luaL_checkstring(L, 1);
    if (!all.contains(kind)) return 0;
    if (lua_isnoneornil(L, 2)) return Push(L, all[kind]), 1;
    const std::string id = luaL_checkstring(L, 2);
    if (!all[kind].contains(id)) return 0;
    return Push(L, all[kind][id]), 1;
  }

  static int Count(lua_State* L) {
    Need(L, "inventory");
    const std::string player = Player(L), item = Item(L);
    return lua_pushnumber(L, static_cast<double>(Self(L).host->world_.CountItem(player, item))), 1;
  }
  static int Give(lua_State* L) { return Move(L, +1); }
  static int Take(lua_State* L) { return Move(L, -1); }
  static int Move(lua_State* L, int sign) {
    Need(L, "inventory");
    const std::string player = Player(L), item = Item(L);
    return lua_pushboolean(L, Self(L).host->world_.ChangeItem(player, item, sign * Amount(L, 3))), 1;
  }
  static int Silver(lua_State* L) {
    Need(L, "money");
    return lua_pushnumber(L, static_cast<double>(Self(L).host->world_.Silver(Player(L)))), 1;
  }
  static int Pay(lua_State* L) { return Money(L, +1); }
  static int Charge(lua_State* L) { return Money(L, -1); }
  static int Money(lua_State* L, int sign) {
    Need(L, "money");
    const std::string player = Player(L);
    return lua_pushboolean(L, Self(L).host->world_.ChangeSilver(player, sign * Amount(L, 2))), 1;
  }

  static std::size_t Size(const std::string& key, const Json& value) {
    return key.size() + value.dump(-1, ' ', false, Json::error_handler_t::replace).size();
  }
  static int Save(lua_State* L) {
    Need(L, "storage");
    Mod& me = Self(L);
    const std::string key = luaL_checkstring(L, 1);
    const Json value = lua_isnoneornil(L, 2) ? Json() : Pull(L, 2);
    const std::size_t before = me.saved.contains(key) ? Size(key, me.saved[key]) : 0;
    const std::size_t after = value.is_null() ? 0 : Size(key, value);
    if (me.saved_size - before + after > me.host->limits_.saved_bytes) luaL_error(L, "saved data is full");
    if (value.is_null()) me.saved.erase(key);
    else me.saved[key] = value;
    me.saved_size = me.saved_size - before + after;
    return 0;
  }
  static int Load(lua_State* L) {
    Need(L, "storage");
    const Json& saved = Self(L).saved;
    const std::string key = luaL_checkstring(L, 1);
    if (!saved.contains(key)) return 0;
    return Push(L, saved[key]), 1;
  }

  // Building the argument and reading the answer can fail too, so both happen inside the guard.
  struct Job {
    const Json* argument;
    Json* answer;
    int function;
  };
  static int Guarded(lua_State* L) {
    auto* job = static_cast<Job*>(lua_tolightuserdata(L, 1));
    lua_getref(L, job->function);
    Push(L, *job->argument);
    lua_call(L, 1, 1);
    if (job->answer) *job->answer = Pull(L, -1);
    return 0;
  }
  static bool Invoke(Mod& mod, int function, const Json& argument, Json* answer, Clock::time_point caller_deadline = Clock::time_point::max()) {
    if (!mod.running) return false;
    if (mod.busy) {
      mod.host->log_(mod.manifest.id, "skipped a handler because the mod was already busy");
      return false;
    }
    Job job{&argument, answer, function};
    const auto outer = mod.deadline;
    mod.deadline = std::min(outer, caller_deadline);
    mod.busy = true;
    lua_getref(mod.L, mod.guard);
    lua_pushlightuserdata(mod.L, &job);
    const bool ok = mod.Run(1, 0, mod.host->limits_.call_ms);
    mod.busy = false;
    mod.deadline = outer;
    return ok;
  }

  static bool Start(Mod& mod) {
    mod.L = lua_newstate(Mod::Allocate, &mod);
    if (!mod.L) return false;
    lua_State* L = mod.L;
    lua_callbacks(L)->userdata = &mod;
    lua_callbacks(L)->interrupt = Mod::Interrupt;
    luaL_openlibs(L);
    const luaL_Reg functions[] = {{"on", On},       {"filter", Filter}, {"export", Export}, {"call", Call},     {"log", Log},
                                  {"content", Content}, {"count", Count},   {"give", Give},     {"take", Take},     {"silver", Silver},
                                  {"pay", Pay},     {"charge", Charge}, {"save", Save},     {"load", Load},     {nullptr, nullptr}};
    luaL_register(L, "game", functions);
    lua_pushinteger(L, kApiVersion);
    lua_setfield(L, -2, "api");
    lua_pop(L, 1);
    lua_pushcfunction(L, Guarded, "handler");
    mod.guard = lua_ref(L, -1);
    lua_pop(L, 1);
    luaL_sandbox(L);        // freezes the libraries and the game table
    luaL_sandboxthread(L);  // gives this mod its own globals; must come before loading its scripts
    for (const std::string& path : mod.manifest.server) {
      const std::string source = ReadFile(mod.manifest.folder, path, mod.host->limits_.script_bytes);
      std::size_t size = 0;
      char* bytecode = luau_compile(source.data(), source.size(), nullptr, &size);
      const std::string label = "@" + path;
      const int bad = luau_load(L, label.c_str(), bytecode, size, 0);
      std::free(bytecode);
      if (bad) {
        mod.host->log_(mod.manifest.id, std::string("error: ") + lua_tostring(L, -1));
        return false;
      }
      if (!mod.Run(0, 0, mod.host->limits_.load_ms)) return false;
    }
    return true;
  }
};

Host::Host(World& world, LogFn log, Limits limits) : world_(world), log_(std::move(log)), limits_(limits) {}
Host::~Host() = default;

Host::Mod* Host::Find(const std::string& id) const {
  for (const auto& mod : mods_)
    if (mod->manifest.id == id) return mod.get();
  return nullptr;
}

bool Host::Running(const std::string& id) const {
  const Mod* mod = Find(id);
  return mod && mod->running;
}

bool Host::HasItem(const std::string& id) const { return content_.contains("items") && content_["items"].contains(id); }

static Manifest ReadManifest(const fs::path& folder, const Limits& limits) {
  const Json j = Json::parse(ReadFile(folder, "mod.json", limits.json_file_bytes));
  if (!j.is_object()) throw std::runtime_error("mod.json must be an object");
  for (const auto& [key, unused] : j.items())
    if (!kManifestKeys.count(key)) throw std::runtime_error("mod.json has an unknown field: " + key);
  Manifest m;
  m.folder = folder;
  m.id = j.at("id").get<std::string>();
  m.name = j.at("name").get<std::string>();
  m.version = j.at("version").get<std::string>();
  m.api = j.at("api").get<int>();
  m.needs = j.value("needs", m.needs);
  m.permissions = j.value("permissions", m.permissions);
  m.server = j.value("server", m.server);
  if (!ValidId(m.id)) throw std::runtime_error("id must be 2 to 48 lower case letters, numbers and _, starting with a letter");
  if (folder.filename() != m.id) throw std::runtime_error("the folder name must match the id \"" + m.id + "\"");
  if (!ParseVersion(m.version)) throw std::runtime_error("version must look like 1.2.3");
  if (m.api != kApiVersion) throw std::runtime_error("made for API " + std::to_string(m.api) + ", this server runs API " + std::to_string(kApiVersion));
  for (const auto& p : m.permissions)
    if (!kPermissions.count(p)) throw std::runtime_error("unknown permission: " + p);
  for (const auto& [id, version] : m.needs)
    if (!ParseVersion(version)) throw std::runtime_error("needs a version like 1.2.3 for " + id);
  return m;
}

void Host::MergeContent(const Manifest& m, std::vector<std::string>& problems) {
  const fs::path data = m.folder / "data";
  if (!fs::is_directory(data)) return;
  std::vector<fs::path> files;
  for (const auto& entry : fs::directory_iterator(data))
    if (entry.path().extension() == ".json" && entry.path().stem() != "patches") files.push_back(entry.path().filename());
  std::sort(files.begin(), files.end());
  const auto read = [&](const fs::path& file) { return Json::parse(ReadFile(m.folder, fs::path("data") / file, limits_.json_file_bytes)); };
  for (const fs::path& file : files) {
    const std::string kind = file.stem().string();
    const Json incoming = read(file);
    if (incoming.is_object()) {
      content_[kind].merge_patch(incoming);
      continue;
    }
    if (!incoming.is_array()) throw std::runtime_error(file.string() + " must be a list or an object");
    if (!content_.contains(kind)) content_[kind] = Json::object();
    for (const Json& record : incoming) {
      const std::string key = RecordKey(record);
      if (key.empty()) problems.push_back(m.id + ": a record in " + file.string() + " has no id");
      else if (m.id != "base" && key.rfind(m.id + ":", 0) != 0) problems.push_back(m.id + ": new id \"" + key + "\" must start with \"" + m.id + ":\". To change an existing one, use patches.json");
      else if (content_[kind].contains(key)) problems.push_back(m.id + ": \"" + key + "\" appears twice in " + kind);
      else content_[kind][key] = record;
    }
  }
  if (!fs::exists(data / "patches.json")) return;
  const Json patches = read("patches.json");
  for (const auto& [kind, records] : patches.items())
    for (const auto& [key, change] : records.items()) {
      if (!content_.contains(kind) || !content_[kind].contains(key)) problems.push_back(m.id + ": cannot patch " + kind + "/" + key + ", it does not exist");
      else if (!change.is_object() || change.contains("id") || change.contains("makes")) problems.push_back(m.id + ": a patch must be an object and cannot change an id");
      else content_[kind][key].merge_patch(change);
    }
}

std::vector<std::string> Host::Load(const fs::path& mods_folder) {
  std::vector<std::string> problems;
  mods_.clear();
  order_.clear();
  content_ = Json::object();
  std::map<std::string, Manifest> found;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(mods_folder, ec)) {
    if (!entry.is_directory() || entry.path().filename().string().starts_with(".")) continue;
    try {
      Manifest m = ReadManifest(entry.path(), limits_);
      found.emplace(m.id, std::move(m));
    } catch (const std::exception& e) {
      problems.push_back(entry.path().filename().string() + ": " + e.what());
    }
  }
  if (ec) problems.push_back("cannot read the mods folder: " + ec.message());
  if (!found.count("base")) problems.push_back("the base mod is missing");

  // Dependencies first, otherwise alphabetical, so every machine gets the same order.
  std::map<std::string, int> state;
  const std::function<void(const std::string&)> visit = [&](const std::string& id) {
    if (state[id] == 2) return;
    if (state[id] == 1) return problems.push_back(id + ": needs itself through other mods");
    state[id] = 1;
    for (const auto& [need, version] : found.at(id).needs) {
      const auto it = found.find(need);
      if (it == found.end()) problems.push_back(id + ": needs " + need + ", which is not installed");
      else if (!Satisfies(*ParseVersion(it->second.version), *ParseVersion(version))) problems.push_back(id + ": needs " + need + " " + version + ", but " + it->second.version + " is installed");
      else visit(need);
    }
    state[id] = 2;
    order_.push_back(found.at(id));
  };
  if (found.count("base")) visit("base");
  for (const auto& [id, unused] : found) visit(id);

  for (const Manifest& m : order_) {
    try {
      MergeContent(m, problems);
    } catch (const std::exception& e) {
      problems.push_back(m.id + ": " + e.what());
    }
  }
  if (!problems.empty()) return problems;

  for (const Manifest& m : order_) {
    auto mod = std::make_unique<Mod>();
    mod->manifest = m;
    mod->host = this;
    try {
      if (!Api::Start(*mod)) problems.push_back(m.id + ": its script failed to start");
    } catch (const std::exception& e) {
      problems.push_back(m.id + ": " + e.what());
    }
    mods_.push_back(std::move(mod));
  }
  if (problems.empty())
    for (auto& mod : mods_) mod->running = true;
  return problems;
}

void Host::Emit(const std::string& event, const Json& data) {
  if (waiting_.size() >= kMaxWaiting) return log_("host", "too many events at once, dropped " + event);
  waiting_.emplace_back(event, data);
  if (depth_ > 0) return;  // a mod caused this, so it is told after the current work is done
  for (int handled = 0; !waiting_.empty(); ++handled) {
    if (handled >= kMaxChain) {
      waiting_.clear();
      return log_("host", "events kept causing more events, stopped the chain at " + event);
    }
    const auto [name, value] = std::move(waiting_.front());
    waiting_.pop_front();
    ++depth_;
    for (auto& mod : mods_)
      if (const auto it = mod->listeners.find(name); it != mod->listeners.end())
        for (int f : it->second) Api::Invoke(*mod, f, value, nullptr);
    --depth_;
  }
}

Json Host::Filter(const std::string& name, Json value) {
  ++depth_;
  for (auto& mod : mods_)
    if (const auto it = mod->filters.find(name); it != mod->filters.end())
      for (int f : it->second) {
        Json next;
        if (!Api::Invoke(*mod, f, value, &next)) continue;
        if (next.type() == value.type()) value = std::move(next);
        else log_(mod->manifest.id, "error: filter \"" + name + "\" must return the same kind of value it was given");
      }
  --depth_;
  return value;
}

Json Host::SavedData() const {
  Json all = Json::object();
  for (const auto& mod : mods_)
    if (!mod->saved.empty()) all[mod->manifest.id] = mod->saved;
  return all;
}

void Host::RestoreSavedData(const Json& data) {
  for (auto& mod : mods_)
    if (data.contains(mod->manifest.id) && data[mod->manifest.id].is_object()) {
      mod->saved = data[mod->manifest.id];
      mod->saved_size = 0;
      for (const auto& [key, value] : mod->saved.items()) mod->saved_size += Api::Size(key, value);
    }
}

}  // namespace modhost
