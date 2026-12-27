# PirateSim game bible

**Feeling (Kyle, Dec 2026):** sailing around and having adventures with a crew, more realistic than the cartoonish pirate games. The world, characters and names are fully original.

**Pitch (draft, awaiting Kyle's OK):** The sea is draining away, and you and your crew sail a ship you love to islands no one has ever walked on, before the water comes back.

Art style, world and UI are being decided before more goes into the game. See `Docs/Preproduction/`.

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
- Real sailing rules, with a crew that covers the fiddly parts. Automatic sail trim is on until you take over.
- Built so co-op works from the start: the host's machine owns the ship.

## Still open (Kyle decides)
- Solo with an AI crew first, or co-op first?
- Real Caribbean around 1715, or an invented sea?
- How harsh is losing: lose the ship, the cargo, or just time?

## Milestones
| # | Name | You can | Passes when |
|---|---|---|---|
| 1 | Under Way | Walk the deck, take the helm, sail three buoys | Players want another lap without being asked |
| 2 | Broadside | Load and fire one cannon at a drifting target | Players time shots with the roll |
| 3 | The Chase | Hunt a merchant that flees using the same wind | Players talk about the wind to explain a win |
| 4 | Boarding and loot | Board, take cargo, sail it home | The full loop works in greybox |
| 5 | Vertical slice | One island, one port, one enemy, real art and sound | Strangers finish it and ask what is next |

## Not now
Open world, ship classes, crafting, factions, multiplayer servers, character customisation, story.

## Limits
- 60 fps on the Alienware laptop, not just the 5090.
- Bought assets cannot go in a public repo. Make it private before adding any.
