# Modding PirateSim

**The base game is a mod.** Jobs, items, recipes, quests and laws live in `Mods/base` and load through the same door as everyone else's. If the base game cannot do something without a private shortcut, the API is missing something.

Status: API 1 is a draft. Content and server scripts work in the standalone host and its tests. They are **not connected to Unreal yet**.

## Make one
```
Mods/my_mod/
  mod.json              who you are and what you need
  data/items.json       new things (also jobs, recipes, quests, guilds, businesses)
  data/patches.json     changes to things that already exist
  server/main.luau      what your mod does
```
```json
{
  "id": "my_mod", "name": "My mod", "version": "1.0.0", "api": 1,
  "needs": { "base": "0.1.0" },
  "permissions": ["inventory"],
  "server": ["server/main.luau"]
}
```
- The folder name must match the id. New content ids start with your id: `my_mod:eel`. That is how two mods can both add an eel.
- Change existing content with `patches.json`: `{"items": {"fish": {"weight_kg": 2}}}`. If two mods patch the same field, the later one in the load order wins.
- Many mods need no script at all.

Check it before sharing: `build/modcheck Mods`. Two working examples are in `Mods/example_*`.

## Script API
Scripts are written in [Luau](https://luau.org), the typed Lua dialect. If you have written a FiveM script, you will recognise it.

| Call | Does | Permission |
|---|---|---|
| `game.on(event, fn)` | Runs `fn` when something happens | |
| `game.filter(name, fn)` | Lets you change a value before it is used. Return it | |
| `game.export(name, fn)`, `game.call(mod, name, data)` | Share functions with other mods. List them under `needs` | |
| `game.content(kind, id)` | Reads merged content | |
| `game.log(text)` | Writes to the server log | |
| `game.count / give / take(player, item, amount)` | Items | `inventory` |
| `game.silver / pay / charge(player, amount)` | Money | `money` |
| `game.save(key, value)`, `game.load(key)` | Data your mod keeps between restarts | `storage` |

`give`, `take`, `pay` and `charge` return false and change nothing if they cannot be done.
Events so far, for trying things out: `fish_caught`, `day_ended`. Filters: `sale`. The real list is written as each system is built; every new system must ship with its events.

## Safety
- Each mod runs in its own sandbox: no files, no network, no other mod's variables. Data between mods is copied.
- Limits per mod: 32 MB of memory, 20 ms per handler, 1 MB of saved data. A mod that errors five times in a row is stopped. The others keep going.
- A server does not start with a broken mod list. It says what is wrong instead.
- The server decides everything. A mod asks the game to move an item; the game says yes or no.
- The game must still check whatever a filter returns. A mod can be wrong or greedy.
- No native code in mods, ever. A compiled plugin could do anything to a player's computer.

## Promises
- API 1 keeps working until API 2, and both are supported for a while.
- Mods target the API in `mod.json`, never engine internals.

## Later, in this order
1. Connect the host to the Unreal server and base the first real system on it.
2. Reload a mod without restarting; server list and automatic download, with file checks.
3. Interface mods: client scripts in the same sandbox. They can draw and ask, never decide.
4. Models, sounds and maps through a mod kit. Danger: an Unreal package can contain Blueprint logic, which our sandbox does not control. Allow only a fixed list of asset types, and treat community packages as untrusted.
5. A place to share mods, with reports and takedowns.

## Licences
- Luau and nlohmann/json are MIT. Their licences are in `ThirdParty/`.
- This repository has no licence of its own yet, so nobody can legally reuse it. Kyle decides. Suggested: MIT for the mod API, base content, examples and docs.
- Read the current Unreal EULA before shipping any mod kit based on the editor. It changed with 5.9 in December 2026.
