# Heroes of Might and Magic IV on the Miyoo Flip

Play Heroes of Might and Magic IV on the Miyoo Flip, a small handheld, with its buttons and on its small screen. You bring your own copy of the game. This repo has my changes to [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4), which translates the game's own program so that it runs on other machines, and the scripts that build it from your copy.

This is my personal project, not a part of ReHoMM4. If something breaks, please open an issue here and don't bother ReHoMM4's authors with it.

The story behind it is in my blog post, [Old cRPGs on a Cheap Plastic Handheld](https://max.engineer/miyoo-flip-crpgs).

| ReHoMM4 by itself | With this repo |
|---|---|
| ![The start of a map in the original layout. A side panel with small pictures covers over a third of the screen.](screenshots/original.png) | ![The same start on the whole screen. The cursor marks a chest, dots show the way, and a strip says that A opens it for 3 movement.](screenshots/map.png) |
| The original's side panel leaves little of the map. | The map has the whole screen. L1 jumps to the next thing worth visiting, and A does what the strip says. |

| | |
|---|---|
| ![A battle. The cursor is on 24 peasants, and a strip says that A attacks them for 28 to 44 damage, kills 2 to 4, and that they can strike back.](screenshots/battle.png) | ![A message about a treasure chest in large type, with two big buttons: Gold and Experience. A chooses.](screenshots/message.png) |
| In a battle, L1 picks a target, and you see the damage before A attacks. | Messages are in large type. Left and right pick an answer, A takes it. |
| ![A panel that lists skeletons, imps and ghosts with their prices. A recruits one kind, Y everyone.](screenshots/recruit.png) | ![A list of all buttons on the map, with what each does when tapped and when held.](screenshots/guide.png) |
| L1 in a town opens hiring. A recruits one kind, Y everyone. | Hold Select to see all the buttons. |

*The art and text in these pictures are from Heroes of Might and Magic IV, made by New World Computing and published by Ubisoft. They belong to their owners, aren't covered by this repo's license, and are only here to show the changes.*

## What it adds

- You play with the buttons. One cursor moves by tile and jumps to what's worth visiting, and the screen says what A will do there and what it costs. The right stick still moves a pointer, for the odd thing the buttons don't reach.
- The map gets the whole screen. The original gives 40% of it to a side panel, and here that comes up when you want it.
- Messages, spells, saves, trading and hiring have panels of their own in large type, and X explains most things.
- Battles tell you more: the likely damage and kills, roughly who's next, and one clear number for each stack.
- The game's own windows work with buttons too: towns, armies, heroes, new games.
- It reopens where you were. Turn the Flip off, even in the middle of a battle, and the next start goes on from there. That can fail, so keep saving too. Your own saves are separate.
- The computer players need less time to think. On two maps on my Mac it was 12% and 26% less work for the processor, with the same moves.
- Battles run closer to the speed they should have on a slow processor. In big ones, you'll still see pauses while the computer thinks.
- Very rarely, the original crashed or froze when a battle opened or ended, because it's made for one processor. That's mended.
- Some of the game's rules and artifacts work as its own texts say, and not as the original did. See [Rules that differ](#rules-that-differ).
- There are more fixes for the game and for ReHoMM4. You can use all of them without the rest: see [Only the fixes](#only-the-fixes).

## What you need

I play this version on my Flip, with spruceOS 4.7.0. Battles lagged badly in an earlier one, and don't anymore. Most of the testing is done on a Mac, though, with spruceOS's own files and a pretend controller.

- A Miyoo Flip (not the Mini Flip) with [spruceOS](https://github.com/spruceUI/spruceOS/releases) 4.7.
- [Heroes of Might and Magic 4: Complete](https://www.gog.com/game/heroes_of_might_and_magic_4_complete) from GOG, in English. The version has to be exactly 3.0, with the installer `setup_heroes_of_might_and_magic_4_complete_3.0_win11_gog_0.2_(76223).exe`. `./build` checks the program, and `./package` the other files. No mods.
- A Mac or Linux computer with [Docker](https://docs.docker.com/get-started/get-docker/), Git and Bash. Docker needs at least 4 GB of memory.
- Disk space: about 6 GB on the computer, and 1.1 GB on the card.

## Steps

If you use an AI agent, point it at this repo and tell it where your game is. [AGENTS.md](AGENTS.md) walks it through all of this.

### 1. Get the game's files

Download the offline installer from your GOG library, both the `.exe` and the `.bin`. On a Mac or Linux, [innoextract](https://constexpr.org/innoextract/) unpacks it. Put the result into `game`, in this folder:

```sh
innoextract --silent -d game path/to/setup_heroes_of_might_and_magic_4_complete*.exe
```

On Windows, install the game, and copy its folder here as `game`. The one with `heroes4.exe` in it.

### 2. Build the engine

```sh
./build
```

It downloads ReHoMM4 and the tools, translates the game and compiles it. That took about five minutes on my Mac the first time, downloads included. It's longer elsewhere. The result is in `out`.

What you build has the game's own code in it. Keep it to yourself, and your copies of the game, its saves and `card` too.

### 3. Put the game with it

```sh
./package
```

It only reads `game`. The result is in `card`, and has everything for the Flip's card. If something is missing or it's the wrong version, it stops and says so.

### 4. Copy it to the card

Turn the Flip off, and put its card into the computer. Copy what's inside `card` to the card, so that the new `Roms/ports` joins the one there:

```sh
rsync -rt --modify-window=2 card/Roms/ports/ /Volumes/YOUR_CARD/Roms/ports/
```

In the Finder, don't drop the whole `Roms` folder on the card. It would replace all your other games. Open `card/Roms/ports`, and drag what's in there into `Roms/ports` on the card.

If `Roms/ports` on the card already has a `heroes4` folder, your saves are in it. See [Saves, updates and going back](#saves-updates-and-going-back) instead, and if the Finder asks whether to replace it, choose Stop.

Eject the card, put it back, and start the game from **Ports**.

## Controls

Hold Select in the game to see the buttons that work right there.

### On the map

| Button | Tap | Hold |
|---|---|---|
| D-pad | Move the cursor a tile | Glide |
| Left stick | | Walk that way. It stops before a fight |
| Right stick | | Move the cursor freely |
| A | What the screen says: go, attack, take, enter | |
| B | Stop, or go back to the army | |
| X | Explain what's under the cursor | |
| Y | End the turn | |
| L1 | Next thing worth visiting | Show all names |
| R1 | Spells | Fine aim |
| L2, R2 | Previous, next army | |
| L3, R3 | Zoom out, in | |
| Select | Quick panels: armies, towns, quests, resources | All buttons |
| Start | Save, load, options, quit | |

Select with another button: L1 opens the world map, R2 saves, L2 loads.

### In a battle

| Button | Tap | Hold |
|---|---|---|
| D-pad | Next creature in that direction | |
| Sticks | | Move the cursor |
| A | What the screen says: move, attack, shoot, cast | |
| B | Cancel a spell, or go back to the creature whose turn it is | |
| X | Explain the creature | |
| Y | Wait | Defend |
| L1 | Next good target | Everyone's numbers, and the likely order of turns |
| L2 | Another attack, or another side to attack from | |
| R1 | Spells | |
| R2 | | Faster animations |
| Select | Auto combat, retreat, surrender | All buttons |

### In windows

| Button | Does |
|---|---|
| D-pad, left stick | Move the highlight, scroll |
| A | Press, pick up, put down |
| B | Back |
| X | Explain. While holding a stack: how many to split off |
| Y | The obvious thing: build, hire, move everyone, save |
| L1, R1 | Previous, next tab or page |
| L2, R2 | Previous, next town, hero or army |
| Start | Done |

In a town, Y builds, L1 recruits, R1 moves everyone to the other army, and Select lists everything there.

## Rules that differ

The original makes some mistakes with its own rules. I mend one only if the game shows what was meant, in its texts, its tables or the rest of its code. Balance stays as it is. These rules play differently from the original:

- **Armageddon** costs the 12 spell points that the spell book asks for. It was free.
- **Creatures with two attacks** also strike twice at somebody who can't strike back, such as a stunned or frozen enemy.
- **Magic Mirror** no longer throws your own side's Inferno or Fireball back at you.
- **Chaos Ward** halves the burn of a Fire Shield.
- **In quick combat**, the skill Defense and the walls of a town protect. They used to do nothing, or even harm. The computer counts on them too, so it picks other fights, and its turns can take longer.
- **Fountains, springs and the Pool of Power** help until the end of the next combat, also if that's a quick one. They used to stay for good.
- **After loading a battle**, a hero's bonuses end when the hero dies, and the ground under a creature counts.
- **Events on a map** that take morale, luck or creatures still take them after you load a game. They used to give a lot instead.
- **Dividing a group between two armies** no longer loses creatures, and **heroes in a Sanctuary** come along to a campaign's next map.

Some artifacts did something else than their description says. Now the two agree. If the rest of the game shows that the artifact was wrong, it changed:

- **Angel's Blade** strengthens your creatures against creatures of Death. It did nothing.
- **The Mayhem Staff** strengthens Fireball too, as all other Chaos spells that do damage.
- **The Badge of Courage** protects heroes as well as creatures, and **the Ring of Speed** speeds up all heroes, not only the one who wears it.
- **The Ankh of Life, the Necklace of Charm and the Statesman's Medal** work like the Basic skill for a hero who doesn't have it. They gave much less.
- **The Greatsword** has 13 attack, not 12.5, and **Breeze the Falcon** 2 scouting, not 1.

Otherwise the artifact works as it always has, and its description changed. That's so for the Wand of Fireballs, the Wand of Healing, the Flaming Sword, the Dragon Scale Shield, David's Sling, the Logbook of the Master Sailor, the Potion of Strength, and a dozen that are for creatures and said they're for heroes too, or the other way round. Each patch says what it's based on, and if that's only a guess.

The saves are the same. You can load old ones, artifacts included, and go back to an older engine with new ones.

[sushi-shi](https://github.com/sushi-shi/homm4-decomp) found most of these mistakes, and [lisu188](https://github.com/lisu188/heroes4k) the one with the events. To play by the original's rules, delete the lines from `Keep-creatures-that-return-from-a-split.patch` on in `fixes/series` before you build. To leave out only the artifacts, delete those from `Say-how-much-two-wands-begin-with.patch` on.

## Saves, updates and going back

Everything is in `Roms/ports/heroes4` on the card, and next to it is `Heroes of Might and Magic IV.sh`, which starts it. Nothing else on the card changes.

- Your saves are in the folders `user` and `save-mirror` there. Keep a copy of both.
- The game also copies your saves each time it starts, if any have changed, and keeps the last five sets. They're in `user/.local/share/ReHoMM4/player/save-backups`. To get one back, quit the game and copy the file from `games` there to `user/.local/share/ReHoMM4/player/data/h4/install/games`.
- To get a newer engine, run `git pull` and `./build`. Copy the `heroes4` folder from the card to somewhere safe. Then copy everything in `out` over what's in `Roms/ports/heroes4`. Your saves stay.
- To go back, copy the same files from your safe copy: `ReHoMM4`, `lib`, `licenses`, `LICENSE` and `THIRD-PARTY.md`.
- To remove it, first copy `user` and `save-mirror` somewhere else, and check that both copies are complete. Then delete the `heroes4` folder, which deletes your saves, and its `.sh` file.

## If something goes wrong

- If it returns to the menu at once, look at `launch.log` in the `heroes4` folder. If it's empty, first check that `game/heroes4.exe` and `game/Data/heroes4.h4r` are there.
- If it stops in the middle of a game, look at `user/.local/share/ReHoMM4/player/logs/h4.log`.
- If `./build` stops while compiling, Docker may be short of memory. Try `JOBS=2 ./build`.
- For anything else, delete `out-work`. The next build then starts over.

### Other computers

The Flip has an ARM processor, and so do Macs with Apple silicon. On an Intel or AMD computer Docker has to imitate one. Docker Desktop does that by itself. On Linux, set it up once with `docker run --privileged --rm tonistiigi/binfmt --install arm64`. It's much slower, and I haven't tried it.

## Only the fixes

`fixes` has one patch for each problem, without anything for the Flip. They're made for one version of ReHoMM4, the one in `upstream.env`. To add them all to a fresh copy of ReHoMM4 in the `engine` folder:

```sh
./prepare fixes
```

Or put a single one on your own copy of ReHoMM4:

```sh
git am /path/to/fixes/NAME.patch
```

## What's in this repo

| | |
|---|---|
| `fixes` | Fixes for ReHoMM4 itself |
| `flip` | Everything for the Flip: my own code, and a patch for each of ReHoMM4's files that changes |
| `port` | The launcher, and the first settings |
| `screenshots` | The pictures above |
| `container`, `Dockerfile` | What `./build` compiles in, and how |
| `prepare`, `build`, `package` | The steps above |

It never has the game or a built engine. The only art and text from the game are in the screenshots.

## License

[MIT](LICENSE), as ReHoMM4. [THIRD-PARTY.md](THIRD-PARTY.md) has the credits and the other licenses.

**Don't share what you build.** The engine is translated from the game's own program, so it has the game's code in it.

Thanks to HazzarD for [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4), to LeoDeadware for [HoMM4Deadware](https://github.com/LeoDeadware/HoMM4Deadware), which it started from, and to JT for [x86recomp](https://github.com/JTM-rootstorm/x86recomp), which it's made with. Heroes of Might and Magic is a trademark of Ubisoft, which has nothing to do with this.
