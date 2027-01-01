# Optional exact original ordered sphere-distance predicate reuse

The original distance pretest computes plane 4 signed dot, then calls
its original ordered sphere predicate, which computes that same dot when
plane 4 is reached. This separate optional default-OFF target O0 candidate
reuses the binary32 result only for that comparison and reduces repeated
vector accessor calls. Original dirty refresh, plane ordering, exact
positive/negative conditions, number of planes, state and outputs are
unchanged. No visibility rejection rule, draw order, quality changes, or
held backend work. Requires the existing qualified ordered scalar frustum
profile; cannot combine with rejected projection memo. This is a candidate
for detached timing, not a claimed material game performance gain.

Actual host exact ordered binary32 oracle root independent tests passed
all twelve O0/O2/Os × OFF/ON × strict/default FP configurations, each
2,436,817 checks, 187,447 cases, exact outcome distribution 30,197 distance
rejects / 84,138 sphere rejects / 73,112 visible, modeled refresh3801,
exact flags, controls, errno and input/state. Nonfinite cases are isolated
host numeric arithmetic only. Exact pinned original O0 target stdin
original/absent/zero 13650 normalized SHA
`fe5c63c5c561e56a8b7dfa15d2315c36f6426a02ed6ab9496015c9979ad8bbf4`;
ON13670 `fbbaaaf237449639afdaa3186e562361f460ab6081fcf98b26fa15385e58c083`.
Exact generated original6819→candidate7903 SHA
`72fd1813b0a13437431ac1e375949f3ec125e0e122ddc634a19fe4403f9546e4`.
Original constructor and external symbol identities preserved, no new imports.

Detached synthetic finite native ABBA fixture linked nine exclusive
named owners with actual original and candidate O0 math, identical O2
QPC driver; XBE SHA
`b6868210691f5d5d8baca88d3a5b98acca54b236a349b2151250024935038e43`.
Five timing shapes (distance reject, all visible, first plane reject,
plane4 reject, mixed) each 4×65536 exact calls and independent ordered
oracle, 128 dirty/boundary cases. No actual engine-state modification by
fixture; dirty refresh modeled in fixture only. Actual native timing
pending, not part of normal game. Current actual 480p source scene
257 draws/present and broad client renderer cost do not identify actual
sphere-distance call frequency. No FPS or memory saving asserted.
