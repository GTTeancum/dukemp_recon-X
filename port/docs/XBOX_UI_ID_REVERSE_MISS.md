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
