// Proves the examples work and that a hostile or broken mod cannot hurt the server.
#include <chrono>
#include <cstdio>
#include <fstream>
#include "fake_world.hpp"

namespace fs = std::filesystem;
using modhost::Json;

static int failures = 0, checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

struct Server {
  FakeWorld world;
  std::string log;
  modhost::Host host;
  explicit Server(modhost::Limits limits = {}) : host(world, [this](const std::string& m, const std::string& t) { log += m + ": " + t + "\n"; }, limits) {
    world.players["mara"] = {100, {}};
  }
  bool Said(const std::string& text) const { return log.find(text) != std::string::npos; }
};

struct Folder {
  fs::path root;
  Folder() {
    static int n = 0;
    root = fs::temp_directory_path() / ("piratesim_mods_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" + std::to_string(n++));
    Write("base/mod.json", R"({"id":"base","name":"b","version":"1.2.0","api":1})");
    Write("base/data/items.json", R"([{"id":"fish","name":"Fish","weight_kg":1}])");
    Write("base/data/law.json", R"({"limits":{"max_cell_minutes":10,"keep":true}})");
  }
  ~Folder() { std::error_code ec; fs::remove_all(root, ec); }
  void Write(const std::string& path, const std::string& text) const {
    fs::create_directories((root / path).parent_path());
    std::ofstream(root / path, std::ios::binary) << text;
  }
  void Mod(const std::string& id, const std::string& script, const std::string& extra = "") const {
    Write(id + "/mod.json", "{\"id\":\"" + id + "\",\"name\":\"x\",\"version\":\"1.0.0\",\"api\":1,\"server\":[\"main.luau\"]" + extra + "}");
    Write(id + "/main.luau", script);
  }
};

static bool Mentions(const std::vector<std::string>& problems, const std::string& text) {
  for (const auto& p : problems) if (p.find(text) != std::string::npos) return true;
  return false;
}

static void Examples(const fs::path& mods) {
  Server s;
  const auto problems = s.host.Load(mods);
  for (const auto& p : problems) std::printf("  %s\n", p.c_str());
  CHECK(problems.empty());
  if (!problems.empty()) return;
  CHECK(s.host.Order().front().id == "base");
  CHECK(s.host.Content()["items"].contains("example_night_eels:glass_eel"));
  CHECK(s.host.Content()["items"]["net"]["note"] == "Fine enough to hold glass eels");
  CHECK(s.host.Content()["items"]["net"]["name"] == "Fishing net");
  CHECK(s.host.Filter("sale", {{"price", 50}, {"player", "mara"}})["price"] == 45);
  s.host.Emit("fish_caught", {{"player", "mara"}, {"weather", "clear"}, {"night", true}});
  CHECK(s.world.players["mara"].items["example_night_eels:glass_eel"] == 0);
  s.host.Emit("fish_caught", {{"player", "mara"}, {"weather", "fog"}, {"night", true}});
  CHECK(s.world.players["mara"].items["example_night_eels:glass_eel"] == 2);
  s.host.Emit("day_ended", Json::object());
  CHECK(s.Said("has taken 5 silver"));
  const Json saved = s.host.SavedData();
  Server again;
  CHECK(again.host.Load(mods).empty());
  again.host.RestoreSavedData(saved);
  again.host.Filter("sale", {{"price", 100}});
  again.host.Emit("day_ended", Json::object());
  CHECK(again.Said("has taken 15 silver"));
}

static void Sandbox() {
  const char* forbidden[] = {"os.execute('id')", "io.open('/etc/passwd')", "require('x')", "loadstring('return 1')()", "dofile('x')", "debug.getregistry()", "getfenv(0).os.exit()", "package.loadlib('x','y')"};
  for (const char* code : forbidden) {
    Folder f; f.Mod("bad", code); Server s;
    CHECK(Mentions(s.host.Load(f.root), "failed to start"));
  }
  { Folder f; f.Mod("bad", "game.give = nil"); Server s; CHECK(!s.host.Load(f.root).empty()); }
  { Folder f; f.Mod("bad", "string.format = nil"); Server s; CHECK(!s.host.Load(f.root).empty()); }
  {  // one mod's globals are invisible to another
    Folder f; f.Mod("aaa", "secret = 1"); f.Mod("bbb", "assert(secret == nil)"); Server s; CHECK(s.host.Load(f.root).empty());
  }
}

