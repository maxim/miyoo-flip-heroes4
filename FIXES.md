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
| In a town with no free ground around it, the arrow key down closed the game. | The key does nothing there. <!-- Ignore-the-arrow-down-in-a-town-with-no-army --> |
| Losing an army or a hero while you looked at the Kingdom window could close the game. Only somebody else's turn can do that. We made it happen by hand. | The window picks another one. <!-- Keep-the-kingdom-open-when-you-lose-an-army --> |
| If a map had no story, the buttons Pause and Replay on its first page closed the game. All of the game's own maps have one. | They only play the voice. <!-- Play-the-voice-of-a-map-without-a-story --> |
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
| In a siege that you loaded, the bridge of an open gate counted as water. | It's a bridge, as before. <!-- Keep-the-bridge-down-in-a-loaded-siege --> |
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
| A gate in ruins | It still halved the shots that crossed it. | They do their full damage. <!-- Drop-the-cover-of-a-gate-in-ruins --> | The ruins themselves aren't cover, and the same fight had none there after saving and loading it. | Sure |
| The bridge of a citadel or castle | Who stood on it fought as if in the moat, with 25% less melee damage and 20% less defense. | They're dry, until the gate falls and the bridge with it. <!-- Keep-creatures-on-a-lowered-bridge-dry --> | The manual says that of creatures in water, and water never slowed down who walks over the bridge. | Sure |
| Divine Intervention, for the cursed | It ended curses only on the wounded. | On everybody. <!-- Let-Divine-Intervention-end-curses --> | The game does look for a curse on those without a wound, but took the answer the wrong way round. Exorcism gets it right. The description doesn't mention curses. | Fairly sure |
| A second Potion of Immortality | A hero who still had the first one's Guardian Angel could drink another. It did nothing and was gone. | The game says that it's already there, and the hero keeps the potion and the turn. <!-- Refuse-a-second-Potion-of-Immortality --> | It does so for other spells that aren't stronger than what's there. On the map it does for this one too. | Sure |
| Guardian Angel, when a sea monster devours creatures | It raised as many as were left standing. That's often far too many, and nobody if all were devoured. | As many as were devoured, from those who had fallen before. <!-- Let-Guardian-Angel-raise-as-many-as-fell --> | After any other blow it raises as many as fell. | Fairly sure |

### Quick combat

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| The skill Defense, and a town's walls | Defense weakened its own side's blows and protected nobody. Walls did nothing. | Both protect. The computer counts on them too, so it picks other fights, and its turns can take longer. <!-- Let-Defense-protect-in-quick-combat --> | The skill promises protection. Spells in the same fight already worked that way. | Sure |
| Fountains, springs and the Pool of Power | What they gave stayed for good after a quick combat. | It ends with it. <!-- End-boosts-after-a-quick-combat --> | They promise it until the end of the next combat, and other combats did end it. | Sure |
| Armageddon, Plague, Holy Shout and Life Drain | They cost their spell points and the turn, and hurt nobody. | They do their damage. Plague does it once, and Life Drain doesn't heal the caster. <!-- Let-Armageddon-hurt-in-quick-combat --> | The game picked these spells for the damage that it expected from them, and then forgot to do it. | Sure |
| Mass Bless, Mass Slow, Mass Healing and other spells for all of one side | Nobody ever cast them. | They're cast when they're worth more than a blow. Mass Curse and Defender still aren't. <!-- Cast-spells-for-one-side-in-quick-combat --> | The game knows what each is worth and how to cast it. It compared the good for both sides, and with one side untouched that was 0 against 0. | Sure |
| Poison and Retribution | They struck three enemies at once. | They strike one, with three turns' worth of damage. <!-- Poison-one-enemy-at-a-time-in-quick-combat --> | Both have one target, and go on turn after turn. Their number 3 means turns. In other combats the computer multiplies Poison's damage by it. | Poison: fairly sure. Retribution: likely |
| The Phoenix's Rebirth | Phoenixes brought back angels, titans or any other friends with it. | Only themselves. <!-- Keep-Rebirth-to-the-Phoenix-in-quick-combat --> | The spell says that phoenixes return to life, and in other combats it always works on its caster. | Sure |
| The Potion of Immortality, drunk before the battle | The hero died like any other. | The hero comes back at once, a single time, with all hit points. <!-- Heed-the-Potion-of-Immortality-in-quick-combat --> | It promises just that, and that it can be used before a battle. Other combats did it. | Sure |
| Phoenixes who are all killed | They stayed dead. | If they haven't used Rebirth yet, a fifth of them rises, once. <!-- Let-the-Phoenix-rise-again-in-quick-combat --> | Their ability promises it, and other combats did it. But quick combat leaves out many abilities on purpose, such as Regeneration. This one it knew. | Fairly sure |
| Creatures and heroes of the same speed | All of one side moved before the first of the other, and the defender began. | The sides take turns, and the attacker begins. <!-- Take-turns-when-equally-fast-in-quick-combat --> | Other combats do it like that. Quick combat asked the same question, and got the answer the wrong way round. | Sure |

