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
| the same for 21 recordings of play in different levels (jumping, kicking, grenades, rockets, pipe bombs, water, ladders), 1,500 pictures each | random numbers the same in all pictures, health and states of monsters too; places at most 0.01 apart |
| the same for fights with Wozma, Porkchopper, Gatoroid, Femech and Gloppoid3, for security cameras, at 20, 60 and 144 pictures a second, with saving, loading, starting again and going on to other levels | the same, but for the one picture in which the console command `give` is carried out |

Some values depend on chance in the original itself (a kick that is refused, how visible Gloppoid3 is after loading). There the port is compared with the runs that have the usual value, see [UNSET.md](UNSET.md).

What can hide a difference: until 2026-12-28 `tools/runs.py` kept one record for each number, and many pieces of debris or particles belong to one object and share its number, so all but the last were lost.
It also stopped reading the list of the original at a small object at the end of its memory, and counted objects that had already been told to go. All pieces are compared now, and `runs.py control`, part of the gate, checks that made-up differences are found.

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
| divisions by a constant | multiplies by the reciprocal, rounded to the type of the constant, or to a double if the dividend is one (each form asked for) | `v / 0.1f` is not `v * 10`: fades and blends ended a turn apart | the same product |
| text to number, `v_atof` | digits behind the point are multiplied with 0.1 as a float | sizes and times in the files of the game were a last bit off | the same |
| random waits and lifetimes, 29 places, and 15 variables with the time in them | double | something began or ended a turn apart | double |
| differences of two times | the first is stored as a float, the second stays a double | the same | the same |
| the helpers for vectors in `p3_vec3.h`, `p3_vec4.h` | results in the register are not rounded, but in `prism3d`, `input` and `loaders`, which were built with `/Op`, they are | lengths compared with a limit | `x87_t` in `prelude.h`: double, or float in those three |
| planes, side of a plane, line against triangle or box | double | a hovermech of `e02p03_a01`, which starts in a blocker, was let through and hung 45 lower | double |
| camera: `(previous + v).length() > 1` for the edge of its dead zone, and its spring | double | the camera began to follow some pictures earlier or later, up to 1.7 apart. This was accepted before; the cause is found | double |
| paths of trains and cameras, smooth values, sine and cosine, blend weights of the player's animations | double | places on a path | double |
| a point or vector through a matrix (SSE) | `(x + y) + (z + offset)`, and for w = 1 a factor of 1 - 2^-24 from the approximate reciprocal | where a rocket starts | the same order and factor, `port/functions/cpu.cpp` |
| waves of water and loose strips, `wave_set.cpp` | double | the last bit of the water's normal decides whether debris bounces off it: 3 pieces of one recording flew another way | double |
| `sys_rand()` | `n * (1.0f / 32767.0f)` goes on unrounded, and that float is a little below 1/32767: at most 0.99999999907 | as a float the greatest one becomes 1, one call in 32,768. `(int)floor(sys_rand() * count)` is then `count`: the place to start behind the last one, and a crash | gives a double |
| what is cut to a whole number, `(int)(...)` in the code of the game (`PORT_CUT` in `prelude.h`), and two places of the assault rifle without a cast | worked out in double. Of some 400 such places in the machine code 5 cut a value that was rounded before; those are variables, which the port rounds too | `(0.6 - 0.3) * 100` is 29 and was 30: the range of the sizes of debris, so other sizes from the same random number. An arc had 18 solid pieces and not 17. The rifle could shoot a turn early (from the code, not seen) | only these expressions in double |

The order of arguments was a fault of the port and not rounding. It and the ranges never showed as another random number, because as many were taken as before; they were found by asking why something looked different.

## What it costs

Instructions of the main thread for a picture on a Raspberry Pi 5, in millions, before the corrections of the last round and after:

| Demo | 64 bit | 32 bit |
|---|---|---|
| 001 | 1.839, 1.853 (+0.8 %) | 2.206, 2.235 (+1.3 %) |
| 002 | 3.099, 3.145 (+1.5 %) | 3.749, 3.822 (+1.9 %) |
| 003 | 2.634, 2.648 (+0.5 %) | 3.188, 3.224 (+1.1 %) |

The corrections before them: at most 1.5 %. Loops over vertices and particles that use SIMD are as they were.

## Accepted

| Difference | Size | Why it stays |
|---|---|---|
| places and speeds of objects | mostly below 0.001, at most 0.01 | no random number, collision or decision differed in anything that was played. Exact numbers would need every expression in double, and SIMD would have to go |
| the camera before the fight with Porkchopper | up to 0.46 for some 1.4 ms of its flight | its speed comes from `sqrt_rgh`, which on SSE is the processor's own approximation of 12 bits. The original differs from itself between processors; the port gives the exact root, as the original does without SSE |
| other uses of `sqrt_rgh`, `recip_rgh`, `div_rgh`, `vec3_mag_rgh` (reach of the queen roach and Wozma, spawners, lights) | 0.04 % | the same |
| poses of Granny | 4e-5 | double was tried: slower, and not equal either |
| order of solid shaders, decals and semitranslucent surfaces | see below | depends on the heap of Windows |
| order among translucent things without a center | [UNSET.md](UNSET.md) | the original sorts by what was left in memory |

## Order of drawing

`rend_if.cpp` has five pools. Solid, decal and semitranslucent surfaces are ordered by the **address** of the shader, translucent ones by priority and distance, the 2D ones by priority and then by address.

Shaders lie in blocks of 256, so inside a block the address is the order in which they were made, and the port sorts by that number. Between blocks the original depends on where Windows puts them: in the same demo with the same clock the blocks 3 and 27 changed places
from one run to the next, and in `demo002` block 11 always lies below block 10. In 2D pictures no pair was the other way round (17,763 pairs).

To see what it can do, the port was built with all blocks in reverse order: 1,306 of 1,532 pictures had another order, the states were the same. In 24 pictures (640x480) the difference was one step of 256 in most pixels, and at most 91 pixels differed by more than 8.
So the port keeps the order in which the shaders were made; it is the only one that does not depend on chance.
