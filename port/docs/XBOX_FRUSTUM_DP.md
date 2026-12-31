# Optional ordered scalar sphere-culling accessor reduction

`DUKEMP_XBOX_FRUSTUM_DP` is OFF by default and applies only to the
core prism3d source unit. Original source remains intact. The existing
constructor-preserving O0 scalar routine performs seven out-of-line
vector accessor calls per plane (up to 42 for six planes). The
candidate uses the same accessor to obtain component zero once per
position and once per plane (up to seven calls), after the original
dirty refresh. All multiply/add/subtract/add operations, comparison,
plane order and early exit remain unchanged; no SIMD regrouping,
approximation, matrix or frustum creation change.

Independent exact pinned target compilation: normalized OFF object
13,790B SHA80a5fc9e (same original normalized member), ON13,686B
normalized SHAa7bb0bb8d2f84911e165fa570bd99dda8e9eae28775e538e69cf5cb425922c3c.
All46 external identities, all28 COFF sections and exact grouped
constructor .CRT$XCU DIR32 relocation retained; text6334→6270.
No measured per-function frame time. R47 actual normal rendering
receipt at original save: 2029 presents, 248597 draw calls,
162370 indexed draws and9485813 submitted vertices. The source has
35 direct call references across28 .cpp units (not all necessarily
active; existing alternate batched path untouched). This demonstrates
relevance, not measured attribution.

Detached fixture uses original vector classes and independent ordered
binary32 oracle, finite inputs and signed zero only, boundary and
random cancellation cases, synthetic dirty refresh model explicitly
not a real engine frustum-update test. Root ran actual host O0/O2/Os
OFF and ON: six PASS, each 1749090 assertions /249870 cases.
Independent pinned target O0/O2/Os OFF and ON compiled. No native
runtime or gameplay performance claim; no production activation.

From repo root:
```sh
cat port/tests/xbox_frustum_dp_prefix.inc port/functions/rend_projection.cpp \
    port/tests/xbox_frustum_dp_suffix.inc > /tmp/duke-frustum-dp.cpp
for opt in O0 O2 Os; do
    for on in 0 1; do
        clang++ -std=gnu++98 -fms-extensions -fno-builtin -ffp-contract=off \
            -Wall -Wextra -Werror -Wno-sign-compare -isystem src/include \
            -DDUKEMP_XBOX_FRUSTUM_DP=$on -$opt /tmp/duke-frustum-dp.cpp \
            -o /tmp/duke-frustum-dp
        /tmp/duke-frustum-dp
    done
done
```
