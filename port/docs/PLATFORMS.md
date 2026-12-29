# Platforms

As of 2026-12-27. "Runs" means that the automatic checks passed on that system or on an emulator of it. "Compiles" says nothing about running. Nothing here was tried on a real device unless it says so.

| Target | Built | Runs | State |
|---|---|---|---|
| Windows x86-64 | here | yes, with the game: all checks, the campaign to the credits | released |
| Linux x86-64, `tar.gz` and AppImage | GitHub, Debian 11 | yes, with the game (WSL, Ubuntu 26.04). Not tried on a Steam Deck | released |
| Android 10+, arm64-v8a and x86_64 | here | yes: x86_64 in the emulator (Android 16), arm64-v8a on a Samsung S24 Ultra (version 0.2) | released |
| Android 5+, armeabi-v7a (`-Plegacy=true`) | here | yes, on a **real tablet**: Samsung Galaxy Tab A of 2016 (Android 8.1, Mali-T830, 2 GB). All checks but the choice of the folder at the first start; 53 to 60 frames in a second at 1920x1200 | released since 0.2.1 |
| Windows x86, 32 bits | here | yes | only a test of the 32-bit code |
| Linux ARM64 (Raspberry Pi 4 and 5), `tar.gz` and AppImage | GitHub, on ARM64 | played on a Raspberry Pi 5 without a desktop | released as experimental; 0.2.1 has faults there that 0.2.2 repairs |
| PortMaster handhelds (ARM64) | the same program | 0.2.2 by a player on an **R36S** (RK3326, Mali-G31, 1 GB, ArkOS): two levels, 22 minutes, OpenGL ES 3.0, sound. The game could not be saved without a keyboard; repaired in 0.2.3, not tried there yet | released as experimental |
| macOS 11+, Apple Silicon | GitHub, on a Mac | started without the game there (OpenGL 4.1 of Apple). Not played | released as experimental |
| Nintendo Switch homebrew | GitHub, devkitPro | **never started anywhere** | released as experimental |
| PlayStation Vita homebrew | GitHub, VitaSDK | Vita3K, an emulator, 2026-12-27: starts, loads and plays a demo to its end, **without a picture** (see below); never on a console | released as experimental since 0.2.2 |

"Started without the game": `port/tests/empty.py`, all modules, classes, OpenGL and sound. It shows that a build is sound, not that the game can be played.

## Which OpenGL

The system no longer decides. `platform/sdl_window.cpp` asks the driver for OpenGL 3.3 core (not on Android), then OpenGL ES 3.0, then ES 2.0, and takes the first that it gives; `render.cpp` is one renderer for all three.
`DUKEMP_GL=core`, `es3` or `es2` allows only that one, except on the Vita, which has only vitaGL, and `core` on Android; with `es2` the renderer keeps to ES 2.0 even if the driver gives a newer context. `prism3d.log` says `drawing with OpenGL ...`.

The original asked for less: `src/gl` needs OpenGL 1.1. Two textures at once, clamping to the edge, compressed textures, mip levels from the driver and the other extensions are used where they are there (`extensions_init`), and `Readme.txt` of the game asks for
a card with 8 MB, a Pentium II of 350 MHz and 64 MB of memory. So nothing in the game needs more than ES 2.0. The port asks for more than 1.1 only because it has shaders for the fixed functions, which core profiles and ES since 2.0 do not have.
A path for OpenGL 1.x or ES 1.1 would be a second renderer, and no target needs it: every Android from 5.0 on has ES 2.0.

What was compared, always with the picture of OpenGL 3.3:

| Driver | ES 3.0 | ES 2.0 |
|---|---|---|
| NVIDIA, Windows | the same | at most 2 of 255 |
| ANGLE on Direct3D 11, Windows | almost the same | a context of really 2.0: all 63 levels, 62 of them with less than 0.1% of the numbers off by more than 8; the last has lights that differ between two runs of OpenGL 3.3 too |
| Mesa llvmpipe, Linux | the same | 0.012% off by more than 8 |
| Android emulator | the same as the PC | device of only 2.0: the same as the PC |

