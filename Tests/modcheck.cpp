// modcheck <mods folder> [merged output file]
// Loads a mod folder exactly as a server would and says what is wrong with it.
#include <cstdio>
#include <fstream>
#include "fake_world.hpp"

int main(int argc, char** argv) {
  if (argc < 2) return std::puts("usage: modcheck <mods folder> [merged.json]"), 2;
  FakeWorld world;
  modhost::Host host(world, [](const std::string& mod, const std::string& text) { std::printf("  [%s] %s\n", mod.c_str(), text.c_str()); });
  const auto problems = host.Load(argv[1]);
  for (const auto& p : problems) std::printf("PROBLEM  %s\n", p.c_str());
  if (!problems.empty()) return 1;
  std::puts("Load order:");
  for (const auto& m : host.Order()) {
    std::printf("  %s %s", m.id.c_str(), m.version.c_str());
    for (const auto& p : m.permissions) std::printf("  +%s", p.c_str());
    std::puts("");
  }
  if (argc > 2) std::ofstream(argv[2]) << host.Content().dump(1);
  std::puts("OK");
}
