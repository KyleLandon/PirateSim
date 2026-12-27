#pragma once
#include <map>
#include "modhost/modhost.hpp"

// A tiny in-memory game, so mods can be tried without Unreal.
class FakeWorld : public modhost::World {
 public:
  struct Pocket { long long silver = 0; std::map<std::string, long long> items; };
  std::map<std::string, Pocket> players;
  std::function<void(const std::string&)> on_give;

  bool PlayerExists(const std::string& p) override { return players.count(p) > 0; }
  long long CountItem(const std::string& p, const std::string& i) override { return players[p].items[i]; }
  bool ChangeItem(const std::string& p, const std::string& i, long long n) override {
    auto& have = players[p].items[i];
    if (have + n < 0) return false;
    have += n;
    if (on_give && n > 0) on_give(p);
    return true;
  }
  long long Silver(const std::string& p) override { return players[p].silver; }
  bool ChangeSilver(const std::string& p, long long n) override {
    if (players[p].silver + n < 0) return false;
    players[p].silver += n;
    return true;
  }
};