static void Limits() {
  using Clock = std::chrono::steady_clock;
  const auto timed = [](const std::string& body) {
    Folder f; f.Mod("slow", "game.on('tick', function() " + body + " end)");
    f.Mod("steady", "game.on('tick', function() game.log('alive') end)");
    Server s; const auto problems = s.host.Load(f.root); CHECK(problems.empty()); if (!problems.empty()) std::printf("  %s\n%s", body.c_str(), s.log.c_str());
    const auto start = Clock::now();
    s.host.Emit("tick", Json::object());
    CHECK(std::chrono::duration<double>(Clock::now() - start).count() < 0.5);
    CHECK(s.Said("slow: error"));
    CHECK(s.Said("steady: alive"));
    return s.log;
  };
  CHECK(timed("while true do end").find("too long") != std::string::npos);
  timed("while true do pcall(function() while true do end end) end");
  timed("local t = {} while true do t[#t + 1] = string.rep('x', 1e6 + #t) end");
  timed("local function f() return f() + 1 end f()");
  timed("string.find(string.rep('a', 40), string.rep('a?', 40) .. string.rep('a', 41))");
  timed("local c c = coroutine.wrap(function() while true do end end) c()");
  Folder f; f.Mod("noisy", "game.on('tick', function() error('oops') end)"); Server s;
  CHECK(s.host.Load(f.root).empty());
  for (int i = 0; i < 4; ++i) s.host.Emit("tick", nullptr);
  CHECK(s.host.Running("noisy"));
  s.host.Emit("tick", nullptr);
  CHECK(!s.host.Running("noisy"));
}

static void Rules() {
  const auto run = [](const std::string& code, const std::string& extra) {
    Folder f; f.Mod("mm", "game.on('go', function() " + code + " end)", extra); Server s;
    CHECK(s.host.Load(f.root).empty());
    s.host.Emit("go", nullptr);
    return std::pair(s.log, s.world.players["mara"]);
  };
  const std::string inv = ",\"permissions\":[\"inventory\"]", money = ",\"permissions\":[\"money\"]", store = ",\"permissions\":[\"storage\"]";
  CHECK(run("game.give('mara','fish',1)", "").first.find("permission") != std::string::npos);
  CHECK(run("game.pay('mara',10)", inv).second.silver == 100);
  CHECK(run("game.give('mara','fish',3)", inv).second.items["fish"] == 3);
  CHECK(run("assert(game.take('mara','fish',1) == false)", inv).first.empty());
  CHECK(run("assert(game.charge('mara',101) == false) assert(game.charge('mara',40)) assert(game.silver('mara') == 60)", money).first.empty());
  for (const char* n : {"-5", "0", "1.5", "0/0", "1/0", "1e300"})
    CHECK(run(std::string("game.pay('mara',") + n + ")", money).second.silver == 100);
  CHECK(run("game.give('nobody','fish',1)", inv).first.find("no such player") != std::string::npos);
  CHECK(run("game.give('mara','gold_bar',1)", inv).first.find("no such item") != std::string::npos);
  CHECK(run("local t = {} t.t = t game.save('x', t)", store).first.find("refers to itself") != std::string::npos);
  CHECK(run("for i = 1, 100 do game.save('k' .. i, string.rep('x', 100000)) end", store).first.find("full") != std::string::npos);
  CHECK(run("game.save('f', print)", store).first.find("plain data") != std::string::npos);
  CHECK(run("game.call('base','x')", "").first.find("list \"base\" under needs") != std::string::npos);
  {  // a filter that returns rubbish, or breaks, changes nothing
    Folder f; f.Mod("mm", "game.filter('sale', function(s) return 'free' end) game.filter('sale', function(s) s.price = 0 error('x') end)"); Server s;
    CHECK(s.host.Load(f.root).empty());
    CHECK(s.host.Filter("sale", {{"price", 50}})["price"] == 50);
  }
  {  // the game may raise events while a mod is running
    Folder f; f.Mod("mm", "game.on('go', function() game.give('mara','fish',1) end) game.on('given', function() game.log('told') end)", inv); Server s;
    CHECK(s.host.Load(f.root).empty());
    s.world.on_give = [&](const std::string&) { s.host.Emit("given", nullptr); };
    s.host.Emit("go", nullptr);
    CHECK(s.Said("told"));
    s.world.on_give = [&](const std::string&) { s.host.Emit("go", nullptr); };
    s.host.Emit("go", nullptr);
    CHECK(s.Said("stopped the chain"));
  }
}

