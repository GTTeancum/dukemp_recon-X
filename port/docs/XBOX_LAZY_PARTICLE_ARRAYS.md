# Optional deferred ordinary particle/debris backing

Original particle system `alloc()` computes its existing scaled maximum
capacities, then eagerly allocates entire 148-byte particle records and
120-byte debris records even though legitimate source readers traverse
only live/unused lists. A real first addition can create the exact same
full backing owner, contiguous and stable until original destructor;
source caps, quality, allocation order of sorted scratch, zero/init
fields, slot order, reuse, update centers, render lists and release
unchanged. No deferred backing if live slots already exist. Option
`DUKEMP_XBOX_LAZY_PARTICLE_ARRAYS` is default-off, Xbox core only and
one exact `duke_base/particle_system.cpp` TU; original src unchanged.
Full 599 CMake rows differ only selected TU and exact approved overlay
baseline 71950fdb… to ON f9b6d393…. Actual known Pigoid scripts and
ordinary particle use observed on first map; simultaneous actual idle
owners and physical saving not measured.

Native positive fixture `port/tests/xbox_lazy_particle_native/generate.py`
extracts approved generated original source lifecycle functions and
same header layouts, uses synthetic ordinary positive heap allocations
and known noncolliding motion, sorting/render list, null server/empty
update, expiry/reuse, release. Exact generated source SHA256
8c26460241fb6296973797687ac49bedc79e7cdcefb13d9b8d1b9157eb8466b7.
Actual standalone pinned NXDK i386 fixture owner `_duke_xbox_lazy_particle_fixture`
152B mapped0x30000, exact allocator21 owner audit, XBE f7b9dca9…,
ISO4240cd34…. Actual independently captured duplicate stable terminal
seq2/status1/hold0 PASS514 checks (261/253); baseline seven owners initial
and peak88336 requested bytes, all seven freed; candidate initial one
16B sorted owner, peak five owners2336 bytes, all five freed. Both zero
live bytes, same12 scale calls,2 draw calls/4 draw nodes,2 shader and2
sound releases. This is a real positive detached native lifecycle and
requested storage result (86,000B difference for this test shape), not
real campaign physical saving or GPU output claim.

Actual canonical raw target OFF28493 normalized
14d1ad4f17a144736d15d0f543e67dd67452b8c221d0ba05611e6e1aa392c095 exact
old; ON29768 normalized79f82cee1083db5275aa96ef84b780629373744668c13b26c83743226db5b60b.
Original archive member210 actual29549 SHA9c491b1bef96d7a6442e5f36ee805c01f75c74687610b87f337f3791a0ca77ae,
ON30889 normalized e4394a7ec98f7b4702bb081eba335c26cb6955ed042594a9910b8329ab75daa8.
Root namespace exact OFF; R59 isolated from R58 only argv26 archive
member210 changes out of317, baseline map replay exact except timestamp.
Four new original-source defensive diagnostic literals; shared XMM
owner earlier047 unchanged, original imports `_abort` and
`_error.duke_base` retain existing real owners; all prior globals,
private functions, module/ctor audit and 30 original named receipt
initialized bytes/writable ranges/owners retained. XBE
5b7d16c151a44ccd24e47cf836126ba1bd5fec19f9027d075f8313f1e8e0a7ce;
ISO dc22ae1fe94c612e5bbbf6f717c7b62fca130929feb3bb558cf77a95587f104f;
27 exact private disc identities except XBE. Normal R59 trial from
new higher small rooftop checkpoint, no actual real game saving yet.

### R59 ordinary first-part trial

On the unchanged R59 executable, cold boot and the original Load Game,
My Game 2 and Play controls restored e01p01_a01 (connection ACK745).
The actual F9 confirmation and second F9 restored e01p01_a02 (ACK953),
then submitted frame5698 showed the independently saved high roof,
HP68, pistol154, pipe bombs8 and one Nuke. Real right/jump edges reached
the next metal catwalk (frame5747); subsequent enemy damage left HP44
at frame5770. The host's preconfigured 850-second diagnostic deadline
ended this trial; it was not a guest abort (empty reason/detail, no
persisted abort). No newer checkpoint or completion was established.
At sampled active frame5764, 1448/1448 resource operations completed,
GL errors0, 1030 physical pages available, 14/14 texture retirements.
Comparisons with earlier runs have different live resources and route
histories, so no real-game particle-only memory saving is established.
The next trial uses the same verified initial save and executable; only
the host diagnostic duration is extended, not any game setting/state.

R59 second ordinary trial again cold-restored the exact high-roof pose
(ACK953/frame1305). Actual fresh right/jump and fire inputs reached
catwalk frame1533, HP68/pistol153; later combat frame1570 HP20/pistol151.
First automatic original death recovery completed ACK1086 and restored
frame1618 with HP68/pistol154/pipe8/Nuke1. The next actual combat attempt
reached crouch tutorial at frame1662, HP68; real crouch/fire inputs
then frame1690 HP20. The second automatic death progressed through
replacement map restored/allocated (1163/1164), old-world disconnect
requested (1165), then the first disconnect message (1166). Completed
presents stopped at1703, physical free pages51, resource4673/4673,
GL errors0, no persisted abort. The host's bounded frame wait ended the
run, not a guest abort diagnosis. This is a genuine intermittent
recovery blocker; first recovery in the same run succeeded. Current
cache/source ownership and phase differences need investigation, not
an assumed kernel or renderer cause. The affected working disk is
separate from the unchanged verified high-roof save. Full Part1 remains
uncleared; no synthetic state progression.
