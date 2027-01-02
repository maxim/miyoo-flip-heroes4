# What's mended in Heroes IV

Every fix to the game itself and to [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4), which runs it. There are two levels:

- **[Stability](#stability):** the game no longer crashes, freezes or loses a save, and it draws, listens and runs as it should. The rules stay the original's.
- **[Restoration](#restoration):** rules, numbers and texts that now match what was meant. You can [leave these out](https://github.com/maxim/miyoo-flip-heroes4#without-the-restorations).

Where does a fix belong? Think of a game that's never interrupted and never loaded. If it would play by different rules, it's a restoration. If not, it's stability.

There's no third level. Something that only makes the game better balanced stays out.

Saves work with and without either level, and in the original game. What the original forgets to save is kept behind the end of the file, where only these fixes look. What's added for the Miyoo Flip, such as buttons, panels and large text, isn't a fix and is described [in the README](https://github.com/maxim/miyoo-flip-heroes4#what-it-adds).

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
| If you chose Cancel in front of the next map of a campaign, the map that you had just won was lost. The game went back to the main menu without a word, and had saved nothing. | It asks first, as it does in the middle of a map. If you say no, you're back in front of the next map. <!-- Ask-before-a-campaign-victory-is-thrown-away --> |
| Very rarely, the game crashed or froze while a battle opened or ended. It's made for computers with one processor. | It keeps count of what its parts share, also when they run at the same time. <!-- Count-shared-objects-and-texts-atomically --> |
| ReHoMM4 on Linux could crash at the start, or freeze for good while you walked. Its own check for hangs did it. | That check can no longer get in the way. <!-- Sample-stalled-threads-without-unwinding-them --> |
| ReHoMM4 on Linux could, very rarely, close in the first moment of a start, without a word. The part that syncs your saves asked for the time of day while the game was still changing settings that both of them read. Under stress it happened once in thousands of starts. | It waits until they're all set. <!-- Sync-saves-once-all-settings-are-made --> |
| ReHoMM4 on Linux would close at the ninth small error in a row, even if the game had dealt with the first eight. This is from reading the code. Nobody has seen it happen. | Errors that were dealt with don't count. <!-- Linux-forget-a-fault-the-game-has-handled --> |
| ReHoMM4 reported a hang when a window simply had nothing new to show. | It only reports real ones. <!-- Don-t-take-a-still-screen-for-a-hang --> |

### Getting stuck

| Before | Now |
|---|---|
| In the campaign map Mark of the Tiger, the last orange trolls could buy their way out of a battle. They turned up in a town that you can't reach, and the map could no longer be won. | Those trolls fight on. Nobody else's escape changes. <!-- Keep-Mark-of-the-Tiger-winnable --> |
| Smoke, thrown from far away at the very edge of a battlefield, could leave the battle standing still for good. We made it happen by hand. | The next one acts. <!-- Go-on-after-smoke-that-finds-no-room --> |

### Saves

| Before | Now |
|---|---|
| A game saved during a fight in a Coliseum of Might or Magic closed the game when you loaded it. | It loads. So do old saves like that. <!-- Load-games-saved-in-a-coliseum-s-fight --> |
| After loading, events on a map that take morale, luck or creatures gave a lot instead. A loss of 1 morale became a gain of 255. | They take what they should. <!-- Keep-the-sign-of-a-map-s-events --> |
| In a battle that you loaded, the bonuses of a dead hero went on, and the ground under a creature didn't count. | Both are as in a battle that was never saved. <!-- Work-out-the-bonuses-of-a-loaded-fight --> |
| In a siege that you loaded, the bridge of an open gate counted as water. | It's a bridge, as before. <!-- Keep-the-bridge-down-in-a-loaded-siege --> |
| If the power went out while the game was saving, the old save could be lost as well. | The old one stays until the new one is complete. This comes with the Flip's part. |
| An army that you had sent to sleep was awake after loading. | It sleeps on. <!-- Keep-notes-behind-the-end-of-a-saved-game --> <!-- Let-an-army-sleep-on-after-loading --> |
| After loading, an event or a Quest Gate under your army happened once more when you closed the army's window. Most events go away once they have happened, so this takes one that stays. | It doesn't happen again until you come back to it. This helps old saves too. <!-- Set-off-an-event-under-an-army-only-once --> |
| After loading, the score forgot the battles and quests from before, and that somebody had cheated. That took up to 168 points. | It counts all of them. <!-- Count-the-whole-score-after-loading --> |
| After loading, you no longer knew how many creatures wait in the dwellings that you had been to. | You do. <!-- Remember-the-dwellings-that-were-seen --> |
| Windmills, Woodcutter's Cottages and places like them draw a week ahead what they bring. After loading and saving again, they drew anew. | They bring what they had drawn. For windmills, this helps old saves too. <!-- Keep-what-a-week-brings-after-loading --> |
| Wandering armies and guards can attack you after the last player's turn. If you saved in such a fight, the next day began wrong after loading. Its events never came, caravans were a day late, there was no automatic save and no word about a new month, and armies that had already moved moved again. | The day begins as always. In old saves too, but there the armies still move again. <!-- Begin-the-day-after-a-loaded-night-fight --> |
| After loading, the computer's players thought that no ground is rough, so they saw no worth in Pathfinding. | They know it as before. <!-- Remember-rough-ground-after-loading --> |
| An army can leave a battle by Town Gate, while the creatures that it summoned fight on. If you saved then, loading lost the army, and its heroes became prisoners. | It has escaped, with the losses that it had. <!-- Keep-an-army-that-left-by-Town-Gate --> |
| A full disk or memory card closed the game at the end of the turn, when it saved by itself. The older automatic save was gone as well. | The game says that it couldn't save, and goes on. The older one stays. <!-- Survive-a-full-disk --> |
| A full disk or memory card could empty the list of high scores. From then on, the game closed at the end of every map. | The old list stays. One that's already empty or cut off is replaced by a new one. <!-- Survive-a-full-disk --> |

### Screen and keys

| Before | Now |
|---|---|
| The list of new games could mark one map and start another. | It starts the one that's marked. <!-- New-game-list-mark-the-map-that-will-start --> |
| On a busy computer, a quick Alt+S did nothing, and a quickly typed name lost its last letter. | Keys are read in the order you press them. <!-- Read-keys-in-the-order-Windows-does --> |
| Where the processor draws the game, as on handhelds, ReHoMM4 enlarged its picture in the blurriest way, even if you had chosen another. | Bicubic and Sharp bicubic work there as well. <!-- Enlarge-the-picture-with-a-bicubic-filter --> |

### Speed

| Before | Now |
|---|---|
| On a slow processor, battles ran in slow motion. The game painted them up to 255 times a second, and the screen shows 60. | It paints once for each picture you see. <!-- Paint-a-battle-once-for-each-picture-shown --> |
| Battles stood still for a moment before each creature's turn. | The pause is shorter. The computer makes the same choices. <!-- Think-faster-before-a-creature-s-turn --> |
| Drawing creatures took most of the time in big battles. | It's faster, and the picture is the same. <!-- Draw-the-game-s-sprites-natively --> |
| A slow processor also rested when it was already late. | It only rests when it's early. <!-- Skip-the-pause-of-a-loop-that-is-behind --> |
| Preparing each picture for the screen pushed the game out of a small processor's memory. | It hardly takes any. The colors are the same. <!-- Convert-16-bit-pictures-without-a-table --> |
| When two things moved far apart, the game sent the picture between them to the graphics chip again. | Where the processor draws the game, it can send the changes separately. The picture stays the same. <!-- Send-distant-changes-separately --> |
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
| Battlefields in the snow | There were never any logs or trunks. | There are a few, and they stand in the way like others. <!-- Let-logs-lie-in-the-snow --> | The table for battlefields wants them, and misspells their name. The game has pictures for them. | Sure |
| Smoke at the edge of the battlefield | Near three of the edges it cost the spell points, or the Vial of Blinding Smoke, and no smoke came. | You can't choose these places. <!-- Refuse-Smoke-where-its-cloud-has-no-room --> | The cloud needs that much room, and without it the game itself drops it. | Fairly sure |
| Berserk, on those who shoot first | If their first shot killed the enemy before it could answer, they stayed berserk, and went for the nearest one again. | It ends with their attack. <!-- End-Berserk-after-a-deadly-first-shot --> | The spell says that it lasts until its target attacks. After any other attack it did end. | Sure |
| Shooters who are stunned, frozen or blinded by the answer to their first shot | Their second shot came all the same. | It doesn't. <!-- Drop-the-second-shot-of-a-stunned-shooter --> | Stun says that its target can't act. In melee the second strike never came then. | Sure |
| Steal Enchantment and Steal All Enchantments | They could pick a spell that the enemy can't lose, from an artifact for example. Your side got a copy, and the enemy kept it. | They pick one that can be taken. <!-- Steal-only-enchantments-that-the-enemy-loses --> | They promise to remove the spell from the enemy. The game also asked for this before it let you cast them, but not when it picked. | Sure |
| Sorrow on a Crusader, or on a hero with the Harmonic Chainmail | It gave them the worst morale there is. | They keep the best. <!-- Keep-the-morale-of-Crusaders-under-Sorrow --> | Crusaders always have maximum morale, says their class, and the mail grants Mirth. A Bard, who has the same with luck, kept it under Misfortune. | Sure |
| A hero who wins a battle with less than one percent of the hit points, and gains a level with it | The hero had none left, and was out of action like somebody who was beaten. | One is left. <!-- Keep-the-last-hit-point-over-a-new-level --> | At a new level, the game means to keep the share of hit points that a hero has. It was only rounded down to nothing. | Fairly sure |
| Wands of a hero who leaves with Town Gate | They weren't filled again, and could be empty in the next battle. | They're full, as after any other battle. <!-- Fill-the-wands-of-heroes-who-escaped --> | Each wand says how many spell points it begins every combat with. | Sure |
| The spell that's ready in a hero's next turn | After Fire Ring, Teleport, Martyr and Quicksand, it was still the one before. | It's the one that you cast last. <!-- Keep-four-more-spells-ready-after-casting --> | The game's own list of spells marks these four as well. | Sure |
| Advanced Pathfinding in battle | It helped the hero no more than Basic. | Hard ground costs 0.5 less, as on the map. <!-- Let-Advanced-Pathfinding-count-in-battle --> | That's what the skill promises. Basic is 0.25, and was right. | Sure |
| An enemy who surrenders | The results said that the enemy had fled. | They say that the enemy surrenders, and how much gold you get. <!-- Say-when-an-enemy-surrenders-and-for-how-much --> | The game has this text, with a place for the gold, and never showed it. | Sure |
| Resurrection, when it's strong enough for all the dead | The line of help promised one more than there were: 3 for 2 dead ones. | It gives the right number. <!-- Promise-as-many-as-Resurrection-brings-back --> | Just as many as were dead came back. The game always added one for a last creature with only some of its hit points, also when there was none. | Sure |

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
| The Sword of Swiftness | It gave no further attack. | It does, here and when the computer weighs a fight. <!-- Strike-twice-with-the-Sword-of-Swiftness --> | It promises an extra melee attack to its hero. All else that heroes' own artifacts can do counted, such as First Strike. | Fairly sure |
| The Catapult | It did half the damage to enemies far away, and at the beginning all are far away. | It does all of it at any distance. <!-- Let-the-Catapult-shoot-far-in-quick-combat --> | Its ability Siege Capable takes away every penalty for shots, and in other combats it did. The Crossbowman and the Ballista, who have No Range Penalty, never had the penalty. | Sure |

### Armies and heroes

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Dividing a group between two armies | Creatures that you took back could vanish, or replace another group. | They return to where they came from. <!-- Keep-creatures-that-return-from-a-split --> | Within one army they always did. | Sure |
| Heroes in a Sanctuary | When you won a campaign's map, they were lost, with all they carried. | They come along to the next map. <!-- Bring-heroes-along-from-a-Sanctuary --> | Every other place is searched for heroes, and the final score counted them. | Sure |
| Leaving a Sea Sanctuary | If no water beside it was free, the army was lost with its heroes. | It stays inside. <!-- Keep-guests-in-a-Sea-Sanctuary-without-room --> | The Sanctuary on land looks for a place first, and keeps its guests if there's none. | Sure |
| Witch's Hut and Beastmaster's Hut | A skill learned there could complete a class, such as Heretic, but the hero got it only with the next skill from somewhere else. | The hero gets the class at once, and you're told. <!-- Let-huts-that-teach-give-the-class-at-once --> | Altars, schools and seminaries always did that, and so did these huts for the computer's heroes. | Sure |
| The spell Visions | You could cast it again on the same day. It did nothing more, and cost its 2 spell points. | You're told that it's already cast, and it costs nothing. <!-- Refuse-Visions-when-it-s-already-cast --> | Endurance and Pathfinding always refused like that. | Sure |
| Endurance and Pathfinding, when you divide a group | The creatures that you took out lost both spells, but kept the movement from Endurance. Joined again, the whole group could get Endurance once more, as often as you liked. | They keep both, and the spell works once a day. <!-- Keep-spells-on-creatures-that-are-divided --> | They keep everything else that the group had. The spell refuses who already has it, and its potion says once a day. | Sure |
| The spell Mass Healing on the map | It took its spell points and did nothing when only a dead hero had wounds. | The game says that nobody needs it, and it costs nothing. <!-- Refuse-Mass-Healing-for-the-dead --> | It always refused like that when nobody was wounded. It can't wake the dead. | Sure |
| Tired creatures in another army | When rested ones of their kind joined them and took them home, all could walk a bit further than before. | They only get back what the step has cost them. <!-- Keep-the-tired-tired-when-others-join-them --> | Whoever joins takes the lower movement of the two, in every other case. | Sure |
| Joining two groups of the same creatures | What weakened a group, such as bad morale for a week, was gone when it was put onto a healthy one. The other way around it stayed. | It stays either way. <!-- Keep-what-weakens-creatures-that-join --> | It shouldn't matter which of the two you pick up. What strengthens only one group is lost either way, as before. | Fairly sure |
| The buttons that move a whole army | A dead hero without movement stayed behind. | They come along, and have as much movement as before. <!-- Let-armies-take-along-their-dead-heroes --> | Carried over by hand they never needed any. | Sure |
| Creatures in the hand while a whole army is moved by a key | They could vanish when you let them go. | They go back to their place first. <!-- Put-back-who-is-in-the-hand-first --> | Nobody else ever vanishes there. | Sure |
| The window of an army | Attack, defense, speed, luck and morale counted the skills and artifacts of dead heroes. | Only those of the living. <!-- Leave-the-dead-out-of-an-army-s-numbers --> | A battle counts only the living. | Sure |
| Advanced Stealth | Experience from armies that you pass unseen came from two squares away in the north and west, and only from one in the south and east. | From two squares on every side. <!-- Let-Stealth-learn-from-armies-all-around --> | The square begins two squares before the hero and was meant to end two after. | Fairly sure |

### Maps and campaigns

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| A fight in an event of a map | Whoever won it got nothing, or was punished as if they had lost. In the campaign map Strait of the Lost Pandora, the box with 100,000 gold stayed empty. | The winner gets what the event promises. Events that were written the other way round, or reward both sides, work as before. <!-- Pay-what-an-event-promises-for-a-won-fight --> | Each such event has one part for a victory and one for a defeat, and the game notes how the fight ended. But it always took the second part. | Sure. Which events are the other way round is fairly sure |
| The difficulty, and what the computer's players earn | On 20 of the 70 campaign maps, some or all of your enemies earned the same on every level. All of the Chaos campaign was like that. | It changes that of all of them, from 75% on the lowest level to 200% on the highest. Players on your side still earn the normal amount. <!-- Apply-the-difficulty-to-every-enemy-s-income --> | The game notes which teams have a human player, to leave those out. Then it looks up the wrong team. | Sure |
| Creatures on the map beside a random hero | The difficulty changed their number twice. On the highest level there were nine times as many, and on the lowest fewer than half. | It does so once, as everywhere: three times as many, or two thirds. Only new games change. <!-- Count-the-difficulty-once-beside-a-random-hero --> | All other creatures on the map feel it once. These were only set up twice because random heroes wait for the others. | Sure |
| Quest Gates | Their quest stayed in the log for ever, even after you had brought what they ask for and passed. It didn't count for the score. | When you pass, the quest is done. An army without the thing is still refused, and told why. <!-- Finish-the-quest-of-a-gate-that-lets-you-pass --> | The gate has a text for a finished quest, and it could never show. Other quests are marked as done. | Sure |
| Events of a hero that are meant to come once | What a map tells or gives when a certain hero wins or loses a battle came again after every battle. | It comes once. <!-- Let-an-event-of-a-hero-come-only-once --> | The event removes itself. That works for armies, towns and mines, but here the game only forgot its own copy. | Sure |
| Heroes who start in a random town | Nobody looked after that town, so a hero's Nobility did nothing for it until they came in again. | They look after it from the first day. Only new games change. <!-- Let-heroes-govern-the-random-town-they-start-in --> | When the random town becomes a real one, the game lets its heroes visit the new one. But they still counted as busy with the old one, which was gone. | Fairly sure |
| A random dwelling that belongs to a player from the start | It had guards, who kept its own player out. The map Jester's Revenge has one. | It has none. Only new games change. <!-- Free-a-player-s-random-dwelling-of-its-guards --> | Dwellings get guards if they belong to nobody, and this one wasn't told its owner until later. | Fairly sure |
| Taverns in a campaign | They could offer a hero with the name and face of one who had come along with you from the map before. | They offer others first. Maps that you've already started don't change. <!-- Count-the-heroes-who-come-along-to-a-map --> | The game counts who is on a map so that nobody turns up twice. It left out those who come along. | Fairly sure |
| A Blacksmith on the map | It could sell a weapon that the map forbids. | It only sells those that are allowed. Only new games change. <!-- Keep-forbidden-weapons-out-of-the-Blacksmith-s --> | The game does ask the map about everything that it sells. For the weapon, it asked about another thing with the same number. | Sure |
| The skills to choose from with a new level | A primary skill with much left to learn came up far more often than one with little. | The game first draws one of the hero's primary skills, and then a skill that belongs to it. This goes for the computer's heroes too. <!-- Draw-new-skills-as-the-game-meant-to --> | It always made the first draw, and looked up which one it was. Then it forgot it, and drew from all of them. | Fairly sure |

### Places and towns

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Barbarian's Camp and the four other lodges | The dialog showed 2 more movement, and the army got none that day. | It gets them at once, as on each of the next days. <!-- Let-lodges-give-their-movement-at-once --> | The dialog says so. The Stables use the same function and did give theirs at once. | Sure |
| Stables, Rally Flag and lodges | They said “(no benefit)” for as long as anything was left of the last visit, and helped anyway. | They only say it on the day of the visit. Later the whole time begins again, and they tell you. <!-- Say-when-Stables-and-lodges-help-again --> | The dialog of the same visit counts the full time. | Sure |
| A tavern on the map | Its next hero often came on the morning after you hired one. | The next one comes a week after the hiring. <!-- Count-a-tavern-s-week-from-the-hiring --> | The dialog promises it in another seven days, and the tavern in a town counts like that. | Sure |
| Magic Universities, and the schools in towns | Dead heroes could learn there, for 2,000 gold. | Only the living can, for the computer too. <!-- Keep-dead-heroes-out-of-schools --> | At other places that teach, the dead learn nothing. The university turns away an army that has only dead heroes. | Sure |
| Magic Wells, gardens and springs | They said that they help when only a dead hero had room for spell points, and then gave nothing. | They say that they have no benefit. <!-- Ask-only-the-living-whether-a-well-helps --> | The visit itself leaves the dead out. | Sure |
| Artifacts in a new Lair, and in some Crypts, Ivory Towers and temples that have grown for long | One was missing: a new Lair had 2. | It has 3, worth 3,000 instead of 2,500. Most other banks are the same as ever. <!-- Give-banks-the-artifacts-of-their-table --> | The bank's table says 3. The game takes a cheap artifact away to put a better one there, and then looked for it with a comparison the wrong way round, so it never found any. | Fairly sure |
| One-Way Portal | Who scrolled through its exits and then closed the dialog was sent through anyway. | The army stays. <!-- Stay-when-a-One-Way-Portal-is-closed --> | It stayed if you hadn't scrolled. | Sure |
| Governors of towns | Who was named for a second town, and refused because it had a better one, lost the first town too. | They keep the first. <!-- Keep-governors-whom-another-town-refuses --> | The dialog only says that the other town keeps its better governor. Who just visits a town never leaves another for it. | Fairly sure |
| Great Library | Only its own town had all spells at once. Your other Institutes of Magic had to wait until something was built there. | All have them at once, also when you conquer one of these towns. <!-- Open-the-Great-Library-s-spells-everywhere --> | It promises that all your Institutes of Magic work as if at level 5. | Sure |
| Festival of Life | Creatures grew 25% faster in all your towns. | In all your Strongholds. <!-- Keep-the-Festival-of-Life-to-Strongholds --> | It says so. The other Grail buildings for one kind of town help only that kind. | Sure |
| Blacksmiths and Conservatories | You can look at your army from there. Whoever you dismissed meanwhile was still shown, and what you bought for them cost its gold and was lost. | You see who's left, and buy for one of them. <!-- Show-who-is-left-in-the-army-at-a-smith --> | The shop in a town looks at the army again. | Sure |
| Abandoned mines | You were told that you have no heroes when the computer's army took one without any. | You're told only about your own armies. <!-- Tell-only-you-that-your-army-has-no-heroes --> | Ordinary mines and towns ask whose army it is first. | Sure |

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

### Sounds and pictures

| | Before | Now | How we know | How sure |
|---|---|---|---|---|
| Signs, shipyards, ferries and shrines | Each had the sound of another one. | Each has its own. <!-- Give-signs-shrines-and-shipyards-their-sounds --> | The sounds are named after them. | Sure |
| Mines near your army | About half of them fell silent after you had heard them once. | You always hear them. <!-- Let-mines-be-heard-on-both-sides --> | Nothing else tells the two sides apart, and after a new start the same mine could be heard again. | Sure |
| An abandoned gold mine or alchemist's lab, the dwelling of the water elementals, and the Sapphire of Health | They were silent. | They have their sounds. <!-- Find-four-sounds-under-their-misspelled-names --> | The game's files have a sound for each of them, under a name that's spelled differently. | Sure |
| The music after the end of a turn | That from before the turn came back, even if your first army stands on other ground, or the game is over. | The music of the new turn, or of the main menu, goes on. <!-- Let-the-new-turn-s-music-play-on --> | The game starts it, and a moment later the old one replaced it. | Sure |
| A hero who drinks a Potion of Immortality | The flask was that of an Acid potion. | It has its own, a grey one. <!-- Give-the-Potion-of-Immortality-its-own-flask --> | The flask is in the game's files and nothing else uses it. It has the name that this potion had before. | Fairly sure |
| Morale and luck in a creature's window during a fight | The two pictures were always neutral. | They show what it has. <!-- Show-a-creature-s-mood-in-a-fight --> | The numbers beside them, and the same pictures in the window of an army | Sure |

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
| The spell Displacement | It moves the target 2 yards. | Up to 8 feet <!-- Say-what-Displacement-and-Quicksand-really-do --> | That's 2 feet more than 2 yards. Nothing shows which was meant. | Open |
| The spell Quicksand | The size depends on the level of the caster. | 20 square feet, and more with Meditation <!-- Say-what-Displacement-and-Quicksand-really-do --> | The game's own list of spells gives it no growth by level, and the line that shows while you cast it has always had the right number. | Fairly sure |
| Fifteen levels of skills, such as Advanced Wizardry and Master Healing | They are needed for a level of another skill, such as Master Order Magic. | Nothing about it <!-- Correct-what-fifteen-skills-promise --> | That level needs another one, and its text says which. All other sentences like these agree with what the game asks for. | Fairly sure |
| Grandmaster Melee | It divides the defense of enemy creatures by 4. | By 6 <!-- Correct-what-fifteen-skills-promise --> | Master Melee already divides by 4, and each level does more than the one before. | Fairly sure |
| Creatures for sale, in the windows of a town | Three times the movement that they have in combat | The same as in combat, such as 9 for a bandit <!-- Show-the-true-numbers-of-creatures-for-sale --> | The window of a creature in combat, the spells and the artifacts all count such steps. | Fairly sure |
| The window that sells one kind of creature | 1 less attack or defense, for 31 creatures | The same as in all other windows <!-- Show-the-true-numbers-of-creatures-for-sale --> | The numbers have fractions, and only this window cut them off. | Sure |
| The growth in the window with all of a town's creatures | Sometimes 1 less, with a governor who has Nobility | What comes <!-- Round-the-shown-growth-as-the-town-does --> | The town's own window had it right. | Sure |
| Cartographer's Tower | How fine the view is, like the lookout towers | What the Cartographer does for you, or that it is done already <!-- Show-the-Cartographer-s-own-texts --> | Both texts are in the game's files, under this tower's name. | Sure |
| Trading Post | Its own name, twice | Its name, and how to trade <!-- Explain-trading-at-the-Trading-Post --> | The marketplace of a town has the same window, with the explanation in that place. | Fairly sure |
| A caravan that finds no route | "No route from" where it goes "to" where it starts | The other way round <!-- Name-a-missing-route-s-towns-in-order --> | The texts for an open route and those for hired creatures have it right. | Sure |
| Magic Well, Fountain of Magic, Magician's Pool and Lake of the Scarlet Swan | They raise your spell points to a part of the maximum. | By that part <!-- Say-that-magic-wells-add-their-spell-points --> | The hero remembers how much the day has brought, and a second such place adds only what it has on top. | Fairly sure |
| Sulfur Vein, if you have too little | 20 wood | 10 <!-- Say-how-much-wood-a-Sulfur-Vein-costs --> | Its other text says 10, and so did this one in the first version. | Sure |
| The class Summoner | 20 more experience points of creatures each day | 10 more <!-- Say-how-much-the-Summoner-calls-for --> | It counts as one more level of Summoning, and that gives 10. Nothing shows which was meant. | Open |
| The ability Terror, and the Nightmares who have it | The enemy loses one turn. | Two turns <!-- Say-how-long-Terror-lasts --> | They cast the spell Terror, and the spell says two. | Sure |
| The ability Regeneration | It heals all wounds at the end of each turn. | 50 damage, when the turn comes. Heroes heal 20, and 2 more per level. <!-- Say-how-much-Regeneration-heals --> | For Trolls, with 45 hit points, 50 is all. For Dark Champions, with 200, it isn't, and their own text only says that wounds fade rapidly. Nothing shows which was meant. | Open |
| Evil Eyes | They cast Magic Leech, among others. | Not that one, but Cancellation, Cowardice and Forgetfulness <!-- Say-which-spells-Evil-Eyes-cast --> | Nothing shows which was meant. | Open |
| The ability Random Harmful Spells, which Evil Eyes have | All of its spells belong to Chaos or Death Magic. | To Order Magic, too <!-- Say-what-kinds-of-magic-Evil-Eyes-use --> | Three of those that they cast do. Nothing shows which was meant. | Open |
| Medicine Wagon | A potion or two | Two or three <!-- Say-how-many-potions-a-Medicine-Wagon-has --> | Nothing shows which was meant. | Open |
| Arsenal | Axes, greatswords, leather and potions | Shields too <!-- Say-that-the-Arsenal-sells-shields --> | The other five shops name all that they sell, and here there are two spaces where a word is missing. | Sure |
| The income in the kingdom overview | It left out heroes in towns, such as a governor with Estates, and the Treasury. | All that you get <!-- Show-all-of-a-kingdom-s-income --> | The gold came, every day. | Fairly sure |
| The bars for income at the thieves' guild | Hardly more than the gold | Wood, ore and the others count with what they are worth. <!-- Show-all-of-a-kingdom-s-income --> | The scale of these bars counts them like that. | Sure |
| A hero in the kingdom overview | The damage of a hero of the first level, and a much lower experience | The hero's own <!-- Show-a-hero-s-true-numbers-in-the-overview --> | The window of an army shows both right. | Sure |
| Undead Transformer | Creatures of level four become ghosts. | They become vampires. <!-- Say-that-the-Transformer-makes-vampires --> | The description of the building says so too. | Sure |
| Mana Vortex on the map | You have already used it. | It has already been used. Somebody else may have been there. <!-- Say-that-the-Mana-Vortex-was-already-used --> | The one in a town says it like that. | Sure |
| The spell Divine Intervention | It resurrects slain heroes. | It does so in battle. On the map it only heals the living. <!-- Say-where-Divine-Intervention-resurrects --> | Nothing shows which was meant for the map. | Open |

## Left alone on purpose

| What | Why |
|---|---|
| The spells Slayer and Mass Slayer add 50%, and Giantslayer doubles. | They're two different things. The texts, the damage and the computer's own estimate agree on the 50%. Together they don't add up: who already does double gets nothing from the spell. |
| The True Gryphonheart Blade says that only a Gryphonheart can use it, and anybody can. | In the story only Lysander draws it. But nothing in the game marks a hero as a Gryphonheart, and the blade also lies on a map without him, where nobody could use it. |
| The Ring of Flares | Lists of the game's mistakes say it's wrong. It isn't. It makes spells 2 points cheaper, and says so with a minus that's easy to miss. |
| Artifacts that no map, shop or chest can give, such as the Victory Banner and the Vampiric Amulet | Nobody will ever see what they say. |
| What's only strong, weak or cheap | That's balance, and balance stays as it was. |
| The Bow of the Elf King gives your shooters no further shot in quick combat. | Quick combat leaves out all that artifacts do for a whole army. It's simpler on purpose. |

More mistakes of the original are known. Each waits until somebody has seen it happen and the game shows what was meant.

## Who found them

[sushi-shi](https://github.com/sushi-shi/homm4-decomp) found most of the mistakes under Restoration. Under Stability it's most of those about saves, and those about Smoke, Cancel in a campaign, the arrow key, the Kingdom window and maps without a story. [lisu188](https://github.com/lisu188/heroes4k) found the one with the events on a map. Albyx mended the random artifacts and the six dwellings for the original game [long ago](http://heroescommunity.com/viewthread.php3?TID=47470), and Marcel Pawelczyk repairs saves from [Mark of the Tiger](https://github.com/MPSQUARK/HOMM4_SavePatcher). The Equilibris team knew about the Ankh and Angel's Blade. The code of the fixes here was written for this project.
