# For AI agents

You're helping someone play Heroes of Might and Magic IV on their Miyoo Flip. This repository changes the [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4) engine for that handheld. `./build` downloads it, translates the player's own `heroes4.exe` to C++ and compiles that. `./package` adds the player's game files, and the result goes onto the Flip's card. [README.md](README.md) has the requirements, controls and saves. Read it first.

## Rules

- **Only the player's own game.** Never download the game or mods from anywhere but the player's own GOG library. If something is missing, ask the player for it.
- **Never share, upload or commit what's made from the game:** `game/`, `out/`, `out-work/`, `card/`, saves and backups, and whatever folders `OUT` and `CCACHE_DIR` name. All of them have the game's code or files in them, the built engine and the compiler's cache too.
- **Never format, erase or repair the card.** Never replace the `heroes4` folder on it: the saves are inside. Delete it only if the player asks, as "Remove it from the card" says.
- **Ask before you write to the card.** Say which volume and which files.
- **Don't edit `fixes/`, `flip/patches/` or `upstream.env`** to change something. See "Change something" below.

Run everything from this folder. The card commands are for a Mac. On Linux, use the card's mount point, and unmount it with your system's own tool.

## 1. Check what's needed

```sh
docker info --format '{{.Architecture}} {{.MemTotal}}'   # aarch64, or x86_64 with QEMU for Docker. At least 4000000000
df -h .                                                  # at least 6 GB free
```

The game has to be GOG's English *Heroes of Might and Magic 4: Complete*, version 3.0, build 76223, without mods. Another language or edition doesn't work. If the player has the offline installer, both the `.exe` and the `.bin`, unpack it with innoextract 1.9:

```sh
innoextract --silent -d game path/to/setup_heroes_of_might_and_magic_4_complete*.exe
```

Or copy their installed folder here as `game`. Then:

```sh
shasum -a 256 game/heroes4.exe    # b7c2f6caeeba640b1c5f1d812b172938bb4dd4ec62e34ec93ad827bd1ffaec87
```

## 2. Build

```sh
./build
```

The first time took about five minutes on a recent Mac, downloads included. It's longer elsewhere. It's quiet for minutes at a time. The player can have the original's rules, with their mistakes: `RESTORATION=no ./build`. [FIXES.md](FIXES.md) lists what that leaves out. Saves work in both. Success: the last line is `Built .../out/ReHoMM4`, and `out/` also has `lib/`, `licenses/`, `LICENSE` and `THIRD-PARTY.md`.

## 3. Package

```sh
./package
```

Success: the last line starts with `Done.`, and `card/Roms/ports` has the folder `heroes4` and `Heroes of Might and Magic IV.sh`. It stops if `card/Roms/ports/heroes4` is there already. Ask the player before you delete that.

## 4. Copy to the card

Ask the player to turn the Flip off and put its card into the computer. Find the volume:

```sh
ls /Volumes
CARD=/Volumes/NAME
cat "$CARD/spruce/spruce"               # 4.7.0. No such file: wrong volume, stop
df -h "$CARD"                           # 1.5 GB free
ls -d "$CARD/Roms/ports/heroes4"        # there already: see step 5 instead
```

Tell the player what you're about to copy and where, and wait for a yes. Then:

```sh
rsync -rt --modify-window=2 card/Roms/ports/ "$CARD/Roms/ports/"
diff -rq card/Roms/ports/heroes4 "$CARD/Roms/ports/heroes4" && echo same
diskutil eject "$CARD"
```

Success: `same`, then `ejected`. The player finds the game under Ports.

## 5. Update a game that's on the card

Back up the whole folder first, with its saves in `user` and `save-mirror`. Keep the backup outside this folder, since it has the game in it. Then replace only the engine and its licenses.

```sh
backup=$(mktemp -d "$HOME/heroes4-backup.XXXXXX")
rsync -rt "$CARD/Roms/ports/heroes4" "$backup/"
diff -rq "$CARD/Roms/ports/heroes4" "$backup/heroes4" && echo "same: $backup"    # go on only if it says so
```

Tell the player where the backup is, and leave it there.

After the player's yes:

```sh
rsync -rt --modify-window=2 out/ "$CARD/Roms/ports/heroes4/"
cmp out/ReHoMM4 "$CARD/Roms/ports/heroes4/ReHoMM4" && cmp out/lib/libSDL3.so.0 "$CARD/Roms/ports/heroes4/lib/libSDL3.so.0" && echo same
diskutil eject "$CARD"
```

To undo it, after another yes:

```sh
for name in ReHoMM4 lib licenses LICENSE THIRD-PARTY.md; do
  [ ! -e "$backup/heroes4/$name" ] || rsync -rt --modify-window=2 "$backup/heroes4/$name" "$CARD/Roms/ports/heroes4/"
done
```

The launcher and `defaults` stay as they are, unless this repository changed them: `git log -- port` says so.

## Remove it from the card

Deleting `Roms/ports/heroes4` deletes the player's saves. Copy `user/` and `save-mirror/` out of it first, compare both copies as above, and ask before you delete anything.

## Change something

Our own code is in `flip/code`. Edit it there and run `./build` again, which only compiles what changed.

For ReHoMM4's code, `./prepare` puts the engine with all changes in `engine/`, and starts it over each time. `./build` runs it, so build your own edits with `SOURCE`:

```sh
./prepare
git -C engine add -A                        # so the next diff has only your edits
# edit files in engine/
SOURCE=engine ./build
git -C engine add -N --ignore-removal .     # so it has new and deleted files too
git -C engine diff --binary > my-change.patch
```

Always save the patch before you run `./prepare`, or `./build` without `SOURCE`: both start `engine/` over. To put your edits back:

```sh
./prepare
git -C engine apply ../my-change.patch
SOURCE=engine ./build
```

Only the fixes, without the rest:

```sh
./prepare fixes
SOURCE=engine OUT=out-fixes ./build
```

`RESTORATION=no` goes with `./prepare` here, because `./build` refuses it together with `SOURCE`.

One fix on the player's own copy of ReHoMM4, at the commit in `upstream.env`:

```sh
git -C path/to/ReHoMM4 apply "$PWD/fixes/NAME.patch"
```

Some need another one first: `fixes/series` says which. Patches in `flip/patches` need our code in `flip/code`, so take single features from them by hand.

## When something fails

- **`Docker isn't running`:** ask the player to start it. On Linux, their user may need access to it.
- **`exec format error` while building:** a PC without [QEMU for Docker](https://docs.docker.com/build/building/multi-platform/#qemu).
- **`another version of the game`:** the player's edition doesn't fit. Nothing here can change that.
- **A download fails:** check the network, and run it again.
- **A compiler error or a killed compiler:** give Docker at least 4 GB of memory, or run `JOBS=2 ./build`. It goes on where it stopped. The full output is in the `.log` files in `out-work/`.
- **`./package` stops:** its message says what's missing or wrong. It leaves nothing half done.
- **The game goes back to the menu:** read `launch.log` in `Roms/ports/heroes4` on the card. If it's empty, first check `game/heroes4.exe` and `game/Data/heroes4.h4r` there, then compare the card with `card/` as in step 4.
- **Anything else:** show the player the exact message. Don't work around it by changing the card or the game files.
