# Optional exact level-view capacity owner observation

The existing port-specific level visibility acceleration constructs
one immutable per-sector sphere batch array with 80-byte aligned
records, growing capacity to twice the required count on each actual
growth, then publishing the completed view. Original draw uses
sector.first/count, and drop_level_view releases both owning heap
allocations during ordinary client destruction. There is no final
capacity trim in the existing implementation. There is no current
measured materiality: (room-used)*80 is requested tail, not physical
pages; at least 6,554 records of actual slack would exceed 0.5 MiB.

Default-OFF DUKEMP_XBOX_LEVEL_VIEW_CAPACITY_MEASURE observes the
exact completed construction and genuine released owner boundaries,
without changing geometry, visibility, order, culling, allocator
policy or rendering. The original map source remains unchanged.
Metadata requested 36 bytes per view +24 per sector, sphere
requested80*room; existing own-base usable query only at completed
build and immediately before original real frees, numeric retirement
only after both frees. Bounded diagnostic registry64 ×44=2,816 bytes
target static, never exported; no source geometry or payload scan.
Unknown/mismatched/overlapping owner or invalid sizes latch invalid,
not source behavior changes. 168-byte receipt DUKE/LVCP/XGL1/RCPT
v1; status1 invalid0 owner thread stable, sequence2×events. Created
less dropped=live views, live requested/usable sums and cumulative
added less dropped exact; independent peaks and requested slack.
No adding this owner to CRT again.

Exact host fixture port/tests/xbox_level_view_capacity_measure/smoke.cpp:
independent helper and root actual positive UBSan O0/O2/Os PASS183
each: four actual synthetic build/drop lifetimes incl no sphere
array and non-LIFO release;14 actual own-base usable size queries,
zero outstanding owner bytes. This is numeric synthetic fixture,
not actual game measurement.

Actual original generated map_e 5dbb5343ceb4f7a1d625d9b761e8217ca01a6105a9e71979eeca7251298f12c8;
guarded merged 29,439 bytes SHA
97c0c674e4d5648845ec5ad812c2160587d2612bbbcda02b222560a8b89f324f.
Source observer header7,414 B SHA
cf4770bb8a57b1ff82dce66cfc12ab40482b5470a9b14c42a203e0933bb62a3a.
Actual independently reproduced pinned i386 raw absent/explicit0
31,155 B normalized SHA
344f99d1384671852fc8bb49a3f9187f1ead645558422f7601c59c92031ec703,
exact retained; ON35,289 normalized
c43bf72bc7f5fe0076f743ca86c4ea2d12db8cdbfd7b2b21a9f23033791830df.
Isolated absent/0 32,008 normalized
515670b5843ae226e9e82d9940af65ab94fe80b97ea543b4cff25952a96f3e17,
exact original duke_base248 member; ON36,160 normalized
8ed0de5c907b998b7cd7c5c700334046427dd0b235ea328ff203ca013885a1f7.
Actual fresh CMake OFF/ON 599 commands each, after normalizing
build-directory path only, exactly one original map_e compile
recipe adds macro, generated source hashes exact above. Original
default unchanged.

Exact separate 720 normal level-view + ordinary heap owner link:
one replaced actual duke_base248_map_e.cpp.obj, other316 archive
members byte-identical, all other actual inputs unchanged, 198
constructors and 89 import lines, original owner map preserved,
one new scoped public receipt and six private identities. New
verified native XBE
fdac0e5a51978b632be79a33f990e53a69c98c0c9f8de7d59b195d32fc00acea.
No native ownership or reclaimed bytes claim until a real receipt
from this normal build.
Private ordinary ISO
f305891292fa12acad9e4f8ad3702e49281315852e2f9bff8ec64434239c08cd,
same 26 original-data file identities as the prior 720 baseline;
shared reproducible port/tools/build_xbox_level_view_capacity_trial.py
retains exact source and link checks. Native run pending.

## Actual ordinary 720p matched A01, three same-session restores

Original saved profile with genuine Load Game/Play ACK745, visible
f1884 HP52/pistol107/Nuke1, real Left f1892 and F5 source746–751
including world/sky saves and all64 thumbnail rows. The actual
completed first scene level-view owner receipt seq4/status1/invalid0,
thread28, two live views/two sphere arrays/three sectors, 562
used vs 1,120 capacity records. Metadata144 requested/152 usable;
sphere89,600 requested/89,624 usable. Total89,744 requested and
89,776 usable; actual requested excess44,640 B, not physical pages.
This is far below the 0.5 MiB screening target; no trim enabled.

Three original F9 prompts and genuine second F9 confirmations,
no movement or new save between restores, source ACK888/1024/1160
and genuine visible resumed same wall/HUD frames2006/2139/2435.
Both prior views actually drop to zero during each restore (valid
seq8/16/24), then exact same two owners recreated seq12/20/28.
No change in live totals or peak asked/usable/slack after any
restore. Report of whole-machine memory is separate: actual
minimum637 free4KiB pages (f2227), no sampled GL errors; this
does not prove a leak-free game or physical performance.

Original Escape1161–1166 with 64 source thumbnail rows, actual
Quit1169 and world saves1173–1174, full source module/sys
shutdown1175–1183. Valid actual completed display close status5
at f2684/2684 free2959 GL0. Actual level-view terminal seq32,
created8 dropped8, zero live views/arrays/requests/usable bytes,
before observed reset and expected fresh entry. Host explicitly
stopped exit0. This is direct native repeated ordinary lifecycle
proof for this owner. No code allocation policy or physical page
recovery claimed. Keep inactive. Other maps may differ; this is
the observed A01 profile only.

Independent shared exact link builder reproduced qualifying new
XBE 5e0e78fd199ca96c63dcf81bf89beff17f153b07340797b387ceaf71623d2df1.
