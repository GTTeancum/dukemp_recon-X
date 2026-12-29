# Values that nobody has set

The original reads some variables and members before anything has stored a value in them. What it finds there is not always chance: the same calls leave the same things on the stack. This page says what the original
was seen to find, what that does, and what the port does instead. `src/` stays as it is; the port gets explicit values from `overlay.json`. Nothing here relies on undefined behaviour in the port.

## How it was observed

`tools/watch.py` runs a disposable copy of the GOG version and stops it at chosen instructions (2026-12-28, Windows 11). Watches on memory named the last writer. The heap for debugging is off, because it fills new memory with a pattern.

- **Stack**: depends on the calls before, not on the system, unless the leftover is an address of a system library.
- **Heap**: depends on everything that was allocated before and on the heap of Windows. Windows XP of 2002 was not observed, so statements on the heap hold for Windows 11 only.
- The original takes the start of its random numbers from the clock, so two of its runs never have the same ones. Whether a value uses up random numbers was read from the code, not compared between runs of the original.

## Verified, and reproduced by the port

| Value | Seen in the original | What it does | Port |
|---|---|---|---|
| `spawner_entity_e::launch_spawned_entity`, `dir[1]`: the angle in which a crate or barrel throws out what is in it | always 2.554e-29, a return address in `p3shared.dll` (about 35 times, 6 levels; fresh, after another level, after save and load) | no turn: straight up with 750 | `dir` = 0 |
| `security_camera_e::follow_target`, `shot.skip_camera_collision`: the camera ignores walls | call of every frame: true in 5,544 of 5,546 (the lowest byte of the time of a frame, or of an address), 8 levels, 30 to 300 pictures a second. Call that switches the camera on: false in 11 of 11 | the camera is not pushed in front of a wall while it follows | true and false, by caller. **The port had false in both.** Of 11 cameras compared, 3 show another picture: `e08p02_a05` clearly, `e04p01_a03` and `e03p01_a01_r01` a little |
| `actor_player_e::play_foot_contact`, `hit` for a landing on a ladder | 20 of 20: (next to 0, next to 0, x of the player), left by `actor_mover_e::check_ground` | the dust is looked for at that place of the level, mostly far away; it is drawn, and uses random numbers, only if there is a floor | (0, 0, x of the player); was (0, 0, 0) |
| `game_base_proc_t::handler`, `started` | never 0: the highest byte of an address in a library (0x76 or 0x09) | a few frames at the start of a demo: which clock moves the animations | true; was false |
| angle of the light at a babe's bonds | 1.00401 = 501/499, an element of the projection matrix, 855 of 855 | one degree | 501/499; was 0 |
| angle of the light of a force field | 0 in 9,984 of 9,984 | none | 0 |
| `physics_t::trace_bound`, `plane`: the plane of a hit when the box is already inside the other thing. What is thrown or shot | always some direction, never 0. In 36 of 40 hits of pipe bombs one row of the bomb's own matrix or the way it just went, else parts of addresses or text, which the x87 still makes a direction of length one | the bomb bounces on the spot, slower each time, and stays there; which direction it is changes nothing (3 of 3 runs the same in two recordings) | up. **The port had 0**: the bomb then left the monster out for 0.3 s and fell through it. It exploded 26 and 48 lower, in one recording with other random numbers from there on |
| the same for players, monsters and questions of the game | a plane of an earlier clip, or anything | none seen: 1,469 such hits of a hovermech in `e02p03_a01`, all in step | 0 |
| angle of the light of the torpedo | addresses, 1e-25 and 3e-29 (7,032 times). The torpedo was made with a spawner, not in the fight with the boss | none | 0 |

`started`: that the byte is not 0 on another Windows as well is an assumption; it depends on where the libraries lie.

## Depends on what happened before; the port takes the usual value

