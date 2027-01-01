# Original Granny metadata and controlled-owner counts

Optional independent default-off `DUKEMP_XBOX_GRANNY_TEXTURE_THIRD_MEASURE`
and `DUKEMP_XBOX_GRANNY_CONTROL_COUNTS_MEASURE` on the audited Xbox Granny
core. Both emit only numeric metadata at actual successful original
lifecycle boundaries. Texture observation uses original collection
GetCount and GetUnusedCount after successful texture consumption and
model/sequence close. No texture data or generic expired-cookie change.
The minimum 132 requested bytes per expired metadata record is the
pinned target type sum (excludes strings/allocator overhead).

Control observation uses original successful handle operations and
pre-cleanup destructor count; the actual controlled handle count after
zero live sequence owners is a potential retention clue only, not
proof of permanently orphaned controls. Later normal release may retire
remaining controls. No cleanup or attribution is introduced. For one
ordinary session before destructor cleanup, expected source counts
are open_normal+open_invisible−close_sequence and
create_animation+create_pose−release−remove; all event totals reconcile.

`./build_host.sh LLVM_BIN NEW_OUT` positive numeric typed model uses
exact guarded receipt helpers, no actual game allocation/tree/texture
or media. Actual O0/O2/Os each PASS4,370 checks,186 texture events,640
control events. Pinned source OFF matches exact original; Third-only
and combined ON reproduce expected objects, only session member changes
among all 86 actual Granny members; existing constructor and external
imports preserved. Separate native metadata-only trial pending.