All of these drivers are modern. They hold to the rules of ES 2.0 but have more room and precision than an old GPU. **No real GPU of the ES 2.0 time (Mali-400, Adreno 2xx, PowerVR SGX, VideoCore IV) was tried**, and nothing is known about the speed there. On the Mali-T830 the path for ES 2.0 is as fast as that for ES 3.0.

What ES 2.0 does in another way:

- `r_scale` other than 100: the picture is drawn, not copied, to the size of the window, and the depth buffer is cleared instead of copied. A 3D model that is drawn after the 2D layer then stands before all of the world. No difference was seen in the menu and the level that the test draws at 50.
- Depth has 24 bits only with `GL_OES_depth24`, otherwise 16: surfaces far away may flicker.
- Without `highp` in the fragment shader (Mali-400) fog and texture coordinates are less exact.
- Anisotropic filter only where the driver has it, as everywhere.

Textures need no `GL_OES_texture_npot`: the engine rounds their sizes up to powers of two as in 2002, and the buffers of the port have no mip levels and no repeat. Six varyings, 24 of 128 vertex uniforms, 14 of 16 fragment uniforms, 4 texture units: within the least that ES 2.0 promises.

## Android: how old

| Asks for | Least |
|---|---|
| SDL 3.4.16 | API 21 (Android 5.0), armeabi-v7a included |
| NDK 28.2 | API 21 |
| `GameActivity`, `GameFiles` | API 21. Newer things are behind a check of the version: display modes 23, frame rate of the surface 30 |
| graphics | ES 2.0 |

API 29 was only a choice. Below 21 neither SDL3 nor the NDK goes; that would mean SDL2 and an old NDK, and is not worth it.

The older devices get an APK of their own, so the usual one stays as it was: `gradle --offline -p port/android assembleRelease -Plegacy=true` gives armeabi-v7a from API 21. `sign_apk.py` signs it in the ways that Android 5 knows (v1, v2), by the key of the releases.
The game takes 227 MB twice while it is copied, and its memory pool follows the memory of the device as in the original.

## 32 bits

The original has 32 bits, so the port only had to take back what it had assumed itself: offsets of `snd_element_t`, the leading `_` of names, the crash report, the calling convention of OpenGL on Windows.

ARMv7 adds alignment: loads of several registers and of `double` fail at odd addresses even where simple loads work. A build with a check at every access (`tests/sanitize/toolchain-align.cmake`) found 205 places. Two causes were in the allocators
(`bmem.cpp`, `rend_cache.cpp`), the others were tables read straight from files. Now none is left in all levels, demos, menus, saved games, and the checks for weapons, enemies, things and nukes. The changes are in `overlay.json`; `src/` stays as it is.

The emulator of Android 11 (32-bit x86 with a translator for ARMv7) runs it: pictures equal to those of the PC, touch, options, pause, lost context, saved state, end of a level. It found one more fault that no other system showed:
32-bit Android gives memory above 2 GB, and there `mbio_t` read nothing, because the end of a block "of unknown size" (0x7fffffff bytes) lay behind the last address; every level crashed while it was loaded (`overlay.json`).
The variables for the folders are now set through SDL, since the translator keeps an environment of its own for the ARM side. A translator says nothing about alignment, the graphics driver or the speed of a real ARMv7 device.

The Galaxy Tab A does: no fault of alignment, pictures at most 0.06 of 255 away from those of the PC, and 23 frames in a second at first. What the port had made slow, for all systems with OpenGL ES, is in `ARCHITECTURE.md`, "What it costs".
Memory and speed below that tablet are unknown.

## Linux ARM64, Raspberry Pi

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-linux.cmake -DDUKEMP_SDL=<SDL3 for ARM64> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

