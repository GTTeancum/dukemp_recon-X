# Optional animation group capacity sizing

The original animation-set owner source allocates both by_id and group
growth arrays as anim_group_t*, but sizes bytes with sizeof(anim_desc_t).
The actual pinned target has group records 140 bytes, descriptors 168.
The optional Xbox core-only DUKEMP_XBOX_ANIM_GROUP_CAPACITY branch
changes only four byte-size expressions to the group size. Descriptor
arrays remain descriptor-sized. Copy/zero, indexing, pointers, refs,
allocation and release order are unchanged; original sources untouched.
OFF is unchanged and default. Existing coherent nonnegative counts,
static zero-initialized owner lifetime and successful allocation are
assumed, as by original code; no new allocation failure/overflow policy.

Exact per-active-set request difference is 28*(id_count+group_capacity).
No actual live capacity or physical savings measured. There are 25
original static/global sets, not known to be simultaneously active.
The source-defined fixed by_id counts would total 965 slots if all
were live (27,020 bytes requested). Transition capacity depends on
ordinary loaded groups. The fixture cumulative allocation requests
below are not simultaneous/physical pages.

The detached fixture uses pinned exact original type layouts,
constructor/destructor, load allocation, growth and unload bodies;
the wrapper and mock descriptor handles are test-local. Host O0/O2
A/B both PASS11,936 checks, 1,285 closures, all local allocations freed.
Host group152/desc176: OFF378,224 cumulative bytes,51,576 excess;
ON326,648 and zero excess. Exact pinned i386 fixture standalone Xemu,
both two equal 48-byte terminal records, PASS11,936 checks and 1,285
closures. OFF361,032 cumulative group bytes,60,172 excess; ON300,860,
zero excess. Target group140/desc168. Native fixture XBE SHA256:
OFF1664f9637991dda592380e4e40b7243abe3fcf062b3fc98a18e5c1f05bd59610;
ON8c136798ef147893bfdbe30e4764b29d09aa42b3e8604651a643f0079cca46f4.
Original valid logical bytes, padding, pointers, new zeroed records,
no-op growth and unload were checked. No production parser, assets,
actual Granny handles, malformed input or full-game transition tested.

Actual root CMake OFF/ON core configure succeeded, exact ON generated
source SHA d521b26b72fcec9d96dd2c67c92fcc8bb018b4a3f46d02eb62d67c7e61bedd61;
both actual isolated Release COFF objects 11,172 bytes, same 59 global
symbol names/types. The separate build above uses the actual core
configuration; no production game binary changed.

    sh port/tests/xbox_anim_group_capacity/build_native.sh NXDK LLVM_BIN NEW_OUT

Option stays OFF pending genuine campaign use and measured benefit.
