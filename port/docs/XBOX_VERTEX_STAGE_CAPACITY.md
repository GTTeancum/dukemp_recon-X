# Optional native vertex staging capacity reuse

The existing GL1 compatibility layer fences the previous GPU access before
packing the original source arrays. Its existing logical size did not
include physical page rounding, so even a larger request in the same
already-owned contiguous page dropped and reacquired that page.

The opt-in DUKEMP_XBOX_STAGE_CAPACITY=1 retains the checked physical
capacity returned by the Xbox allocator independently of the logical
staged length. It reuses the same owner only when the complete new request
fits, after the unchanged GPU fence. The original array packing and
draw submission path is unchanged. Growth beyond the actual capacity
uses the original drop and allocate lifecycle. The original pressure
trim and final release clear both lengths. A failed allocation remains
fatal; no draw is skipped.

The explicit game option requires DUKEMP_XBOX_STAGE_PRESSURE=1. Existing
unselected staging implementation is unchanged. The named fixed 72-byte
duke_xbox_stage_growth_receipt records actual logical bytes, checked owner
capacity, previous/retired/result physical free pages and allocation count
only on growth. Status2 is new owner, 3 is same-owner reuse, 4 is allocation
failure and 5 an invalid queried capacity. It has no source vertices or
game pixel data.

## Native validation

```sh
DUKEMP_XBOX_STAGE_CAPACITY=1 port/tests/build_xbox_gl1_stage_smoke.sh \
  /path/nxdk /path/pbgl /path/llvm/bin /new/private/out
```

With the exact pinned dependencies, the actual 64 MiB Xemu fixture passed
all 14 checks, terminal duplicate 164-byte receipt SHA-256
95d48e6144dd3a150c92ec2b3f1d41aea47defbaf94b362d97064ae42b1f36c6.
The original large 58320-byte real draw used 61440 physical bytes and
returned exactly 15 pages at its explicit safe retirement; a later
texture allocation took exactly 64 pages. The small array draw used
80 bytes in a 4096-byte owner; the indexed draw expanded to 128 bytes,
still in that owner. The native growth receipt seq10/status3 reported
old logical80, old/current capacity4096, unchanged 14381 free pages
before/retired/after and allocation count2 (the original test required
3). Genuine red, green, red indexed and blue gap numeric GPU reads
matched exactly. Texture and staging retirement and true close passed.

This reduces needless allocation churn, not a promised extra page of
physical memory. It cannot make a truly oversized request fit or solve
zero free pages when no suitable owner exists. No campaign-completion
claim; no game assets, binaries or firmware distributed.
