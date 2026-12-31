# Optional compact indexed vertex staging range

The original adapter staged every source vertex from zero to the greatest
16-bit index, even where the first used index was much greater than zero.
This opt-in calculates the exact minimum and maximum of the existing
index stream, then stages only that inclusive span using the original
seven array bindings and GPU ownership fence. The exact original order,
all attributes and primitive modes are unchanged. The pinned public PBGL
array owner adds a checked 16-bit range draw that subtracts the same first
index directly while emitting the original paired words and odd 32-bit
tail. No new index allocation, no modified source indices, no new draw
order or dropped geometry. A base-zero span retains original glDrawElements.

The optional DUKEMP_XBOX_GL1_INDEX_RANGE=1 selects one verified array
owner. The public baseline must match its exact pinned source hash;
the link map must contain all ten original definitions and the one
new range export with identical undefined imports. Existing unselected
builds use the original owner unchanged.

## Native detached A/B

```sh
DUKEMP_XBOX_GL1_INDEX_RANGE=0 port/tests/build_xbox_gl1_index_range_smoke.sh \
  /path/nxdk /path/pbgl /path/llvm/bin /new/private/off
DUKEMP_XBOX_GL1_INDEX_RANGE=1 port/tests/build_xbox_gl1_index_range_smoke.sh \
  /path/nxdk /path/pbgl /path/llvm/bin /new/private/on
```

Actual 64 MiB Xemu PASS: OFF57499 checks, ON155 checks, terminal same
168-byte receipt ABI seq2/status1/hold0. On both, 12 invalid API checks,
6 scalar span checks, three actual draws/presents, nine exact numeric
GPU color reads, unchanged source streams and full release/close.
The high-origin triangle list uses 243 original indices; all seven source
attribute arrays match actual staging, including stride and packed offsets.
OFF staged 246352 bytes / 249856 physical bytes (61 pages); ON 592 bytes /
4096 physical bytes (1 page). Real free pages14459→14398 versus
14459→14458, then both restore14459. High-origin even strip likewise
uses 61 versus one page. Base-zero both use 240 logical bytes / one page.
Actual source attribute comparisons OFF57456 / 492480 bytes, ON112 / 960
bytes. This explicitly qualifies the measured synthetic range; actual
retail index distributions and memory benefit remain to be measured.

No game content, private inputs, binaries or firmware distributed.
