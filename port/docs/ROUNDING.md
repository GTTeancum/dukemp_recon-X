# Rounding and order of evaluation

The original was built for the x87 unit of the processor: it works out expressions in double precision and rounds only what it stores. The compilers of the port round every step to a float. `src/` stays as it is;
where the difference counts, `overlay.json` says so (`port_only`). The port does not work in double precision everywhere: that costs speed on ARM, rules out SIMD, and did not make the runs equal when it was tried (2026-12-28).

Difference and deviation are not the same: a last bit that never leaves the picture is left alone. What counts is what reaches random numbers, collisions, monsters, scripts, or can be seen.

## How it is compared

`tools/runs.py` plays a demo in a disposable copy of the GOG version and in the port, with the same clock (33,333 us a picture), the same start of the random numbers and with every sound over at once. For each picture it writes
the place in the sequence of random numbers, every object (place, speed, turn, as bits) and the shaders in the order in which they are drawn. Demos 000 to 003, 1,701 pictures each.

| Compared | Result |
|---|---|
| the original with itself, twice | the same objects, random numbers and shaders in all four demos. The order of shaders can depend on where Windows puts memory (below) |
| the port without its optimizations (`DUKEMP_PLAIN=1 DUKEMP_JOIN=0 DUKEMP_THREAD=0 DUKEMP_ASIDE=0`) with the port with all of them, also OpenGL ES 3 | the same bits, all objects, random numbers and draw calls. No optimization changes anything that is compared here |
| the port on Windows (x64) with the port on ARM, 64 and 32 bit | the same bits, all objects and random numbers |
| the original with the port before the corrections below | random numbers the same in 1,251, 568, 986 and 577 pictures of 1,701 |
| the original with the port now | random numbers the same in all pictures of all four demos |

Without the switch for sounds the original differs from itself: it asks the sound card whether a sound has ended before it removes an exploded grenade or the flash of a punch, and before a monster talks again. The port does the same.

## Corrected in the port

| What | In the original | What it did | Port |
|---|---|---|---|
| the time of the level | a double; Visual C++ 6 drops the cast to float unless the value is stored (303 of 454 places, read from the machine code) | a flame, a flash or an attack ended a turn too early or too late, and all random numbers after it were others | not rounded, all of `src/duke_base` |
| how long a turn takes (`loc_tdelta`) | a double of whole microseconds; 160 of 244 places go on with it unrounded | in the four demos one bit of one object; timers that count down to 0 can end a turn apart | not rounded, all of `src/duke_base` |
| when something is due, `began + takes` | the sum is compared as a double | the same for scripts, attacks of bosses, things that are thrown | 22 sums in double. 18 read in the machine code; the grenade that seeks and two of the porkchopper by analogy |
| the first turn of debris and gibs | the turn has a tiny length and not 0; when that is negative the pieces come a turn later | the same | the same subtraction |
| arguments that take random numbers, 29 places | Visual C++ 6 works out the last argument first (asked for each place) | yaw and pitch, or x and z, had each other's number: debris, sparks, dust, electricity and explosions looked different | temporaries in the order of the original |
| debris that hits a wall | bounces if the length of the normal, cut to a whole number, is 1 and not 0. Of a normal of length one the last bit decides | some pieces bounced that flew on in the original, and the other way round | normal and length in double, as at `0xc7560`, `0xc8400`, `0xc87e0` |
| `sys_rand()` | `n * (1.0f / 32767.0f)` goes on unrounded, and that float is a little below 1/32767: at most 0.99999999907 | as a float the greatest one becomes 1, one call in 32,768. `(int)floor(sys_rand() * count)` is then `count`: the place to start behind the last one, and a crash | gives a double |
| what is cut to a whole number, `(int)(...)` in the code of the game (`PORT_CUT` in `prelude.h`), and two places of the assault rifle without a cast | worked out in double. Of some 400 such places in the machine code 5 cut a value that was rounded before; those are variables, which the port rounds too | `(0.6 - 0.3) * 100` is 29 and was 30: the range of the sizes of debris, so other sizes from the same random number. An arc had 18 solid pieces and not 17. The rifle could shoot a turn early (from the code, not seen) | only these expressions in double |

The order of arguments was a fault of the port and not rounding. It and the ranges never showed as another random number, because as many were taken as before; they were found by asking why something looked different.

## What it costs

Instructions of the main thread for a picture on a Raspberry Pi 5, before and after, demo 002 and 003: 64 bit 3.09 and 3.11 million, 2.81 and 2.63; 32 bit 3.73 and 3.78, 3.43 and 3.19. Demo 003 needs less because other things happen in it now.
The turn and `sys_rand` in double cost nothing that can be measured: 64 bit 3.12 and 2.63 million, before 3.11 and 2.63; 32 bit 3.75 and 3.19, before 3.76 and 3.19.
So at most 1.5 %, and nothing in the loops over vertices or particles that use SIMD.

## Accepted

| Difference | Size | Why it stays |
|---|---|---|
| places and speeds of objects | mostly below 0.001; the player up to 0.035, monsters up to 0.02 of a level some thousand units wide | no random number, collision or decision differed in the four demos. Exact numbers would need every expression in double, and SIMD would have to go |
| debris that only just touches an edge | 2 of 223 pieces fly another way | only seen; decided by the last bit of the place |
| the camera while it begins to follow | up to 1.7 for a few pictures, then the same again | its spring has a dead zone, so 0.001 decides in which turn it starts. The spring in double was tried and changed nothing |
| order of solid shaders, decals and semitranslucent surfaces | see below | depends on the heap of Windows |
| order among translucent things without a center | [UNSET.md](UNSET.md) | the original sorts by what was left in memory |

## Order of drawing

`rend_if.cpp` has five pools. Solid, decal and semitranslucent surfaces are ordered by the **address** of the shader, translucent ones by priority and distance, the 2D ones by priority and then by address.

Shaders lie in blocks of 256, so inside a block the address is the order in which they were made, and the port sorts by that number. Between blocks the original depends on where Windows puts them: in the same demo with the same clock the blocks 3 and 27 changed places
from one run to the next, and in `demo002` block 11 always lies below block 10. In 2D pictures no pair was the other way round (17,763 pairs).

To see what it can do, the port was built with all blocks in reverse order: 1,306 of 1,532 pictures had another order, the states were the same. In 24 pictures (640x480) the difference was one step of 256 in most pixels, and at most 91 pixels differed by more than 8.
So the port keeps the order in which the shaders were made; it is the only one that does not depend on chance.
