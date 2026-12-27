# Who made what

This repository has the port, its patches, two fonts and some screenshots. `./build` downloads the engine and everything else. This page covers both: what's here, and what ends up in `out/` and in the folder that `./package` makes.

**The built engine has Heroes IV itself in it.** It's translated from your copy of `heroes4.exe`, so the game's owners have rights to it, whatever the licenses below allow. `out/`, `out-work/` and `card/` are for you alone. Please don't pass them on.

## In this repository

| What | By | License |
|---|---|---|
| Everything that isn't listed below | Max Chernyak | MIT, [LICENSE](LICENSE) |
| The change in `borrowed/Fix-the-Flight-crash-on-stationary-shadows.patch` | smocer, from [this commit](https://github.com/evilHazzarD/ReHoMM4/commit/2780f74abd4c1236eaa5389fee760204f406cafe) in [pull request 31](https://github.com/evilHazzarD/ReHoMM4/pull/31) | MIT, [LICENSE](LICENSE) |
| Lines of [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4/tree/cbabfe749bb881c1a0fbc297f530438e17e99fb7) around the changes in `flip/patches/`, `fixes/` and `borrowed/` | HazzarD, and LeoDeadware in `main.cpp`, `resolution.cpp` and `smooth.cpp`, which have code from [HoMM4Deadware](https://github.com/LeoDeadware/HoMM4Deadware) | MIT, [LICENSE](LICENSE) |
| The options for FFmpeg in the `Dockerfile` | HazzarD, from [ReHoMM4's recipe](https://github.com/evilHazzarD/ReHoMM4/blob/cbabfe749bb881c1a0fbc297f530438e17e99fb7/platforms/deps.sh#L156-L161). [LeoDeadware's](https://github.com/LeoDeadware/HoMM4Deadware/blob/c1cebd9cd5e4873ce53124d16453e449ece58a71/tools/dmg/ffmpeg_lgpl.sh#L19-L24) has nearly the same | MIT, [LICENSE](LICENSE) |
| Lines of [x86recomp](https://github.com/JTM-rootstorm/x86recomp/tree/1c90fe3a5dad37d0cca551fc9c8ab66a106ede1e) in `flip/code/patches/`, and in two of the `fixes/`: `Linux-forget-…` and `Translate-the-game-…` | JT | MIT, [text](licenses/x86recomp.txt) |
| Lines of SDL's [SDL_egl.c](https://github.com/libsdl-org/SDL/blob/f00dc919ca35b9756316e86c4777392de442f9b2/src/video/SDL_egl.c) in `container/sdl-egl.patch` | Sam Lantinga | zlib, [text](licenses/SDL.txt) |
| The letters: `flipread.ttf` and `flipbold.ttf` in `flip/code/fonts/` | The Alegreya Project Authors | SIL Open Font License 1.1, [text](flip/code/fonts/flipfont-OFL.txt) |

**The pictures in `screenshots/`** show Heroes of Might and Magic IV, made by New World Computing and published by Ubisoft. The game's art and text in them belong to their owners and aren't covered by this repository's license. They're only there to show what the port changes.

**The letters are changed.** They're [Alegreya](https://github.com/huertatipografica/Alegreya) 2.009, as [Google Fonts](https://github.com/google/fonts/tree/main/ofl/alegreya) has it in `Alegreya[wght].ttf`. That file has every weight, and these are two weights taken out of it, 500 and 600. Its license reserves no font names.

## In the built engine

`out/licenses/` has all of these texts, and so does the packaged folder. After `./build`, `engine/CHANGED-FILES.txt` lists every file of ReHoMM4's that's changed, and by whom.

| Part | Version | By | License | Changed |
|---|---|---|---|---|
| [ReHoMM4](https://github.com/evilHazzarD/ReHoMM4), with parts of [HoMM4Deadware](https://github.com/LeoDeadware/HoMM4Deadware) | the commit in [upstream.env](upstream.env) | HazzarD, LeoDeadware | MIT, `ReHoMM4.txt` | Yes: by everything in `flip/`, `fixes/` and `borrowed/` |
| [homm4-random-map-generator](https://github.com/tishonator/homm4-random-map-generator), rewritten for ReHoMM4 | in ReHoMM4 | Tihomir Ivanov | Has none of its own. ReHoMM4 says it's "adapted and distributed with his permission". | Not by this port |
| [game-recomp](https://github.com/GameRecomp/HoMM4Recomp)'s DirectPlay | in ReHoMM4 | GameRecomp | MIT, `GameRecomp.txt` | Not by this port |
| [Noto Sans](https://github.com/notofonts/latin-greek-cyrillic) | in ReHoMM4 | The Noto Project Authors | SIL Open Font License 1.1, `Noto-fonts-OFL.txt` | Not by this port |
| [Noto Sans Symbols and Symbols 2](https://github.com/notofonts/symbols) | in ReHoMM4 | The Noto Project Authors | SIL Open Font License 1.1, `Noto-symbols-OFL.txt` | Not by this port |
| Alegreya | 2.009 | The Alegreya Project Authors | SIL Open Font License 1.1, `Alegreya-font-OFL.txt` | See above |
| [x86recomp](https://github.com/JTM-rootstorm/x86recomp) | 1c90fe3 | JT | MIT, `x86recomp.txt` | Yes: by ReHoMM4's `patches/`, two patches that `fixes/` add there, and `flip/code/patches/` |
| [Berkeley SoftFloat](https://github.com/ucb-bar/berkeley-softfloat-3) | 3e, 5c06db3 | John R. Hauser | BSD 3-clause, `SoftFloat.txt` | No |
| [FFmpeg](https://ffmpeg.org) | 9.0.2 | the FFmpeg developers | LGPL 2.1 or later, `FFmpeg-LGPL-2.1.txt` | No |
| Two pieces in FFmpeg: `avsscanf.c`, and a function from Boost in `mathematics.c` | in FFmpeg | Rich Felker and others, and Boost's contributors | MIT, `FFmpeg-avsscanf-MIT.txt`, and `Boost.txt` | Not by this port |
| [stb_truetype](https://github.com/nothings/stb) | 9f755b6 | Sean Barrett | MIT or public domain, `stb_truetype.txt` | No |
| [innoextract](https://constexpr.org/innoextract/) | 1.9 | Daniel Scharrer | zlib, `innoextract.txt` | Yes: by ReHoMM4's `libs/innoextract/` |
| The library around it, from [HommaRe](https://github.com/livmaster-dev/HommaRe-public) | in ReHoMM4 | Ilia | MIT, `HommaRe.txt` | Not by this port |
| [Boost](https://www.boost.org) | 1.89.0 | its contributors | Boost Software License 1.0, `Boost.txt` | No |
| [bzip2](https://sourceware.org/bzip2/) | 1.0.8 | Julian Seward | bzip2's own, `bzip2.txt` | No |
| [liblzma](https://github.com/tukaani-project/xz) | 5.8.1 | the XZ Utils developers | 0BSD, `liblzma.txt` | No |
| GCC's runtime libraries, C++ included | 12 | the Free Software Foundation and others | GPL 3 or later, with the GCC Runtime Library Exception 3.1 where marked: `GCC-runtime.txt`, `GPL-3.txt` | No |
| [glibc](https://sourceware.org/glibc/)'s startup code | 2.36 | the Free Software Foundation | LGPL 2.1 or later: `glibc.txt`, and the text in `FFmpeg-LGPL-2.1.txt`. Some of it has an extra permission for linking. | No |

## Beside it: lib/libSDL3.so.0

[SDL](https://github.com/libsdl-org/SDL) 3.4.20, by Sam Lantinga and others, under the zlib license. **This is an altered version,** with `container/sdl-egl.patch`. A few files in it are by other people, among them Sean Barrett's `stb_image.h` and Rich Geldreich's `miniz.h`. `out/licenses/SDL.txt` has their notices too.

## FFmpeg's source

FFmpeg is linked into the engine, under the LGPL. Its source is https://ffmpeg.org/releases/ffmpeg-9.0.2.tar.xz, unchanged, with the SHA-256 `8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e`. The [Dockerfile](Dockerfile) has the options it's built with.

To build with a changed FFmpeg for yourself, put its address and SHA-256 there, delete `out-work` and run `./build` again. That doesn't allow you to pass on the engine you get.

One of its files, `libavutil/aarch64/crc.S`, says in 9.0.2 that it's under the GPL. That was a mistake, and its author [has corrected it to the LGPL](https://github.com/FFmpeg/FFmpeg/commit/2f2d6f21eb194ff127344c3b0d038f5069182cfa) since.

## Used, but not in any of it

- **On the Flip:** glibc, [zlib](https://zlib.net) by Jean-loup Gailly and Mark Adler, the graphics driver and [spruceOS](https://github.com/spruceUI/spruceOS).
- **While building:** Debian's packages, and Zydis with Zycore (MIT), which only help to translate the game.

## Not here, and not ours to give

**Heroes of Might and Magic IV**, with its program, art, sound and text. You need your own copy. It belongs to its owners, who have nothing to do with this.
