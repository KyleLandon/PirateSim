#pragma once
// Loads mods, merges their content and runs their server scripts in sandboxes.
// Plain C++20 with no Unreal types, so it can be tested without the editor.
// The API that mod authors see is documented in Docs/Modding.md.

#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "json.hpp"

namespace modhost {

using Json = nlohmann::json;

inline constexpr int kApiVersion = 1;

// The game implements this. It is the only way a mod can touch the world.
class World {
 public:
  virtual ~World() = default;
  virtual bool PlayerExists(const std::string& player) = 0;
  virtual long long CountItem(const std::string& player, const std::string& item) = 0;
  // Returns false, and changes nothing, when it cannot be done.
  virtual bool ChangeItem(const std::string& player, const std::string& item, long long amount) = 0;
  virtual long long Silver(const std::string& player) = 0;
  virtual bool ChangeSilver(const std::string& player, long long amount) = 0;
};

struct Limits {
  std::size_t memory_bytes = 32u << 20;  // per mod
  double call_ms = 20.0;                 // longest one handler may run
  double load_ms = 500.0;                // longest a script may take to start
  std::size_t script_bytes = 1u << 20;
  std::size_t json_file_bytes = 8u << 20;
  std::size_t saved_bytes = 1u << 20;    // saved data per mod
  int errors_before_stop = 5;            // in a row
};

struct Manifest {
  std::string id, name, version;
  int api = 0;
  std::map<std::string, std::string> needs;
  std::vector<std::string> permissions, server;
  std::filesystem::path folder;
};

class Host {
 public:
  using LogFn = std::function<void(const std::string& mod, const std::string& text)>;

  Host(World& world, LogFn log, Limits limits = {});
  ~Host();
  Host(const Host&) = delete;
  Host& operator=(const Host&) = delete;

  // Reads every folder in `mods_folder`. Returns the problems found; if there
  // are any, nothing is started, so a server never runs half a mod list.
  std::vector<std::string> Load(const std::filesystem::path& mods_folder);

  const std::vector<Manifest>& Order() const { return order_; }
  // Kind ("items", "recipes", "law"...) to merged content. Lists are keyed records.
  const Json& Content() const { return content_; }

  // Tells every listening mod that something happened. Safe to call from World.
  void Emit(const std::string& event, const Json& data);
  // Passes a value through every filter in load order. A broken filter is skipped.
  Json Filter(const std::string& name, Json value);

  bool Running(const std::string& mod) const;
  Json SavedData() const;
  void RestoreSavedData(const Json& data);

  struct Mod;  // one sandbox, private to the implementation

 private:
  friend struct Api;
  Mod* Find(const std::string& id) const;
  void MergeContent(const Manifest& manifest, std::vector<std::string>& problems);
  bool HasItem(const std::string& id) const;

  World& world_;
  LogFn log_;
  Limits limits_;
  std::vector<Manifest> order_;
  std::vector<std::unique_ptr<Mod>> mods_;
  Json content_ = Json::object();
  std::deque<std::pair<std::string, Json>> waiting_;
  int depth_ = 0;
};

}  // namespace modhost
