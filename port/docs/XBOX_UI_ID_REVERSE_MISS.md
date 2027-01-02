# Optional UI ID terminal-miss leaf

Status: default OFF, host method parity and actual Xbox COFF
qualification only. No linked/native or frame-time claim.

The original `ui_group_e::find_view_by_id` searches the group
itself, then traverses children in reverse order using
`get_prev_child`. On a complete miss of a nonempty legal group,
the current child is the head and has no previous link;
`get_prev_child` wraps to `get_last_child`, performing another
forward walk, and the caller immediately returns zero when the
result equals the initial last child. The optional leaf returns
zero directly only at that exact terminal head condition. The
original fallback, self/child virtual dispatch, duplicate ID
precedence, pointer identity, and other navigation, drawing and
input methods are unchanged. No cache, new persistent owner or
change to original `src/` is introduced.

Current static ordinary UI ownership: only the original group
and view implementations override the ID lookup. Their lookup
does not invoke mutation callbacks; ordinary UI handler runs
sequentially in the original frame process. Existing child
insert/remove/move routines maintain head previous-link NULL
and reciprocal links. No claim for corrupt/nonlegal rings,
concurrent mutations or additional plugin override behavior.

Reproduce host parity:

```
python port/tests/xbox_ui_reverse_miss/run.py
```

This extracts original methods and the exact overlay candidate,
compares two legal test-only class-shell trees, including
duplicate IDs, nested/self/empty/hit/miss, legal reorder,
removal and ID changes. Both O0 and O2 independently passed
264,000 searches and 3,765,881 identical lookup visit identities
and result identities. Separate earlier 64,000-search model
counted 2,122,134 redundant link checks on synthetic trees; this
is not the actual game workload.

Actual pinned target object qualification: original raw
constructor-bearing 303_ui_group_e.cpp.obj, final -Os -O0.
Absent/explicit OFF normalized COFF identity stayed
3ccc768284d70177753cff4d5c55c9fdcd44a3a6d24be2c71827263a727d5e8c
(12,884 bytes). ON normalized COFF
9fdd53d2cf7f37398f8241a12442b97c437d7f7e08db1d3b4672869df957f9ef
(12,942 bytes). Every public/private nm name/type identity
unchanged; all 11 other section data/relocation records equal,
including constructor and vtable. Main text prefix through
0x930 and suffix from old0x9d0/new0xa00 byte-equal; only
ID lookup method text changed with one additional relocation
to original get_first_child. Relocations before/after method
same up to the shifted suffix. Fresh CMake configuration ON
added the flag to only ui_group_e.cpp and actually compiled
exact the same candidate object. Separate fresh configuration
with no option defaulted OFF and recompiled exact original
normalized object. No archive or linked title was promoted.

Before considering enabling this option, measure real lookup
terminal-wrap density and avoided sibling link traversals in
actual ordinary HUD/menu frames using separate bounded numeric
observer; no assumed timing improvement. The extra cheap
condition on each failed child could outweigh saved forward
walks for early-hit workloads. No physical FPS or memory
savings are established. Full normal linked and native
look/menu/HUD/save/load and campaign behavior qualification is
still required. No default change.

## Native lookup workload: retain default OFF

A separate **count-only** private diagnostic used the exact
original lookup (optimization not enabled). Every 64th
outer group-origin lookup counted full nested group visits,
found outer results, child misses, terminal wraps, wraps with
actual head identity, existing wrap-forward checks and
initial-forward checks. No extra traversal, IDs, names,
addresses, new dynamic owner, game-state or outcome changes.
Only sequential original UI lifecycle is qualified; deterministic
sampling may alias periodic HUD work and is not all-lookups
coverage. Independent host model verified result/visit identity
and every sampled numeric counter, 264,000 searches and
3,765,881 matching visits each at O0 and O2.

Original object disabled normalized exact baseline. Observer
ON raw target normalized
61c56b7d5cb7cf2a1e320316d1d45be40f2302888608f6c756c2ff8951ae8460
(14,616 bytes); no old symbol removed, one new numeric receipt
and 13 private helper/storage symbols; constructor identity
unchanged. Exact original archive replay changed only
duke_base member303, all other members byte-identical, original
normal combined baseline PE replay matched (timestamp
normalized), 72 ordered link input pins. One archive position
changed, 198 original constructor pointers / 88 imports and
ordinary 2 MiB stack retained. Observer XBE
5df000f2f32f3a68eb344106df3e20e8c1b2556da665365f146ef21052b6c575,
ISO 1f12bbc727f88178eed03fc6349ecd08666ceb91ff1476c6581ef212c9f0192a.
No diagnostic map selection. Original saved 720p profile and
normal Load→Play, exact 1280×720 pitch5120 / GL0.

First observed valid startup cohort through seq98: 49 sampled
outer, 97 groups, 3 found, 370 child misses, 92 terminal wraps
all actual heads, 368 redundant forward checks, 377 initial
checks. Candidate would remove 368 next-link checks, add
278 net nonterminal previous-link checks and replace terminal
helper, net 90 fewer simple link checks out of 1115 (8.07%) in
that sampled cohort only; not a CPU duration.

Actual settled menu source seq100→116 (t128.606→150.252)
8 sampled outer all found, 16 nested group visits, 72 misses,
8 terminal wraps all head, 24 redundant next checks, 104 initial
checks. Sibling traversal cost accounting: original simple
prev+next checks200, candidate adds64 nonterminal prev checks,
removes24 next checks, giving 240 (+20%), before costs of
head compare/read and eliminated helper-call implementation.
Not a timing measurement. Startup pattern does not represent
steady menu.

Normal saved actual source ACK745, visually verified f466
original lower ledge HP52/pistol107/Nuke1. Neutral through
actual f522 same pose, independently bounded post-resume
seq182→206 t284.923→310.858: 12 sampled outer (out of 768
sample spacing), 12 groups, 12 found, zero misses, wraps or
redundant checks, 12 initial checks. All sampled group
lookups hit first traversal. **Zero observed savings in
sampled saved-play cohort**; deterministic sampling can
alias periodic HUD call order. Do not extrapolate to all 768
calls, claim generic zero misses, or infer CPU/FPS. Actual
genuine Right+Alt f529 ammo106, standing Alt f540 ammo105,
HP52 and actual enemies visible; original control works in
tested scope. No claim every interaction passed.

Critical memory: actual f466 free1485p, f522720p, f529418p,
f54071p (284 KiB), all submitted GL0. Whole f508 free1021p
CRT25,526,272=25,464,184 live+62,088 interior, not an individual
owner attribution. Fresh Escape f540→ next wait incomplete,
then **new original stage7 entry receipt** with changed entry
addresses, 640×480 initial entry and fresh memory/counter
epoch; actual previous 720p Escape→normal menu/quit did NOT
complete. No established causal explanation for reset; count
observer build is not a release candidate and was stopped.
No forced room/campaign state, no release default change.
Existing shared ID leaf remains OFF, no more performance
speculation on this measured low-yield path; no physical FPS
or memory-saving claim. Important: severe dynamic RAM pressure
remains, unrelated observer overhead is small but not a
controlled causal comparison.
