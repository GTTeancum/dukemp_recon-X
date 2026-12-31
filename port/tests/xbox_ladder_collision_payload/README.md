# Optional ladder-top typed collision payload

The original ladder-top source already performs normal clearance and
support collision checks, then selects the existing first collision
descriptor. The optional Xbox core-only branch uses the ordinary
vdatalist_t typed payload accessor (as adjacent original consumers do),
while preserving original geometry checks, order, edge ownership,
state transition and null behavior. Only player_state_6.cpp receives
the option guard. No new movement, collision calculation or state is
introduced and no current gameplay fault is claimed. Default OFF.

Detached corrected-only fixture consists of pinned original collision
history and typed list storage operations; synthetic times and opaque
local entity identities only, no raycasts, geometry or live game
objects. Actual root O0/O2 host tests PASS166,367 checks,2,186 cases,
12,030 descriptor adds/removals and 16,402 valid first-payload/null
queries, host typed descriptor104 bytes. Actual pinned i386 Xemu PASS
same counts and correct descriptor92 bytes; two identical 48-byte
terminal records. The original cast is not evaluated in any fixture.

Actual isolated core Release CMake config OFF/ON passed with 599
commands per config, only one opt-in source define. The ON object
adds the ordinary inline typed get_data symbol when using this full
Release configuration (70 existing global symbol names unchanged,
71 with accessor). Pinned independent -Os comparison had identical
50 global names; no game activation or claim of net physical savings.
Native corrected fixture XBE SHA256
6e7cd72afe91e893dc8d66e0659bb01ecc2a3ead26a398ff8cfc39c3cdc51a2e.

    sh port/tests/xbox_ladder_collision_payload/build_native.sh NXDK LLVM_BIN NEW_OUT

Normal game qualification remains separate. No unsafe baseline run.
