# Roleplay direction (Kyle, 26 Dec 2026)

Kyle's words: "make it more of like a roleplaying game. like imagine FiveM from GTAV but for pirates. We can create crafting, quests, items, etc."

**In one line:** live a life in Hangmoor, a harbour city the sea is leaving behind. Pick a trade, make a name, crew a ship, break the law or enforce it.

Everything below that Kyle did not say is a proposal until he agrees.

## What changes
| Before | Now |
|---|---|
| The voyage is the game; the city is a lobby | The city is the game; voyages are one way to make a living |
| Four-person session on a private sea | One lasting server that people come back to |
| Progress is ship fittings | Progress is money, property, reputation and who you know |
| The game provides the story | Players provide it; the game gives them tools and reasons |

## What stays
Salt and Timber look, Hangmoor, the Swallow, real sailing with a crew, the brigantine, the interface. The Long Pull and the other voyages become big server events. A failed trip still costs all its loot and a ship repair. No fighting between players yet.

## The engine of the economy
The sea drops, new wrecks appear, salvagers strip them, crafters turn scrap into parts, and ships wear out using those parts. No trade can do everything alone, so people have to talk. Server-made jobs pay little; other players pay well.

Starter content is in `Mods/base/data` (jobs, items, recipes, quests). `python3 Tests/check_content.py` proves everything can be obtained and nothing points at a missing item. Numbers are placeholders until people play.

## Tools for roleplay
- **Voice carries by distance:** whisper, talk, shout. Fog and wind cut it down.
- **Strangers are strangers.** You see a description, not a name, until they introduce themselves. They can lie.
- **Papers are real objects:** ship papers, charts, contracts, wanted posters. They can be shown, stolen or forged.
- **Crafting is seen and heard.** You stand at a forge or sawpit where others can walk up, not in a menu anywhere.
- **Quests start stories, not checklists.** Good ones need another player or end in a choice others notice.
- **Hosts can change the rules.** Mods are supported from the first system, not added later. See `Docs/Modding.md`.

## Cops and robbers (Kyle, 26 Dec 2026)
Kyle's words: "a cops and robber style system, where the Government is hunting the pirates. like Cops from GTA5. the Government can have its own hierarchy and roleplaying systems."

**The conflict:** the sea uncovers wrecks and land. The Tide Office says all of it belongs to the state and sells permits. Crews who take it anyway are pirates. Both sides have a point, so good people can end up on either.

- Data: `Mods/base/data/factions.json` (branches, ranks, crew roles) and `Mods/base/data/law.json` (wanted levels, crimes, limits).
- **Heat needs a witness.** Officers know only what was seen or proved: a description, then a face, a name, a ship.
- **The chase is the show.** Signal, run, hide in fog, get boarded, get searched. Cold blue-white lamps mean the law; amber means everyone else.
- **Capture, not killing.** Fines, seized cargo, a short cell, an impounded ship. Never a deleted ship.
- **Officers have a career:** rank, warrants, patrols, court, and the temptation of bribes.
- **Guard against abuse:** separate Court, logged actions, a cap on officers, computer patrols in quiet hours.
- Cannon fights and killing between players still wait for the PvP stage.

## The full set (Kyle, 26 Dec 2026)
Kyle's words: "we would need store owners, fisherman, fishing guild, restaurant owners and workers, just take everything that GTA5 RP has and lets add it to our systems."

`Docs/Preproduction/systems.json` lists every GTA RP system with our version, its stage and what it depends on. `Mods/base/data/businesses.json` holds what players can own and who they hire. `Mods/base/data/guilds.json` holds the four guilds. We take the ideas, never anyone's code, names, maps or art.

Real jobs need real demand: food must matter to crews, shops hold only goods someone made, and computer-run keepers fill gaps at worse prices when the town is quiet.

## Order of work
Do not start a stage until the one before it has passed with real players.

1. **The Run (4 friends, two ships, one cove, one dock).** Two smuggle a cargo home, two hunt them from a cutter. Fog, lamps, a chase, a boarding hook, a search. No cannons, no saving. Then swap sides. Passes when both sides want another go unprompted.
2. **A working dock (4 to 8).** Salvage, fish, craft, cook, trade, repair. Passes when players split into jobs without being told.
3. **A living town (16).** Dedicated server, saved characters, coin, shops, taverns, guilds, medics, messages. Passes when strangers come back on their own the next day.
4. **Law and crime (32).** Full Tide Office, court, cells, crews with territory, contraband, robberies, housing.
5. **Everyone's city (32+).** Elections, PvP, events, and server files so communities host their own rules.

## Known hard parts
- FiveM started with GTA V's finished city, cars, clothes and animations. We build all of that, so begin with one dock.
- A dedicated Unreal server needs the engine built from source; the launcher version cannot build one.
- Characters matter much more now: faces, clothes and gestures are a new art job.
- Persistent servers need a database, backups, cheat checks and moderators from stage 2.
- An empty roleplay server is dead. Community has to grow alongside the game.