### Armies and heroes

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Dividing a group between two armies | Creatures that you took back could vanish, or replace another group. | They return to where they came from. <!-- Keep-creatures-that-return-from-a-split --> | Within one army they always did. | Sure |
| Heroes in a Sanctuary | When you won a campaign's map, they were lost, with all they carried. | They come along to the next map. <!-- Bring-heroes-along-from-a-Sanctuary --> | Every other place is searched for heroes, and the final score counted them. | Sure |
| Leaving a Sea Sanctuary | If no water beside it was free, the army was lost with its heroes. | It stays inside. <!-- Keep-guests-in-a-Sea-Sanctuary-without-room --> | The Sanctuary on land looks for a place first, and keeps its guests if there's none. | Sure |
| Witch's Hut and Beastmaster's Hut | A skill learned there could complete a class, such as Heretic, but the hero got it only with the next skill from somewhere else. | The hero gets the class at once, and you're told. <!-- Let-huts-that-teach-give-the-class-at-once --> | Altars, schools and seminaries always did that, and so did these huts for the computer's heroes. | Sure |
| The spell Visions | You could cast it again on the same day. It did nothing more, and cost its 2 spell points. | You're told that it's already cast, and it costs nothing. <!-- Refuse-Visions-when-it-s-already-cast --> | Endurance and Pathfinding always refused like that. | Sure |
| Endurance and Pathfinding, when you divide a group | The creatures that you took out lost both spells, but kept the movement from Endurance. Joined again, the whole group could get Endurance once more, as often as you liked. | They keep both, and the spell works once a day. <!-- Keep-spells-on-creatures-that-are-divided --> | They keep everything else that the group had. The spell refuses who already has it, and its potion says once a day. | Sure |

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
| Fountain of Strength, Fountain of Vigor, Pool of Power, Spring of Speed | 20% more damage, 20% more hit points, 2 more speed | 25%, 25% and 3 <!-- Say-what-the-fountains-really-give --> | They cast Strength, Health Boost and Speed, and these spells and their potions say so. | Sure |
| Idol of Fortune | A boost to your luck and morale | To your luck or morale: one of them at each visit, by chance <!-- Say-that-the-Idol-gives-luck-or-morale --> | The draw was made on purpose. The computer's players count half of it, and the Blessing Stone, which gives both, works in another way. | Fairly sure |
| Sea Sanctuary | Nothing about a price | 200 gold per day <!-- Say-what-a-Sea-Sanctuary-costs --> | The Sanctuary on land takes the same, and says so. | Sure |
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
| Buoy | Luck and courage for your next battle | Courage, which is morale <!-- Say-that-the-Buoy-gives-morale-only --> | Nothing shows which was meant. Both of its texts promise luck, but its picture, the computer's players and the rule know only morale. | Open |
| The spell Strength | 25% more melee damage | 25% more damage, for archers too <!-- Say-that-Strength-is-for-archers-too --> | Giant Strength, Dragon Strength and the Fountain of Strength also help both, and say so. | Open |

## Left alone on purpose

| What | Why |
|---|---|
| The spells Slayer and Mass Slayer add 50%, and Giantslayer doubles. | They're two different things. The texts, the damage and the computer's own estimate agree on the 50%. Together they don't add up: who already does double gets nothing from the spell. |
| The True Gryphonheart Blade says that only a Gryphonheart can use it, and anybody can. | In the story only Lysander draws it. But nothing in the game marks a hero as a Gryphonheart, and the blade also lies on a map without him, where nobody could use it. |
| The Ring of Flares | Lists of the game's mistakes say it's wrong. It isn't. It makes spells 2 points cheaper, and says so with a minus that's easy to miss. |
| Artifacts that no map, shop or chest can give, such as the Victory Banner and the Vampiric Amulet | Nobody will ever see what they say. |
| What's only strong, weak or cheap | That's balance, and balance stays as it was. |

More mistakes of the original are known. Each waits until somebody has seen it happen and the game shows what was meant.

## Who found them

[sushi-shi](https://github.com/sushi-shi/homm4-decomp) found most of the mistakes under Restoration. Under Stability it's the two about saved fights, and those about the arrow key, the Kingdom window and maps without a story. [lisu188](https://github.com/lisu188/heroes4k) found the one with the events on a map. Albyx mended the random artifacts and the six dwellings for the original game [long ago](http://heroescommunity.com/viewthread.php3?TID=47470), and Marcel Pawelczyk repairs saves from [Mark of the Tiger](https://github.com/MPSQUARK/HOMM4_SavePatcher). The Equilibris team knew about the Ankh and Angel's Blade. The code of the fixes here was written for this project.
