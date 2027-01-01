# Original Graphics menu: native 720p diagnostic

The original menu filters every enumerated mode through a fixed 4:3
aspect test. The Xbox renderer already enumerates the real qualified
1280×720 mode; it was not selectable through the original UI. Add a
separate default-OFF `DUKEMP_XBOX_GRAPHICS_720P_MENU` option requiring
Xbox core, dual-color 720p, D16, and true widescreen. Its sole edit admits
an already enumerated 1280×720×32, D16, zero stencil/alpha, 60 Hz mode.
It does not add a mode, force a mode, alter a setting, alter the original
4:3 test, or change the original mode-list/selection/accept owners.

## Exact source and host checks

- Root generated overlay source SHA-256
  `3d7ff33998ba0601c4914c6852e8d9e058e4e30f0c1b78ec41ccf444de5c5b33`.
- Actual target disabled object and all other 316 Duke archive members
  reproduced exactly; actual candidate changed only the Graphics TU.
- Original add-mode, mode filtering, string matching and ID 9 cycle
  exercised with 27 checks per O0/O2 × OFF/ON arm, all 108 passed.
  `port/tests/xbox_graphics_720p_menu/run.py` reproduces the source checks.
- Native link preserved 198 constructor triples and 89 imports.
  Private test build SHA-256
  `cc99c1858aeed6f7f8db249f694b665316c13af4516d61d37efd9e2aaa63be4c`.
- 32-bit color is unchanged. D16 depth is the separately qualified
  depth-only option; original 4:3 remains available.

This is not release qualification. The independent native display
fixtures do not establish full-campaign memory or sustained 30 FPS.
A previously ordinary UI-configured Demos Off test profile is used to
isolate the genuine mode selection; blank-profile attract behavior is
still a distinct unresolved memory-pressure case.

## Actual ordinary guest UI

On the retained, genuine Demos Off preferences profile, the original
entry loaded the original 640×480 main menu. Physical HID Down/Left/Return
entered Graphics options. The original resolution displayed 640×480×32
at frame 4498, then one genuine Return on resolution ID 9 selected
1280×720×32 at completed native frame 5290. All quality controls remained
unchanged. These are real menu results, not a mode-setting simulation.
The first genuine Accept reopened 640×480 (source 621–625), exactly the
original `accept()` early device-name normalization and `read_settings()`
path; frame 5778 showed the old choice again. This is not yet 720p mode
activation. The ordinary second selection is required to exercise the
mode-setting branch after normalization.
Second genuine resolution selection and Accept (frame 6043) completed
ordinary shutdown at source serial 626 (checked display close status 5,
6109/6109 completed presents), exact `1280x720x32` init at 627, native
PBGL init at 628–630, and return to original main menu at 631–633.
Actual 1280×720 pitch 5120, third real context, GL error zero, 6128
completed presents and 3390 free physical pages were observed immediately
after reopening. Thus ordinary UI mode activation is demonstrated, not
just listing. No fresh 720p campaign-control or sustained FPS claim yet.

## Ordinary 720p New Game frontier

The same guest accepted real Normal selection (`new 1`, source 634),
loaded original E01 intro (658), attached avatar/camera (690), showed
original story (private completed native frame 8519), accepted ordinary
Return (705–706), and naturally hid TV at 707. The original normal
transition allocated E01P01_A01, connected and acknowledged player spawn
(818–822), loaded camera (825), then reported original city-loop admission
error (826), saved genuine intro and A01 state (827–829), and loaded HUD
(838) and original sky (839–844). The sky allocation listed A01 only,
not intro, after normal registry removal. This is farther than the blank
profile attract demo, not completed controllable first-level gameplay.

Last completed native display 8743/8743 at 1280×720 (GL error 0) had 120
physical pages free. Valid census f8738 free719, CRT footprint
21,622,784 bytes; f8742 free319, CRT footprint 24,526,848 (arena + mapped
regions), used 20,437,752. Later resource 571 attempted/570 completed,
texture 109 mip 1, 64×64, free279, no returned resource result. A genuine
unexpected source entry restarted the guest; runner stopped with no
persisted explicit abort, so the cause is not established. No first-map
completed image/control or sustained 30 FPS is claimed. Source ownership
and measured memory budget remain the next priorities.

The CRT footprint increased 2,904,064 bytes while used fell 798,944
and free increased 3,703,008; top was only 32,368 bytes. This suggests
retained interior free chunks rather than active allocation growth. It
does not establish a safe trim policy. Independent transition owner
receipts show game/asset factory live storage falling 309,240 bytes and
Granny live storage falling 485,608 bytes; normal old-world retirement is
real. The GPU mode restart also reconciles old display 938 pages + 133
named texture pages + one residual against 1072 reclaimed pages; the
new 720p display uses the expected 2922 pages. No material old-display
leak is demonstrated.
