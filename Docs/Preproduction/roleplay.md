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

Starter content is in `Data/` (jobs, items, recipes, quests). `python3 Tests/check_content.py` proves everything can be obtained and nothing points at a missing item. Numbers are placeholders until people play.

## Tools for roleplay
- **Voice carries by distance:** whisper, talk, shout. Fog and wind cut it down.
- **Strangers are strangers.** You see a description, not a name, until they introduce themselves. They can lie.
- **Papers are real objects:** ship papers, charts, contracts, wanted posters. They can be shown, stolen or forged.
- **Crafting is seen and heard.** You stand at a forge or sawpit where others can walk up, not in a menu anywhere.
- **Quests start stories, not checklists.** Good ones need another player or end in a choice others notice.
- **Hosts can change the rules.** Jobs, items, recipes and quests are plain data files, not code.

## Order of work
1. **A working day (4 friends, one dock).** Reach a wreck, salvage iron, make nails and a repair kit at the bench, fix the ship, get paid. Passes when they start inventing their own roles unprompted.
2. **A small lasting town (16).** Dedicated server, saved characters, distance voice, six jobs, admin tools for kicks, bans and logs.
3. **Law and crime (32).** Harbour Watch, smuggling, cargo checks, fines and holding cells. Then PvP, with rules.
4. **Other people's servers (32+).** Release server files so communities host their own rules.

## Known hard parts
- FiveM started with GTA V's finished city, cars, clothes and animations. We build all of that, so begin with one dock.
- A dedicated Unreal server needs the engine built from source; the launcher version cannot build one.
- Characters matter much more now: faces, clothes and gestures are a new art job.
- Persistent servers need a database, backups, cheat checks and moderators from stage 2.
- An empty roleplay server is dead. Community has to grow alongside the game.
