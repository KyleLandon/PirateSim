# PirateSim game bible

**Feeling (Kyle, Dec 2026):** sailing around and having adventures with a crew, more realistic than the cartoonish pirate games. The world, characters and names are fully original.

**Pitch:** A giant whirlpool is swallowing the sea, and you and your crew sail a ship you love to islands no one has ever walked on, before the water comes back.

**Look (Kyle's pick, 26 Dec 2026):** Salt and Timber. Realistic, weathered, true proportions. Fog and storms are the everyday mood; clear days break through in bright blue. Details in `Docs/Preproduction/directions.json`, direction `a`.

**Structure (Kyle, 26 Dec 2026):** multiplayer. Players gather in a main city, group up and sail out on adventures together. It may grow towards an MMO later. Plan in `Docs/Preproduction/multiplayer.json`.

## The loop
Spot a sail, use the wind to catch it, fight, board, split the loot, slip home, refit. Then go after something bigger.

## What it should feel like
1. **The wind is the opponent.** Winning a chase comes from choosing a better angle, not a faster ship.
2. **The ship has weight.** You plan a turn before you need it.
3. **Every job matters.** Helm, sails and guns are all worth doing.
4. **Danger is readable.** When you lose, you know why.

## Decided
- First person throughout.
- One ship, done well: a 24 m two-masted brigantine with a big spoked wheel on a raised stern deck. It replaces the 8 m test sloop.
- Losing a voyage costs all of that trip's loot and ship repairs, never the ship.
- No PvP for now. It is wanted later, so do not rule it out.
- Real sailing rules, with a crew that covers the fiddly parts. Automatic sail trim is on until you take over.
- Co-op first, not solo with an AI crew. The host's machine owns the ship for now.
- The world is invented, not the historical Caribbean. The sea is draining into a giant whirlpool.

## Still open (Kyle decides)
- Is banked silver safe after a failed voyage? (Suggested: yes, plus a free patch job so nobody gets stuck.)

## Milestones
| # | Name | You can | Passes when |
|---|---|---|---|
| 1 | Under Way | Walk the deck, take the helm, sail three buoys | Players want another lap without being asked |
| 2 | Broadside | Load and fire one cannon at a drifting target | Players time shots with the roll |
| 3 | The Chase | Hunt a merchant that flees using the same wind | Players talk about the wind to explain a win |
| 4 | Boarding and loot | Board, take cargo, sail it home | The full loop works in greybox |
| 5 | Vertical slice | One island, one port, one enemy, real art and sound | Strangers finish it and ask what is next |

## Not now
MMO servers, open world, ship classes, crafting, factions, character customisation. The city and the whirlpool are designed now but built after one voyage is fun with friends.

## Limits
- 60 fps on the Alienware laptop, not just the 5090.
- Bought assets cannot go in a public repo. Make it private before adding any.