on the device itself, or with `-DDUKEMP_CPU=aarch64 -DDUKEMP_SYSROOT=<system>` on a PC. The 626 units compile for `aarch64-linux-gnu`; that test borrowed the headers of an x86-64 system. Mesa on the Pi has OpenGL 3.1 and ES 3.1:
llvmpipe told to say 3.1 makes the port take ES 3.0 by itself, and with 2.1 and ES 2.0 it takes ES 2.0.
The workflow builds it natively in Debian 11 (glibc 2.31), with SDL3 made there too, as an archive and as an AppImage. OpenGL has its thread there as on Android (ARCHITECTURE.md, "A second thread").

Played on a Raspberry Pi 5 with Debian 12, in text mode (SDL's `kmsdrm`), 2026-12-27: V3D 7.1 with ES 3.1 of Mesa 23.2, the demos to their end; sound is heard over HDMI (ALSA); speeds in ARCHITECTURE.md. Without a desktop 0.2.1 has three faults, all repaired in 0.2.2: it ends with a crash (textures were deleted after the driver was gone), it goes to 640x480 whatever the screen is, and the arrow of the system stays in the corner. Not tried there: a desktop, a gamepad, a Pi 4.
"Out of range" or only 1024x768 come from the screen, not from the game: `video=` in `/boot/firmware/cmdline.txt` can force a mode that the screen does not know, and a screen whose description does not arrive (`EDID ... checksum is invalid` in the log of the kernel) offers no other modes.
In text mode the game takes the mode that the screen prefers. If that has fewer than 49 pictures a second (some prefer 3840x2160 at 30), it takes the largest of the same shape with 60 (`find_mode`): on such a screen 2560x1440, and 56 pictures a second instead of 27 with loading included.

## Steam Deck

The released `tar.gz` should run as it is: added to Steam as a non-Steam game, in the folder of the game. The Deck's controls arrive as a gamepad. `port/linux/pack.sh appdir` makes the folder of an AppImage with a start script that finds the game beside the
AppImage and writes to `dukemp-port` there; it was started in WSL and played the first demo. `pack.sh appimage` puts it into one file and needs `mksquashfs` and the runtime of the AppImage project; the workflow does it for x86-64 and ARM64.

## PortMaster

`pack.sh portmaster` lays out the port: script, `port.json`, program, `gamedata` for the game. The controls come through SDL's gamepads, so no key mapping is needed (Start is the menu, L2 and R2 change the weapon). The script makes Start open the menu and L2, R2 change the weapon, and the log
(`conf/prism3d.log`) says every ten seconds how fast the game runs. The report from the R36S: [issue 1](https://github.com/missingno7/dukemp_recon/issues/1). Some devices give A and B, X and Y the other way round; they can be bound in the options of the game.
To do: a picture, a README and the checks of the PortMaster project. SDL3 has to have the KMS/DRM driver in it.

## macOS

`toolchain-mac.cmake`, on a Mac with Xcode, CMake, Ninja and Homebrew's `llvm` (for `llvm-objcopy`):

    cmake -S port -B out -G Ninja -DCMAKE_TOOLCHAIN_FILE=<absolute path>/port/toolchain-mac.cmake -DDUKEMP_SDL=<SDL3> -DDUKEMP_XIPH=<folder> -DCMAKE_BUILD_TYPE=RelWithDebInfo

What had to change is small: `tools/modules.py` moves the lists of constructors itself, because `llvm-objcopy` cannot rename sections of Mach-O, and takes their ends from Apple's linker (`section$start$`); three differences of the C library; the operator new of the engine is hidden,
so that the libraries of the system keep theirs. OpenGL is deprecated there but goes up to 4.1 core, so the 3.3 path is used. Played as on Linux: the folder `dukemp` lies in the folder of the game.
The program is signed only ad hoc: the user has to allow it (`xattr -dr com.apple.quarantine dukemp`). An app that starts without that needs a paid account at Apple.
GitHub's Mac builds and starts it. Functions with `...` get their arguments in another way than elsewhere; a call through a pointer of the wrong type would show only in the game.

## Nintendo Switch homebrew

SDL's own documentation speaks only of a port under an agreement with Nintendo, but devkitPro has a public one for homebrew: branch `switch-sdl-3.4` of [devkitPro/SDL](https://github.com/devkitPro/SDL), with window, OpenGL ES through Mesa, touch, gamepads and sound. It is not among their packages, so it is built
with the port. With it `platform/sdl_*.cpp` can stay as they are. `toolchain-switch.cmake` lets Clang compile (src/ needs `-fms-extensions` and `-ivfsoverlay`, which the GCC of devkitA64 does not have) against the headers of devkitA64, and that GCC links. The result is `dukemp.nro`, meant for `sdmc:/switch/dukemp/`
inside or beside the files of the game.
The workflow builds it in the container of devkitPro. Nobody has started it. Open: the stack of the main thread, the memory that the homebrew menu leaves (a start through a game gives all of it), and a console. No emulator was looked at.

## PlayStation Vita homebrew

`toolchain-vita.cmake` works like the one for the Switch: Clang compiles against the headers of VitaSDK, its GCC links. The result is `dukemp.vpk`. The game lies in `ux0:data/dukemp`, what the port writes in `ux0:data/dukemp/dukemp-port`.

- **OpenGL.** The driver that SDL can use there, PVR_PSP2, says "all rights reserved" in its source, so it cannot be given out. [vitaGL](https://github.com/Rinnegatamante/vitaGL) (LGPL 3) is free: OpenGL ES 2.0 on the graphics library of the console, and all 63 functions
  that `render.cpp` needs with ES 2.0 are there. `platform/vita.cpp` opens it beside SDL, which gives window, buttons, touch and sound. It turns the shaders into the language of the console with Sony's compiler `libshacccg.suprx`, which every owner has to install himself; the program
  says so when it is missing. The port builds vitaGL itself, with a store for compiled shaders: the one in VitaSDK would compile each again in every run, with a stop each time.
- **Enums.** The GCC of VitaSDK gives an enum as few bytes as it needs. The structures of the engine need four, so everything of ours and SDL are compiled with `-fno-short-enums`; the linker warns of that, and it is meant.
- **Memory.** 128 MB for the C library. Counted in Linux in four levels, the program itself takes at most 91 MB with a pool of 64 MB. The rest, and the 128 MB of the graphics chip, is for textures.
- **Buttons.** Those of `input.cfg` of the game: Cross jumps, Circle attacks, Square kicks, Triangle throws a pipe bomb, L zooms, R looks, Select is the next weapon, Start the menu; the game can change them ([CONTROLS.md](CONTROLS.md)).
- **Speed.** Unknown: nobody has measured it on a console. See "What vitaGL costs" below for what could be measured without one.
  [dnmp-vita](https://github.com/myname24/dnmp-vita), which runs the program of the iPhone, tells of 25 to 30. Nothing of it was used here.

- **Emulator.** [Vita3K](https://github.com/Vita3K/Vita3K) has no compiler for shaders of its own, and `libshacccg.suprx` is not part of the firmware, so nothing is drawn there. With any file of that name in `ur0:data` the program goes on without shaders, and the engine can be tested.
  Its numbers for speed say nothing about a console. `Vita3K.exe --frontend sdl -r DKMP00001 --app-args DUKEMP_SCRIPT=script.txt` passes the variables of the tests; the run on GitHub keeps the program with its symbols (`vita-symbols`) for the addresses of a crash.
- **Cores.** OpenGL works on a core of its own (`platform/gl_queue.cpp`), the engine, the models and the sound have the other two, and the system decides who is where. Tying each to one core would be a guess; the log below tells whether it is needed.

To try first: does the menu come up, are the shaders accepted (`ux0:data/vitaGL.log`, `dukemp-port/prism3d.log`), how fast is e01p01_a01. Every ten seconds `prism3d.log` has three lines (`platform/speed.cpp`; elsewhere with `DUKEMP_SPEED=1`), so every Vita build is also the one for testers:

- how many frames, and how long 50, 95 and 99 of 100 took;
- the work of each thread in a frame, on the Vita with its core, how often it changed the core and how often another thread took the core from it. The system counts that; that its unit is the microsecond is taken from others and not proven, so compare `opengl` with the time by the clock in the next line;
- before them, once: `<gl> picture 960x544, world 960x544, straight into the window`. If the end is missing or the sizes differ, a copy of the picture comes on top, because the brightness or the render scale is not the normal one;
- draws, corners, textures given, the time for OpenGL and for showing the picture, how long the engine waited for either, and free memory.

It costs no memory worth mentioning (1 KB) and a few additions for each draw. `trace.cpp` needs 12 MB for each thread and is not for the Vita.

### What vitaGL costs

Measured on the Raspberry Pi 5 with the game of 32 bits and the real code of vitaGL (commit 0346b5f, the options of `ci/vita.sh`), where the functions of Sony only count their calls; demo002 / demo003, 1/30 s a frame, 1,200 frames. Millions of instructions in a frame:

| | demo002 | demo003 |
|---|---|---|
| engine | 4.28 (95 of 100 below 7.5) | 4.13 (8.3) |
| models, sound | 0.6, 0.7 | 0.5, 0.8 |
| OpenGL with an empty driver | 0.06 | 0.07 |
| OpenGL with vitaGL | 0.50 | 0.69 |

What one change makes of the last line, each against its own run without it:

| | demo002 | demo003 |
|---|---|---|
| `glDrawRangeElements`, so that vitaGL does not look at each index (**used now**) | -8% | -10% |
| no copies of corners and indices (`DRAW_SPEEDHACK`, `INDICES_DRAW_SPEEDHACK`): the most that mapped buffers could save | -38% | -44% |
| no checks and no log | -2% | -2% |
| `SAMPLERS_SPEEDHACK` | 0 | 0 |
| its cache for vertex layouts | +6% | +7% |
| Thumb-2 in place of ARM code | +2% | +1% |

All that vitaGL itself does is an eighth to a sixth of the work of the engine, on a core that has time left. So neither mapped buffers nor a way of our own to the graphics library (GXM) would make a frame shorter as far as this shows, and neither is worth keeping up. What Sony's functions themselves need is not in these numbers.

**Textures that change** were the one real fault. If a texture was drawn within the last four frames, `glTexSubImage2D` of vitaGL gets new memory for all of it and copies the old picture there, from memory that a program reads without a cache. A lamp that flickers in demo002 changes 10 x 38 pixels in each frame, and vitaGL read
247 KB back for it, 4.4 MB when light maps go to their page (demo003: 152 KB, 4.6 MB). How long that takes on a console is not known; memory without a cache is the slowest there is. Now it reads nothing: `vita.cpp` keeps a copy of such textures and gives them whole, and a part of a page that nothing has drawn from
is written in place (`port_gl_idle_part`). The contents of all textures were compared with what the renderer had given, 9,688 times in both demos: none wrong; with a fault put in on purpose, 1,357.

## Faults that only another platform showed

`duke_base.dll` calls nine functions of `pmd.dll` as if their names were variables with an address in them: the original jumps to an address made of the first bytes of the import stub (0x10de20: `call dword ptr [0x11d92a]`). Only the classes `decal_pmd` and `ui_modelview` do it, and no file of the game uses them,
so nobody ever saw the crash. The linker for ARM64 refused it. The port calls the functions (`overlay.json`); `src/` keeps the fault, because it has to give the original bytes.

## The workflow

`.github/workflows/port.yml` has five builds: Linux x86-64 and ARM64 in Debian 11, macOS, Switch, Vita. It is started by hand (`gh workflow run port.yml`, with `-f only=vita` just that one), takes every source at a fixed commit (`port/ci/fetch.sh`), and leaves the programs as artifacts of the run (`gh run download`); it releases nothing. `port/tools/release.py --built` packs them. A Mac can take a long time to become free: a job that waited 15 minutes ends as cancelled and has to be started again.
**No file of the game goes there.** `empty.py` writes a few lines of its own in the place of the settings, and with them the engine loads all modules, registers its 273 classes, opens OpenGL and sound, and ends. That shows that a build is sound; the pictures and the game need the files, so `tests/run.py` on a real device.