static void Loading() {
  const auto load = [](const auto& change) { Folder f; change(f); Server s; return s.host.Load(f.root); };
  CHECK(load([](Folder&) {}).empty());
  CHECK(Mentions(load([](Folder& f) { fs::remove_all(f.root / "base"); }), "base mod is missing"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("a_mod", "", ",\"needs\":{\"ghost\":\"1.0.0\"}"); }), "not installed"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("a_mod", "", ",\"needs\":{\"base\":\"1.3.0\"}"); }), "is installed"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("a_mod", "", ",\"needs\":{\"base\":\"2.0.0\"}"); }), "is installed"));
  CHECK(load([](Folder& f) { f.Mod("a_mod", "", ",\"needs\":{\"base\":\"1.1.0\"}"); }).empty());
  CHECK(Mentions(load([](Folder& f) { f.Mod("aa", "", ",\"needs\":{\"bb\":\"1.0.0\"}"); f.Mod("bb", "", ",\"needs\":{\"aa\":\"1.0.0\"}"); }), "needs itself"));
  CHECK(Mentions(load([](Folder& f) { f.Write("m2/mod.json", R"({"id":"m2","name":"x","version":"1.0.0","api":1,"server":["../base/mod.json"]})"); }), "leaves the mod folder"));
  CHECK(Mentions(load([](Folder& f) { f.Write("m2/mod.json", R"({"id":"m2","name":"x","version":"1.0.0","api":99})"); }), "API 99"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("m2", "", ",\"permissions\":[\"everything\"]"); }), "unknown permission"));
  CHECK(Mentions(load([](Folder& f) { f.Write("m2/mod.json", "{ nope"); }), "m2"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("m2", "this is not code"); }), "failed to start"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("m2", ""); f.Write("m2/data/items.json", R"([{"id":"fish"}])"); }), "must start with"));
  CHECK(Mentions(load([](Folder& f) { f.Mod("m2", ""); f.Write("m2/data/patches.json", R"({"items":{"ghost":{"a":1}}})"); }), "does not exist"));
  for (const char* v : {"1.0", "1.0.0.0", "1..0", "a.b.c", "", "1.0.0 ", "999999.0.0"})
    CHECK(Mentions(load([&](Folder& f) { f.Write("m2/mod.json", std::string(R"({"id":"m2","name":"x","api":1,"version":")") + v + "\"}"); }), "must look like"));
  CHECK(Mentions(load([](Folder& f) { f.Write("Bad-Id/mod.json", R"({"id":"Bad-Id","name":"x","version":"1.0.0","api":1})"); }), "lower case"));
  Folder f; f.Mod("m2", ""); f.Write("m2/data/law.json", R"({"limits":{"max_cell_minutes":3}})"); Server s;
  CHECK(s.host.Load(f.root).empty());
  CHECK(s.host.Content()["law"]["limits"]["max_cell_minutes"] == 3 && s.host.Content()["law"]["limits"]["keep"] == true);
}

int main(int argc, char** argv) {
  if (argc < 2) return 2;
  Examples(argv[1]); Sandbox(); Limits(); Rules(); Loading();
  std::printf("%d of %d checks passed\n", checks - failures, checks);
  return failures != 0;
}
