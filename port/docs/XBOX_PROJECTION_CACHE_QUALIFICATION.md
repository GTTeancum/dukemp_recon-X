# Optional ordinary projection memo (not activated)

Current actual normal 720p intro QPC attribution identifies the original
client render/update handler as a broad inclusive timing scope, not an
exclusive CPU bottleneck. The original dirty frustum calculation derives
its projection matrix from the returned workspace extents and current
near/far/FOV. This diagnostic only memoizes those five exact positive,
finite, bounded binary32 input dimensions/values. Every call still obtains
the actual current workspace, preserving nested truewide behavior. It
never changes original matrix flags, frustum/culling, visibility, draw
order, authored aspect, render synchronization, or resource ownership.

The cache is private to the original single render thread; ordinary nearest
masked FP controls are checked and keyed. A hit must already have all
observed sticky exception flags from the original fill; other cases run
the unchanged original computation. No FP flags/control are written. The
optional CMake profile is default OFF, requires Xbox core and the qualified
scalar frustum profile, and explicitly compiles this exact owner at O0.

## Exact root qualification

- Baseline generated source 6819 bytes SHA-256
  `40f1315cb70feaf8c96b92d0cfee7289c1c407e5adbf9093c8ef18df4c2dc4c0`.
  Candidate 10810 bytes SHA-256
  `5952c0e1f71977a9e637213328023518a6a2f0d98043455f8c28cd7c5d7f353f`.
- Root actual pinned target O0 independent original/absent/0 stdin object
  13650 normalized SHA `fe5c63c5c561e56a8b7dfa15d2315c36f6426a02ed6ab9496015c9979ad8bbf4`
  identical; ON15168 `8a745139d3f2988d0df3fedf8c8736c545d9f4ee7afd447a7f013ae72259bbcd`.
  No original ctor identity removed; one CRT memcpy import, +100 B BSS.
  Fresh CMake exact generated candidate, only projection TU gets option,
  actual final optimization flag O0 (after release Os).
- Exact original/nested-workspace host fixture reproduced independently:
  18,536 cases and 407,792 checks per O0/O2/Os × OFF/ON under strict FP,
  15,371 actual memo hits in each ON arm, same matrix bits and controls,
  sticky flags, errno, all workspace calls and fallback checks. Synthetic
  math only; no game assets or guest state. Ordinary non-strict O2 host
  did not preserve sticky flags due to different auto-vectorized inactive
  lanes; **not qualified**. Do not enable unqualified optimized builds.
- Detached actual native finite-input ABBA fixture compiled and linked:
  five exclusive owners, separate actual original/candidate O0 projection
  TUs and identical O2 QPC driver, 5 profiles with 65,536 calls/arm;
  actual XBE SHA `a0b36b484cb92e1631f41a23209cb4d09a8ad54feca4a57c82f44ed2f117dec5`.
  Terminal receipt still pending at this checkpoint. No speed, FPS, memory
  or gameplay claim. Fixture source/test generator and build scripts are
  in `port/tests/xbox_projection_cache`, not integrated into game startup.
