# What's mended in Heroes IV

Every fix to the game itself and to [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4), which runs it. There are two levels:

- **[Stability](#stability):** the game no longer crashes, freezes or loses a save, and it draws, listens and runs as it should. The rules stay the original's.
- **[Restoration](#restoration):** rules, numbers and texts that now match what was meant. You can [leave these out](https://github.com/maxim/miyoo-flip-heroes4#without-the-restorations).

Where does a fix belong? Think of a game that's never interrupted and never loaded. If it would play by different rules, it's a restoration. If not, it's stability.

There's no third level. Something that only makes the game better balanced stays out.

Saves are the same with and without either level. What's added for the Miyoo Flip, such as buttons, panels and large text, isn't a fix and is described [in the README](https://github.com/maxim/miyoo-flip-heroes4#what-it-adds).

## Stability

### Starting and playing

| Before | Now |
|---|---|
| Starting a map could close the game, if it drew one of 18 artifacts at random. In Bandits of the Rifen Maze that was one start in ten. | The map starts, with that artifact on it. <!-- Name-the-models-of-18-random-artifacts --> |
| The castle of a town with six ordinary dwellings closed the game when you opened it to recruit. | It opens, and shows all six. <!-- Open-the-castle-of-a-town-with-six-dwellings --> |
| If the last step of a walk led into a battle, and losing that battle lost the whole game, the game crashed. | You see that you've lost, and get back to the menu. <!-- Survive-losing-the-game-in-the-middle-of-a-step --> |
| Very rarely, the game crashed or froze while a battle opened or ended. It's made for computers with one processor. | It keeps count of what its parts share, also when they run at the same time. <!-- Count-shared-objects-and-texts-atomically --> |
| ReHoMM4 on Linux could crash at the start, or freeze for good while you walked. Its own check for hangs did it. | That check can no longer get in the way. <!-- Sample-stalled-threads-without-unwinding-them --> |
| ReHoMM4 on Linux would close at the ninth small error in a row, even if the game had dealt with the first eight. This is from reading the code. Nobody has seen it happen. | Errors that were dealt with don't count. <!-- Linux-forget-a-fault-the-game-has-handled --> |
| ReHoMM4 reported a hang when a window simply had nothing new to show. | It only reports real ones. <!-- Don-t-take-a-still-screen-for-a-hang --> |

### Getting stuck

| Before | Now |
|---|---|
| In the campaign map Mark of the Tiger, the last orange trolls could buy their way out of a battle. They turned up in a town that you can't reach, and the map could no longer be won. | Those trolls fight on. Nobody else's escape changes. <!-- Keep-Mark-of-the-Tiger-winnable --> |

### Saves

| Before | Now |
|---|---|
| A game saved during a fight in a Coliseum of Might or Magic closed the game when you loaded it. | It loads. So do old saves like that. <!-- Load-games-saved-in-a-coliseum-s-fight --> |
| After loading, events on a map that take morale, luck or creatures gave a lot instead. A loss of 1 morale became a gain of 255. | They take what they should. <!-- Keep-the-sign-of-a-map-s-events --> |
| In a battle that you loaded, the bonuses of a dead hero went on, and the ground under a creature didn't count. | Both are as in a battle that was never saved. <!-- Work-out-the-bonuses-of-a-loaded-fight --> |
| If the power went out while the game was saving, the old save could be lost as well. | The old one stays until the new one is complete. This comes with the Flip's part. |

### Screen and keys

| Before | Now |
|---|---|
| The list of new games could mark one map and start another. | It starts the one that's marked. <!-- New-game-list-mark-the-map-that-will-start --> |
| On a busy computer, a quick Alt+S did nothing, and a quickly typed name lost its last letter. | Keys are read in the order you press them. <!-- Read-keys-in-the-order-Windows-does --> |

### Speed

| Before | Now |
|---|---|
| On a slow processor, battles ran in slow motion. The game painted them up to 255 times a second, and the screen shows 60. | It paints once for each picture you see. <!-- Paint-a-battle-once-for-each-picture-shown --> |
| Battles stood still for a moment before each creature's turn. | The pause is shorter. The computer makes the same choices. <!-- Think-faster-before-a-creature-s-turn --> |
| Drawing creatures took most of the time in big battles. | It's faster, and the picture is the same. <!-- Draw-the-game-s-sprites-natively --> |
| A slow processor also rested when it was already late. | It only rests when it's early. <!-- Skip-the-pause-of-a-loop-that-is-behind --> |
| Preparing each picture for the screen pushed the game out of a small processor's memory. | It hardly takes any. The colors are the same. <!-- Convert-16-bit-pictures-without-a-table --> |
| The computer's players took long to find their ways on the map. | They take 12 to 26% less work, with the same moves. This comes with the Flip's part. |
| Building ReHoMM4 took four minutes longer than it had to. | That step takes four seconds. <!-- Translate-the-game-in-seconds-not-minutes --> |

## Restoration

Each one says how we know what was meant, and how sure that is:

- **Sure:** the game says so itself, and nothing in it says otherwise.
- **Fairly sure:** similar things in the game all point the same way.
- **Likely:** most of the evidence does, but not all.
- **Open:** nobody can tell. The effect stays as it always was, and only the text changed, so that it's true.

Numbers are corrected in every language, words only in English.

### Battles

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Armageddon | It was free. | It costs 12 spell points. <!-- Make-Armageddon-cost-its-spell-points --> | The spell book asks for 12. Every other spell for an area takes its cost. | Sure |
| Two attacks | The second strike was dropped if the enemy couldn't strike back, such as when stunned, frozen or blinded. | It always comes. <!-- Strike-twice-at-who-can-t-strike-back --> | The ability promises two attacks without any condition, and two shots always came. | Sure |
| Magic Mirror | It also threw back your own side's Inferno or Fireball. | Only the enemy's. <!-- Let-Magic-Mirror-spare-its-own-side --> | It promises that for hostile spells. With spells for one target it always asked whose they were. | Sure |
| Chaos Ward | It didn't help against the burn of a Fire Shield. | It halves it. <!-- Halve-Fire-Shield-for-Chaos-Ward --> | It promises half of all Chaos damage. The game looked for it on the wrong one of the two. | Sure |

### Quick combat

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| The skill Defense, and a town's walls | Defense weakened its own side's blows and protected nobody. Walls did nothing. | Both protect. The computer counts on them too, so it picks other fights, and its turns can take longer. <!-- Let-Defense-protect-in-quick-combat --> | The skill promises protection. Spells in the same fight already worked that way. | Sure |
| Fountains, springs and the Pool of Power | What they gave stayed for good after a quick combat. | It ends with it. <!-- End-boosts-after-a-quick-combat --> | They promise it until the end of the next combat, and other combats did end it. | Sure |

### Armies and heroes

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Dividing a group between two armies | Creatures that you took back could vanish, or replace another group. | They return to where they came from. <!-- Keep-creatures-that-return-from-a-split --> | Within one army they always did. | Sure |
| Heroes in a Sanctuary | When you won a campaign's map, they were lost, with all they carried. | They come along to the next map. <!-- Bring-heroes-along-from-a-Sanctuary --> | Every other place is searched for heroes, and the final score counted them. | Sure |

### Artifacts that work differently now

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Angel's Blade | Its promise of 50% more damage against Death was empty. | Your creatures do that damage, in melee and from afar. Not in quick combat. <!-- Let-Angel-s-Blade-work-against-Death-creatures --> | The blade has the effect and its number, and the computer counts on it. | Sure |
| Mayhem Staff | It strengthened all Chaos spells that do damage, but not Fireball. | Fireball too. <!-- Let-the-Mayhem-Staff-strengthen-Fireball --> | It promises all of them, and this was the only one missing. | Sure |
| Ankh of Life, for a hero without Resurrection | It resurrected 10%. | 20%, as Basic Resurrection does. <!-- Let-three-artifacts-act-as-the-Basic-skill --> | It promises the Basic skill, and the rest of the game counts it as that. | Sure |
| Necklace of Charm, for a hero without Charm | 5% | 15%, as Basic Charm. <!-- Let-three-artifacts-act-as-the-Basic-skill --> | The same. | Sure |
| Statesman's Medal, for a hero without Diplomacy | 10% | 30%, as Basic Diplomacy. <!-- Let-three-artifacts-act-as-the-Basic-skill --> | The same. | Sure |
| Badge of Courage | It protected creatures from fear, but no heroes. | Heroes too. <!-- Let-the-Badge-of-Courage-protect-heroes --> | It promises that for everybody on your side. The four other artifacts that protect from a spell do it for heroes. | Fairly sure |
| Ring of Speed | It sped up creatures and the hero who wears it. | The other heroes too. <!-- Let-the-Ring-of-Speed-help-all-heroes --> | It promises that for everybody on your side, and heroes weren't forgotten, since the wearer got it. | Fairly sure |
| Greatsword | 12.5 attack | 13, as it says. <!-- Give-the-Greatsword-the-attack-that-it-promises --> | An official patch raised six weapons like it to what they said, and missed this one. | Fairly sure |
| Breeze the Falcon | 1 more scouting | 2, as it says. <!-- Let-Breeze-the-Falcon-see-as-far-as-it-promises --> | The plain Telescope gives 1 and the Viewing Crystal 2, and the falcon is rarer than both. | Fairly sure |

### Texts that are true now

What these do is the same as ever.

| | It said | It does, and says now | How we know | How sure |
|---|---|---|---|---|
| Wand of Fireballs | It begins a combat with 8 spell points. | 6 <!-- Say-how-much-two-wands-begin-with --> | All wands begin with the cost of their spell, rounded up to an even number. | Sure |
| Wand of Healing | It begins a combat with 2 spell points. | 4 <!-- Say-how-much-two-wands-begin-with --> | The same. | Sure |
| Ankh of Life, for a hero with Resurrection | 5% more | 10% more <!-- Say-how-much-the-Ankh-of-Life-adds --> | The Statesman's Medal had the same mistake, and an official patch corrected its text. | Sure |
| The ability Giantslayer, and the Halflings who have it | Extra damage to creatures of the fourth level | Double damage <!-- Say-that-Giantslayer-doubles-the-damage --> | The sword Giant Slayer gives a hero the same ability, and says double. | Sure |
| Arrow of Slaying | The hero gets the Slayer ability for ranged attacks. That sounds like the spell Slayer, which adds 50%. | The hero's ranged attacks do double damage to creatures of the fourth level. <!-- Say-that-the-Arrow-of-Slaying-doubles-the-damage --> | It gives Giantslayer, for the hero alone. But version 1.1 promised 50%. | Likely |
| David's Sling | Your creatures do 50% more damage from afar to the fourth level. | 100% more <!-- Say-what-David-s-Sling-does-to-the-fourth-level --> | It gives Giantslayer too. But it has said 50% since version 1.1. | Likely |
| Flaming Sword | 30 fire damage, and 3 more for each level | 40, and 4 more <!-- Say-how-much-fire-the-Flaming-Sword-does --> | The Thunder Hammer has the same ratio of ten to one. Both numbers moved together, which looks like a change that the text missed. | Likely |
| Adamantine, Dwarven and Steadfast Shield, Crusader's Mace, Sword of the Gods, Axe of Legends, Helm of Command, Ring of Protection, Warlord's Ring | A bonus for creatures and heroes | For creatures only <!-- Say-who-gains-by-twelve-artifacts --> | Five other shields had the same wrong word, and an official patch corrected it. | Fairly sure |
| Cape of Protection | A bonus for creatures and heroes | For creatures only <!-- Say-who-gains-by-twelve-artifacts --> | The same, but the cape is less like those shields. | Likely |
| Mind Shield | It protects creatures. | It protects heroes too. <!-- Say-who-gains-by-twelve-artifacts --> | So do all others against a spell. | Fairly sure |
| Mullich's Helm | Morale and speed for creatures and heroes | Morale for all, speed for creatures only <!-- Say-who-gains-by-twelve-artifacts --> | Nothing shows which was meant. | Open |
| Dragon Scale Shield | 30% defense for creatures | 25% <!-- Say-how-much-the-Dragon-Scale-Shield-protects --> | The Steadfast Shield gives 30% and nothing else. This one resists fire as well, so less may be right. | Open |
| Logbook of the Master Sailor | 25% more movement at sea, and 20% attack and defense there for a hero with Seamanship | 50%, and the 20% with or without the skill <!-- Say-what-the-Logbook-of-the-Master-Sailor-does --> | Nothing shows which was meant. | Open |
| Potion of Strength | More melee damage | More damage, for archers too <!-- Say-that-the-Potion-of-Strength-is-for-archers-too --> | Giant Strength and Dragon Strength also help both, and say so. | Open |

## Left alone on purpose

| What | Why |
|---|---|
| The spells Slayer and Mass Slayer add 50%, and Giantslayer doubles. | They're two different things. The texts, the damage and the computer's own estimate agree on the 50%. Together they don't add up: who already does double gets nothing from the spell. |
| The True Gryphonheart Blade says that only a Gryphonheart can use it, and anybody can. | In the story only Lysander draws it. But nothing in the game marks a hero as a Gryphonheart, and the blade also lies on a map without him, where nobody could use it. |
| The Ring of Flares | Lists of the game's mistakes say it's wrong. It isn't. It makes spells 2 points cheaper, and says so with a minus that's easy to miss. |
| The spell Strength and its fountain say melee damage, and help archers too. | Not decided yet. |
| Artifacts that no map, shop or chest can give, such as the Victory Banner and the Vampiric Amulet | Nobody will ever see what they say. |
| What's only strong, weak or cheap | That's balance, and balance stays as it was. |

More mistakes of the original are known. Each waits until somebody has seen it happen and the game shows what was meant.

## Who found them

[sushi-shi](https://github.com/sushi-shi/homm4-decomp) found most of the mistakes under Restoration, and the two about saved fights. [lisu188](https://github.com/lisu188/heroes4k) found the one with the events on a map. Albyx mended the random artifacts and the six dwellings for the original game [long ago](http://heroescommunity.com/viewthread.php3?TID=47470), and Marcel Pawelczyk repairs saves from [Mark of the Tiger](https://github.com/MPSQUARK/HOMM4_SavePatcher). The Equilibris team knew about the Ankh and Angel's Blade. The code of the fixes here was written for this project.
