# Real shared Xbox numeric formatting

Both V9 sound-disabled direct-level diagnostic and V10 normal
USB-HID New Game route reached actual HUD attach after real player
spawn but repeated original coords-token errors and hit identical
primary-thread dstring read fault at 0x79c16. The original HUD script
uses genuine numeric macros; source script_proc macro substitution
uses sprintf(number,"%f",value). The pinned SDK's original PDCLib
formatter had no implementation for %f/F/e/E/g/G and did not consume
their promoted double argument. Original source IDs and rectangle
coords were corrupted by empty formatting. Do not mask dstring
failure or force UI objects. Fix shared actual CRT behavior.

The target formatter generation starts with the exact pinned
public-domain PDCLib file, preserves the permission header and
original non-float code (including previously qualified null-string
handling), then replaces the empty float branch with a real
binary64 formatter backed by the existing pinned MIT FFC fixed
decimal implementation. Scientific/general round once from exact
decimal expansion, respect native promoted double consumption and
original conversion modifiers (sign, padding, precision, alt,
uppercase), including truncation termination for float buffers.
Actual supported domain: f/F/e/E/g/G, precision <=1074. Hex floats
a/A explicitly fail instead of silent fabricated output; no observed
game source use. No broader CRT rewrite and no matched src change.

Actual native V1 isolated receipt first8 checks passed, ninth
truncation held because SDK buffer termination needed correction.
Final V2 actual Xemu PASS9: original source macro shape fixed6,
mixed subsequent integer/string arguments, signed/zero width,
ties-even, g/e, exact vector format, alternate/signed zero,
snprintf truncation. Stable [1162564932,1413566284,827151174,
1414546258,1,48,1,0,9,0,0,0]. Reproduce with
tests/xbox_float_printf_smoke/build.sh using actual Xbox core numeric
object and pinned SDK. This is real native formatting evidence,
not actual game level success. V11b normal source keyboard game
candidate includes this owner and previously native-qualified
PBGL resource optimization. Campaign proof remains separate.

Actual V11b native ordinary startup with real USB Up and Return selected
New Game Normal (not a direct-map or sound-disabled diagnostic). The
original e01_intro server connected, original spawn ACK and entity found,
avatar spawned, camera script loaded and original scr_hud.sc read OK.
No repeated coords-token errors were observed in this run. Loading
screen was still visible at 442 actual presents; 7,444 draw calls,
55 uploads, 166 physical pages at last stable display. The native CPU
then remained halted in kernel with stack outside the verified primary
thread; exact thread/fault attribution is not established. This is
progress beyond the former HUD parse failure, but not playable-level
or campaign checkpoint completion. V11b XBE SHA256
5e56433efd91467039549bedfdacca6c2a1b01fd1d6c029d4d5d5b1c96dc4621.
