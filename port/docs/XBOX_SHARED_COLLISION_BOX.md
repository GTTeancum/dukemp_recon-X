# Optional shared immutable default collision box

Original `object_e::build_collision_data` allocates 104 requested bytes
for six constant axis planes, material0, count6 and null next. Actual
object dimensions and contact offsets are separate inputs to original
query functions. The base default box and link/unlink implementation
have no source geometry mutation or observed address-comparison
consumer; actual map overrides retain their own geometry/ownership.
This optional Xbox-core-only, default-OFF owner shares one typed
initialized template for the ordinary base box, only frees nonshared
backing in build/destruction, retains exact six planes, dimensions,
query logic and object identities. No changes to src/. Model and map
custom collision owners are untouched. Model actual physical savings
are unmeasured; 104B per live default object beyond the first is only
requested byte arithmetic.

The actual retained R59/R60 p3shared group has 14 prior ctor pointers;
index5 is the original object TU aggregator. The primary synchronous
`port_open_module("p3shared")` completes those constructors before
stage4 and before original module/engine main stage7. Other original
aggregators do not construct default boxes or launch workers. ON
keeps one existing ctor slot with the same four original initializers
in order, then a typed template initializer; no new external imports,
no new module ctor, no thread or runtime allocator. One formerly used
TU malloc import removed; one original inline vec4 four-float ctor
COMDAT already present in earlier archive member018. Any eventual
normal isolated link must retain selected existing inline owner or
hold for an explicit ownership audit. No normal link/activation yet.

Root canonical OFF/ON configure: 599 commands each, only object_e.cpp
gets the new compile definition and the exact one-file overlay. Base
post-overlay source SHAfe3199c6652192a74a4909e3964e5eb7b219478dc2498d1f03ad4c75a8385ba5;
ON e574beeb4a0c794c455d16c01519e6b94864f05b5743bea57e63698fecbb716c.
Canonical target OFF36914 norm0858387050a2fb71bffa10857ff3c97702fa269fa5672777f0d75b40f8ea6845,
ON37478 norme918a16c3dfdc2e64139b4e6d845753303152444285742e43a897856e8b616ec.
Actual namespace OFF37226 SHA2af811dbc6c70a58a3e5954bd96b33520d12973603d6573f6c8b808f8308bdde
exact archive member056 of96; ON37793 normalized
d284848a7b966b050ed0f7c2f3e7015387075ce74cb75b1469127fd33c649f45.
Independent helper rechecked exact source/object/constructor facts.

Standalone positive test `port/tests/xbox_shared_collision_native/generate.py`
checks actual extracted original allocation/release and positive clip
functions, both valid typed owners, 128 cohorts and exact ordinary
point/segment queries. Fixture source9449 SHA
b3d06fd38b431c957885cb91690eb9c93dabf18faf9f35a96ab3fd50fc7edccc,
standalone terminal wait variant9482 SHA
977e7c63da9493ef4a9e46f3873c504314262bbcbaa66f865aeb1319a0094db3.
Actual normal SDK CRT `.CRT$XCU` single pointer to fixture aggregator,
allocator malloc/free exact existing target owner, receipt48B at0x2a000.
Native XBE41b0b20aa514d2efd7d94fdfe2414823476541ede446af79da6e7b8b8811d3c0,
ISO48b2fbec42402521d4b172e7995bcb47b7ef9f36b081c448795ecb28760bc99e.
Actual duplicate terminal48B PASS196510 checks, baseline1280 aggregate
allocs and frees, peak208 requested bytes/live0; candidate one fixed
104B template, exact component and raw point/normal query parity.
Original constructor before test entry verified by the test itself.
This is a positive typed synthetic fixture, not proof for every game
map, physics or visual behavior, nor actual game physical saving.
