# Animation collection after ordinary set unload

Default-off `DUKEMP_XBOX_SKMOD_POST_SET_GC` requires the separately
qualified per-node `DUKEMP_XBOX_SKMOD_ANIM_FLUSH` correction. It
preserves the original first flush and ordinary `unload_anim_sets(false)`
call, then invokes the same original shared flush a second time, only
at the two existing lifecycle boundaries. The original source remains
untouched. Live referenced sets, descriptors, models and sequence-owned
references remain protected by the original predicates.

`./build_host.sh LLVM_BIN NEW_OUT` generates the fixture from exact
repository methods and uses only positive synthetic allocation/owner
metadata, no assets or invalid handles. At O0, O2 and Os, the actual
fixture passed 147,969 checks over 1,024 cohorts, 12,544 verified
references and 7,168 returned descriptor arrays. Of 4,096 wrappers,
768 are collected in the first flush, 384 only after ordinary set
unload and the second flush, and the remaining 2,944 only after
ordinary remaining-owner release. Repeated collection is idempotent;
active sets and direct references remain intact. Current exact
pinned COFF OFF matches both ordinary source owners, ON only adds the
same existing call and preserves all symbols and constructor identity.
This source candidate is not activated in the ordinary build; no
measured production byte savings or native campaign claim is made.
