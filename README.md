<p align="center"><img src="docs/img/banner.svg" alt="Duke Nukem: Manhattan Project, matching decompilation and native ports" width="100%"></p>

<p align="center">
<a href="https://github.com/missingno7/dukemp_recon/releases/latest"><img src="https://img.shields.io/github/v/release/missingno7/dukemp_recon?label=download&color=ffc21a&style=for-the-badge" alt="Latest release"></a>
<a href="#the-matching-decompilation"><img src="https://img.shields.io/badge/matching%20decompilation-100%25-2ea44f?style=for-the-badge" alt="Matching decompilation, 100%"></a>
<a href="#pick-your-platform"><img src="https://img.shields.io/badge/runs%20on-Windows%20%7C%20Linux%20%7C%20Android%20%7C%20ARM-e2571b?style=for-the-badge" alt="Runs on Windows, Linux, Android and ARM"></a>
<a href="https://ko-fi.com/missingno7"><img src="https://img.shields.io/badge/ko--fi-support%20me-ff5e5b?style=for-the-badge&logo=kofi&logoColor=white" alt="Support me on Ko-fi"></a>
</p>

<h3 align="center">A complete matching decompilation of Duke Nukem: Manhattan Project (2002), and native ports made from it</h3>

The platform shooter is back, **as native programs for today's machines, from a 4K desktop to a ten-year-old tablet**.

This is no emulator and no remake. It is a **matching decompilation**: we rebuilt the C++ source of the game and of its Prism3D engine until the original compiler, Visual C++ 6.0, turned it into **exactly the original machine code: all 12,337 functions, every byte**.
As far as we know, neither was ever released as source. The ports are made from that code, so Duke jumps, kicks and shoots the way he did in 2002.

