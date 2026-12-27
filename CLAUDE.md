# PirateSim

Read `Docs/GameBible.md` before design work. Unreal Engine 5.9, C++ first, no binary assets yet.

## Layout
- `Source/Marine`: sailing physics. Plain C++, SI units, no Unreal types. Read `axes.hpp` before touching rotation.
- `Source/PirateSim`: the game. `MarineConversions.h` is the only metre/centimetre boundary.
- `Mods/base/data`: jobs, items, recipes, quests, law. The base game is a mod. Run `python3 Tests/check_content.py` after any change.
- `Source/ModHost`: loads mods and runs their Luau scripts in sandboxes. Plain C++, no Unreal types, not wired into Unreal yet. `ThirdParty` is vendored and unmodified.
- `Tests`: standalone sailing tests, the content check and the speed table tool.

## Rules
- A person decides what is fun. Scripts judge speed, crashes and correctness. Never claim a feel improvement yourself.
- Kyle put art style, world and UI first (Dec 2026). He picked **Salt and Timber** (direction `a`), with fog and storms as the norm and rare bright clear days. Lock one ship plan before modelling. Drafts live in `Docs/Preproduction/`.
- Direction since 26 Dec 2026: a roleplaying game, like FiveM for pirates. See `Docs/Preproduction/roleplay.md`.
- The team's roles are in `.claude/agents/`. Makers never judge their own art; use `blind-critic`.
- Mods come first (Kyle, 26 Dec 2026). Build each new system as base-mod content plus documented events and filters; read `Docs/Modding.md`. If the base mod needs a private shortcut, extend the API instead.
- A mod is untrusted code. Any new `game.` function needs a permission check, input checks and a hostile test in `Tests/mod_tests.cpp`.
- The server owns the ship. Clients send intent only. Test new gameplay with two players.
- Physics and the visible ocean must sample the same waves.
- Change one feel number at a time and record it in `Docs/Playtests.md`.
- Sailing changes must pass the tests below. Never loosen a test to make a change pass; ask first.
- One agent controls the Unreal editor at a time. Other agents write code in their own git worktree.
- Send Unreal MCP calls one at a time, save before bulk edits, and check every result.
- New classes, headers or UPROPERTY changes need a closed editor and a full build, not Live Coding.
- Check 5.9 headers before using an API; most online examples are older.

## Test
```
cmake -S . -B build && cmake --build build --config Release && ctest --test-dir build -C Release --output-on-failure
```
In the editor: Tools > Test Automation > `PirateSim`.
