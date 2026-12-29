# Controls

One table of actions for keyboard, mouse, gamepad and the controls on the screen: `include/actions.h`. `src/` is as it was; what is changed in it stands in `overlay.json`.

| Part | File |
|---|---|
| Actions, their triggers, conflicts, layouts of a gamepad, dead zones, which device is used | `engine/controls.cpp` |
| Controls on the screen, buttons of the player, the page for their places | `engine/touch.cpp`, [TOUCH.md](TOUCH.md) |
| OPTIONS, CONTROLS | `game/ui_hdl_options_controls.cpp`, with the script of the original (`scr_options_controls.sc` of the game's data) |
| Names of buttons, triggers, sticks | `platform/sdl_gamepad.cpp`, `port_pad_title` |

## Actions

- The impulses that `input.cfg` names, as in the original, without the four of the free camera.
- Commands that had a fixed key only: menu and back, pause, quick save, quick load, restart, skip a film, help, screenshot, and each weapon.

All are bound with the triggers of the engine, `bind_imp` and `bind_cmd`, and kept in its `config.cfg`. An action on the screen presses a trigger of its own, so it goes the way of a key; no logic of the game stands twice.
A key can be an impulse and skip films at once (Space, A), because one of them is of use in a level and the other in a film.

New triggers beside those of the original: `js_lt`, `js_rt`, `js_dleft` `js_dright` `js_dup` `js_ddown` (cross), `js_rleft` ... (right stick). A line `unbind` in `config.cfg` keeps a default away that the player has cleared; `input.cfg` would bring it back at the next start.

## Rules

1. **Nobody can lock himself out.** Escape always opens the menu and cannot be bound to anything else. One button of a gamepad always opens it: it can be moved, not cleared, and nothing takes the last one. Enter, the arrows, the left mouse button and A cannot get a
   command that works in menus. In menus B goes back, whatever it is in the game, and the sticks and the cross always choose. The menu button on the screen cannot be removed.
2. A trigger has one action. If another one loses its trigger, the menu says so: "QUICK SAVE : NONE NOW".
3. The page that asks for a trigger takes what comes first from any device. Escape, CANCEL, a tap beside it, or 8 seconds end it without a change. CLEAR takes away all triggers of the line; Delete only those of the keyboard and mouse, X only those of the gamepad.
4. What the player uses last decides about the controls on the screen: they go with a key, a mouse button or a gamepad, and come with a finger. The first finger only brings them back.

## Gamepad

| | ORIGINAL (`input.cfg`) | MODERN |
|---|---|---|
| A, B, X, Y | jump, attack, kick, pipe bomb | jump, kick, attack, pipe bomb |
| LB, RB | zoom, look | weapon before, after |
| LT, RT | weapon before, after | look, attack |
| Back, Start | weapon before, **menu** | quick save, menu |
| L3, R3 | quick load, quick save | zoom, quick load |

Bold: other than in the original, where Start is the weapon after and nothing opens the menu; the right trigger, which was the same button there, has that now. L3, R3 and the triggers did nothing of their own. A also skips films.
On the Vita, which has one pair of triggers, Back is the weapon after. "YOUR OWN" is what the player has bound; it is still there after he has looked at the other two. LEFT and RIGHT STICK DEAD ZONE (`joy_deadzone`, `joy_deadzone2`, 10 to 90, 50 as in the original) say
how far a stick has to go until a direction counts. A direction that is held in a menu goes on after 0.4 s.

A `config.cfg` of an older version (without `port_controls`): bindings stay; what lay on Start and Back goes to the triggers too, what lay on the stick to the cross too, and Start is the menu.

## Pages

KEYS AND BUTTONS, GAMEPAD, TOUCH SCREEN (only with one). LB and RB, or left and right in the line PAGE, turn them. Twelve lines are shown, as in the original; the list moves when the choice goes over its edge, with the wheel, page up and down, home and end, the two arrows (those of LOAD GAME),
or with a finger. A finger that has moved chooses nothing. Texts that are too wide are made narrower. The page opens where it was left. In LOAD GAME the wheel and a finger turn the pages of four.

A longer list in another window: call `port_input->list_here(top, bottom, line)` in each frame while it is shown, and go `port_input->list_steps()` lines; `port_input->list_end()` if it cannot go further.

## Pause

"pause game" stops the level and lets it go on; the screen says PAUSED. The command `pause` of the console is still that of the original, with its free camera, which counts as cheating.

## Tests

`tests/controls.py`: keyboard and mouse, gamepad alone, fingers alone, changing between them, an old `config.cfg`, and the pages in four shapes of the screen. Also `tests/run.py input touch pad`, `tests/play.py menus saves`. They ignore a real gamepad (`DUKEMP_TEST_PAD=0`) or pretend one (`1`).