**[Download the latest version](https://github.com/missingno7/dukemp_recon/releases/latest)** and add your own copy of the game, for example the one from GOG.

## Why play this version

- **Full detail on weak devices.** The aim is the whole picture, with its dynamic lights, shadows and effects, on hardware that was never meant for it. We make the engine do less work, not show less.
- **The same game.** It is compared with the original program picture by picture: the same movement, monsters, damage and even the same random numbers. Differences are looked into until their cause is known.
- **Any screen.** The full resolution of the display, wide screens, 120 Hz and more, with settings for how much more a wide screen shows, texture filter, render scale and frame limit.
- **Any controls.** Keyboard, gamepad, or touch controls that change with what Duke is doing. Each one plays the whole game alone, and every action, from quick save to pause, can go on any key, button or place on the screen ([how](port/docs/CONTROLS.md)).
- **Fewer crashes.** Bugs of the original that we found to crash the game are fixed. Its quirks stay.
- **Room for mods.** All features of the engine are kept, also those the campaign never uses.

## How it runs

| Device | Result |
|---|---|
| Samsung Galaxy S24 Ultra (2024) | 120 frames a second at 3120x1440 |
| Raspberry Pi 5 | 117 frames a second at 1920x1080 on a 120 Hz screen |
| Samsung Galaxy Tab A (2016), a small tablet that was never fast | 57 to 60 frames a second with effects and shadows on, with the world drawn at half resolution |
| R36S handheld with PortMaster | played, frame rate not measured |

The Pi and the tablet were measured with the recorded demos of the game. Next goals: smooth play on cheap handhelds and, once somebody can test it, on a PS Vita. How the time of a frame is spent, and what was tried, is in [the design notes](port/docs/ARCHITECTURE.md).

## Pick your platform

| Platform | State |
|---|---|
| Windows 10 or newer, 64 bit | Tested through the whole campaign by script |
| Linux x86-64 (archive or AppImage) | Tested |
| Android 10 or newer, 64 bit | Tested, and played by touch on a phone |
| Android 5 or newer, 32-bit ARM | Tested on a tablet |
| Raspberry Pi 4 and 5, other ARM64 Linux | Experimental: demos run on a Pi 5 |
| Handhelds with PortMaster | Experimental: played on an R36S |
| macOS on Apple Silicon | Experimental: nobody has played it yet |
| Nintendo Switch and PS Vita with homebrew | Experimental: never tried on a console |

**To start:** unpack the program into the folder of the installed game, the one with `prism3d.ini`, and run it. On Android install the APK and choose that folder. The original files are only read, and settings and saved games are kept apart.

**Have one of the experimental devices?** Please try it and [tell us](https://github.com/missingno7/dukemp_recon/issues), also when it works. That is what this project needs most.

## The matching decompilation

A function counts only when Visual C++ 6.0 turns our source into the same bytes as in the original program, and every address in it points to the right place. **That is now true for the whole game**, and for every part of Granny, the animation library, that the game uses. What is left is reading. The original names of most private functions and members did not survive, so ours describe what they do.

<details>
<summary><b>All numbers, and what counts</b></summary>

<!-- progress:begin -->

| Part | Byte-identical (STRICT) | Functions | Bytes |
|---|---|---:|---:|
| Game code (duke_base.dll) | `██████████████████████████████` 100.0% | 8,697 / 8,697 | 1,141,844 / 1,141,844 |
| Shared engine library (p3shared.dll) | `██████████████████████████████` 100.0% | 1,605 / 1,605 | 194,346 / 194,346 |
| Engine and main program (prism3d.exe) | `██████████████████████████████` 100.0% | 1,279 / 1,279 | 145,774 / 145,774 |
| OpenGL renderer (gl.dll) | `██████████████████████████████` 100.0% | 67 / 67 | 23,785 / 23,785 |
| Direct3D 8 renderer (dx8.dll) | `██████████████████████████████` 100.0% | 135 / 135 | 22,888 / 22,888 |
| Model code (pmd.dll, psm.dll, skmod.dll) | `██████████████████████████████` 100.0% | 314 / 314 | 64,006 / 64,006 |
| Image, sound and other loaders (loaders.dll) | `██████████████████████████████` 100.0% | 74 / 74 | 24,131 / 24,131 |
| Sound, input and client (ds8.dll, input.dll, client.dll) | `██████████████████████████████` 100.0% | 166 / 166 | 27,412 / 27,412 |
| **Total** | `██████████████████████████████` 100.0% | 12,337 / 12,337 | 1,644,186 / 1,644,186 |

Of this, 105 functions (38,807 bytes) come from source that our tools generate: the functions that connect the modules. The game classes were first drafted by a tool and are now written and maintained by hand. 4 matched functions still have a placeholder name such as `sub_1cb40` or `vf_87`, and some members one such as `field_e30`. The original names of private functions and members are unknown; most have a descriptive name of ours, with the reason for it in [config/names.json](config/names.json). "Functions" includes the small pieces the compiler adds, such as start-up code and exception handlers. 2,393 of the matched ones are clean-up code for exceptions; the checker compares it together with the function it belongs to.

3,374 of the matched functions use at least one variable or helper whose original name is unknown. There the bytes prove the code, and the checker proves that our source always means the same thing by our name for it.

68 of the matched functions (42,815 bytes) contain a small helper in inline assembler, because the original had it there. Every such helper is on an approved list with evidence that the checker tests ([config/assembly.json](config/assembly.json)). A further 91 functions (12,777 bytes) come from separate assembler files, which the original had for the fast versions of the vector and matrix routines ([src/p3shared/simd](src/p3shared/simd)). The checker proves this from the original machine code. All other assembler is rejected.

Not part of the game and not counted above: `granny.dll`, a library of a third party. We reconstruct only what the game uses.

| Library | Byte-identical (STRICT) | Functions | Bytes |
|---|---|---:|---:|
| granny.dll, part the game uses | `██████████████████████████████` 100.0% | 2,502 / 2,502 | 228,700 / 228,700 |

<!-- progress:end -->

The target is the **GOG version (1.0.1)**. Two functions in its `duke_base.dll` were edited by GOG after the game was built. They are
compared with the unedited official 1.0.1 patch and reported separately.

**What counts.** Only exact matches. "Nearly the same" is not counted, and neither is a function where some address is still unproven.
Third-party code is left out of the totals: the Microsoft C runtime, Granny, Ogg and Vorbis, and the launcher `dukenukemmp.exe`.

**Sound libraries: done.** `ogg.dll`, `vorbis.dll` and `vorbisfile.dll` did not need to be reconstructed. Compiled from the public Xiph.Org source of
December 2001, all three files are identical to the originals except for the build time stamps ([details](docs/sources.md)).

**What it does not show.** The numbers compare function by function. The linked programs are compared too, and `loaders.dll` and `input.dll` are identical files except for the build time stamps; the others are not yet
([docs/linking.md](docs/linking.md)).

</details>

**The original program is the judge.** The game was built with Visual C++ 6.0 (Service Pack 5 with the Processor Pack). We use the same
compiler. It is sensitive to how code is written, so an exact match also rules out many wrong guesses about the source.

**Other sources fill in what the bytes cannot say:**

| Source | What it gives us |
|---|---|
| `pmd.dll` from the game itself | Left-over debug information: original names, types and class layouts for the core of the engine |
| Names exported by `p3shared.dll` and `prism3d.exe` | Original C++ function names, for `p3shared.dll` mostly with their parameter types |
| Property tables in `duke_base.dll` | Class and property names of the game objects, with their position in memory |
| `p3builder.exe` from the level editor on the CD | A build of part of the engine without optimization, which shows the original order of statements and small helper functions |
| The CD version, the 1.0.1 patch and the demo | Other builds of the same code |
| Public source of zlib and the Independent JPEG Group | Parts of the decompression and JPEG code in `p3shared.dll` |

These are only clues. The target program decides whether they fit.

A few rules keep the result honest:

- No tricks: no original machine code pasted into the source. Assembly appears only where the original programmers wrote assembly, with evidence for each case.
- A name we had to invent is never presented as original.
- The checker is tested with deliberate mistakes that it has to reject.
- Results that were accepted once are checked again on every run.

## The port

[`port/`](port) turns the same source into native 32-bit and 64-bit programs. Window, picture, sound and input are written on SDL3 and OpenGL instead of DirectX. It is a separate layer and never changes `src/`, which stays the reconstruction.
Sound, models and OpenGL have threads of their own, and the results are the same to the last bit with and without them.

Read more: [design and measurements](port/docs/ARCHITECTURE.md), [building](port/docs/BUILD.md), [platforms](port/docs/PLATFORMS.md), [how it is compared with the original](port/docs/ROUNDING.md), [how the engine makes a picture](docs/engine.md),
[bugs of the original](docs/original_bugs.md).

## For developers

`python -I tools/build.py` makes the original programs of the game from the source, all but `granny.dll` ([details](docs/build.md)). A short test beside the original found no difference in behaviour ([details](docs/runtime.md)).

This repository holds source code, tools and documentation. It does not contain game data, original programs or compilers.

| To do this | You need |
|---|---|
| Read or study the source | Nothing else |
| Compile it and compare it with the original | Windows, Python 3.11 or later with `capstone` and `pefile`, Visual C++ 6.0 SP5 with the Processor Pack in `C:\tools\msvc6_sp5_pp` ([details](docs/toolchain.md)), your own GOG copy of the game in `assets/gog`, and the official 1.0.1 patch files in `research/ref/patch` |

```powershell
python -I tools/pelib.py              # check that the game files are the expected version
python -I tools/verify.py --report    # compile everything and compare it with the original
python -I tools/readme.py             # update the progress table above
```

<details>
<summary><b>Source tree</b></summary>

| Directory | Contents |
|---|---|
| [`src/duke_base`](src/duke_base) | Game code |
| [`src/p3shared`](src/p3shared) | Shared engine library |
| [`src/prism3d`](src/prism3d) | Engine and main program |
| [`src/pmd`](src/pmd) | Character model driver (pmd.dll) |
| [`src/gl`](src/gl), [`src/dx8`](src/dx8) | OpenGL and Direct3D 8 renderers |
| [`src/psm`](src/psm), [`src/skmod`](src/skmod) | Static and skeletal model drivers |
| [`src/loaders`](src/loaders) | Image, font and shader loaders |
| [`src/ds8`](src/ds8), [`src/input`](src/input), [`src/client`](src/client) | Sound, input and client |
| [`src/vexgen`](src/vexgen) | Functions that connect the modules, shared by several programs |
| [`src/include`](src/include) | Headers |
| [`port`](port) | The native port on SDL3 |
| [`tools`](tools) | Comparison, analysis and generators |
| [`config`](config) | Compiler and game file hashes, list of source files, accepted functions |
| [`db`](db) | Generated lists of functions and names |
| [`docs`](docs) | [Findings](docs/findings.md), [how the engine makes a picture](docs/engine.md), [bugs of the original and mistakes of ours](docs/original_bugs.md), [plan](docs/campaign.md), [Toolchain](docs/toolchain.md), [matching rules](docs/matching.md), [linking](docs/linking.md), [source patterns](docs/idioms.md), [external sources](docs/external.md), [public source used](docs/sources.md) |

[AGENTS.md](AGENTS.md) has the working rules for contributors.

</details>

## Support

The project is free and made in spare time. If you enjoy it, you can [buy me a coffee on Ko-fi](https://ko-fi.com/missingno7). A star, a bug report or a test on a device from the table above helps just as much.

## Legal

This is an unofficial project for study and preservation. It is not affiliated with the owners of Duke Nukem, Sunstorm Interactive or SCS
Software. You need your own legally obtained copy of the game.