| Value | Seen in the original | What it does | Port |
|---|---|---|---|
| `monst_gloppoid3_e::cloak_alpha`; in the campaign only the boss of `e06p03_a02` has it | 0 at each first load in a session and after the level before it (7e-43). After loading again: 0 three times, 0.14, 0.33, 1.0. Put into another level in a disposable copy, 60 times with loading, saving and starting again: 0 in 47, else 0.02 to 1, 13.3 and -0.24 | how far the boss is visible when it first fades in; the fade is shorter, so the random numbers after it differ | 0 |
| `player_state_15_t::end_time`: when the last sliding kick ended. Set when the player leaves that state, read when he wants to go into it | 0 or next to 0 in 17 of 20 starts; 1e24, 4e27 and 5e33 in 3 | the first sliding kick after a level begins is refused if the value lies ahead of the clock and, by the code, every later one until the player is made anew. A bug of the original | 0: the kick always works |
| Wozma, `field_b20`: which way her touch pushes the player | 0 in 7 of 9, (1, 0, 0) once, next to 0 once; nothing in the game ever sets it | the way of the push, and of the force of a joystick | 0 |
| Gatoroid, `leap_time` before the first leap | 0 or next to 0 mostly, 0.31, 0.92, and 3e20 once | how soon the first leap can come | 0 |
| Femech, `taunt_end_time` | 0 in 12 of 12 | when the first taunt can come | 0 |
| Porkchopper, `track_speed` and `track_dir` | 0, once 3e-29; `init` sets the speed | none | 0 |
| juke box, `waited` | mostly 0, else above it | none: the time to wait is 0 in all levels | 0 |
| security camera, `old_target`, `old_pos`, `last_position` | 0 in the first level, then anything | none seen: cameras in the first, second and third level of a session, switched on, off and on, are in step in all of 845 pictures | 0 |
| `actor_debris_e`, `box_rotation`: how the box is turned in which the drops of a splash of glopp appear; in the campaign the two spawners of the boss of `e03p03_a03_r01` | (0, 0, 0) in 815 of 831 splashes, up to 2 degrees in 15, (-350, 0, 100) once | where the drops begin; only seen, no random numbers | 0 |
| fire particles, `gravity` | 0 in 708 of 709, 0x80 once; the code asks for 1 | none seen | 0 (safety net) |
| `water_e`, list of visible waters at the first call | 0 in 9 of 12, else 0x08 or 0x63 | waves are worked out one frame earlier | 0 (safety net) |
| order of solid, decal and semitranslucent shaders (compared by address) | the order in which they were made, but for blocks of 256 that Windows put below an older one: in `e08p02_a05` as the first level 169 of 2,486 pairs are the other way round, the same on three starts; after `e03p03_a02` none | surfaces at the same depth, and semitranslucent ones that cover each other: hardly to be seen, measured in [ROUNDING.md](ROUNDING.md). Translucent ones are sorted by priority and depth, 2D ones by priority and then by address | always the order in which they were made |
| center of an effect that does not give one (`packet_flags` without 1) | what the last user of the memory left. 3,533 effects in two demos: 83 % within 2 of the origin of the object, 12 % farther, 5 % no usable number | the order among translucent things. Not the light: that needs the flag | the origin of the object; was the middle of its points, which the original never works out |

The last two are choices, not reproductions: the original has no fixed answer.

## Without effect

- `actor_player_e::draw`, `shot.skip_camera_collision`: a drawing for developers only.
- `security_camera_e`, `shot.rotation`: always written before it is read.

## Not observed

- The list of `particle_system.cpp` for debris, and small places that MemorySanitizer names (`vmath.cpp`, `physics.h`, `sound.cpp`): not watched in the original one by one. See the next section for what they do in the port.

## The safety net stays

Small local variables are 0 (`engine-flags` in `CMakeLists.txt`), new objects are 0 (`port_zeroed` in `include/prelude.h`). To see whether something still depends on the second, new memory was filled with other bytes (Linux, fixed step) and the states of
all objects and of the random numbers were compared for every frame:

| Runs | Bytes | States |
|---|---|---|
| `demo000` to `demo003`, a fight, saving and loading | 0, 0x3f, 0xbf, 0xcd | the same |
| all 84 levels, the player walks, jumps and shoots for 18 s | 0, 0x3f | the same but for `e03p03_a03_r01` |
| `e03p03_a03_r01` and `e06p03_a02` with the values above | 0, 0x3f, 0xbf, 0xcd | the same |

`e03p03_a03_r01` led to the box of the splash of glopp in the table above, which nobody had noticed. Without its value `e06p03_a02` differs too, so the comparison does find such places.

This says nothing about local variables, nor about what is only drawn or heard.
