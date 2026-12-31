# Optional whole-memory census

This independent read-only observation queries the actual Xbox kernel
MM_STATISTICS and the pinned, public, locked dlmalloc mallinfo and
footprint APIs. It changes no allocation policy, texture data, renderer
ownership, sound logic, or game state. No direct heap traversal or
arbitrary pointer reads are performed by the adapter. Sample at actual
display initialization/close, and after completed presents no more often
than every120 frames unless entering a genuine lower physical pressure
band (minimum eight frames between such samples). The allocator owns its
normal internal lock during mallinfo, so measurement can affect timing.

Explicit DUKEMP_XBOX_MEMORY_CENSUS=1 opt-in, default off. The 116-byte
independent receipt includes total/available physical pages, VM committed
and reserved bytes, kernel cache/pool/stack/image pages, allocator arena,
free chunk count, mapped bytes, highwater, used/free/top bytes,
footprint before/after and available pages after. Independent API
snapshots are not atomic together. Interpret the allocator figures only
when valid_heap=1: equal before/after footprint and exact allocator
arena+mapped and allocated+free sums. Do not subtract overlapping kernel
and allocator categories as if independent. The values are metadata
only, not a proof of reclaimable bytes or a proposed allocator change.

R41 static-only native link: XBE SHA256
9aaa99931f6e9eb78573a63868c61699831329b03172614a64a921dac7ba0da6.
Only xbox_pbgl_display.obj changed from R40; 23 previous receipt
identities preserved, one explicitly new writable memory receipt,
12 modules,198 original ordered constructors and ordinary API identity
checks passed. Mapped image1288→1289 pages. Actual native observation yet
to run. Original 4MiB loop-stream admission remains default.

R41 actual valid sample at present410, prior to original demo texture
pressure: 90 physical pages free; VM committed55,754,752 bytes;
CRT footprint33,636,352, allocated30,439,464, free3,196,888 across78 chunks,
top338,608. Earlier present240 had actual2318 free physical, CRT free
6,389,992 and top1,641,296. The public locked allocator stats reconciled
exactly. The free-chunk total is not physically releasable memory:
interior holes and partial reserved VM segments cannot be released as
whole owners. Kernel categories overlap, do not sum them as disjoint.
Real later BC3 texture661 256x128 requested full chain and failed with
8 free pages. Normal original Game Options was visible with Demos On
but actual demo pressure prevented changing it through UI in this run.

## R45 separate matched rooftop diagnostic (Dec 31)

Only the previously published aggregate observer was enabled in the
separate R45 link; all ordinary R45 source and USB owners retained.
Private XBE SHA256 b1c67c085087bb1d1b4487b7b73dad2b074a3092e9d427798fee81f734220bdd.
Verified stable duplicate 116-byte versioned receipts, even sequence,
actual completed presents, total16384 physical pages, heap valid and
exact 64-bit allocator reconciliation. No direct heap reading, new
owner policy or game source changes. The unmodified test HDD master
was copied before this independent run.

Ordinary Play then real F9 prompt and F9 confirmation restored the
same saved dark rooftop (HP24, pistol77, one Nuke, ACK882; submitted
present1819). Released keys remained paired, no movement, and the
same visible pose/HUD was verified at present2117. The first valid
sample observed per distinct sequence gives this stationary phase:

| Present | Available pages | CRT footprint B | Allocated B | Free B |
|---:|---:|---:|---:|---:|
| 1848 | 1045 | 30,953,472 | 25,420,216 | 5,533,256 |
| 1968 | 1045 | 30,953,472 | 25,094,984 | 5,858,488 |
| 1995 | 606 | 32,751,616 | 27,161,000 | 5,590,616 |
| 2115 | 1077 | 30,953,472 | 24,264,920 | 6,688,552 |
| 2123 | 638 | 32,751,616 | 25,959,816 | 6,791,800 |

At1848→2123 the available-page decrease of407 matches +439 pages of
CRT footprint and −32 pages in nearby valid source GPU backing
(2,076,672→1,945,600), with matching sampled availability; VM committed
and reserved also grew 1,798,144 bytes. Arena size and sampled top
were unchanged, while the non-arena residual and interior free count
grew. These public snapshots are not atomic/disjoint ownership
accounting; the arithmetic is strong consistency, not proof that
all kernel categories independently conserve memory. Full PBGL census
was stale at those specific endpoints, so only measured source
texture backing is claimed there. Resource counts remained827/827,
GL0 and stable DXT and other known staging owners. Nearby numeric
encoded/retained audio metadata changed, but neither the exact
allocation owner nor causal attribution is proven. No media captured.
The intervening actual footprint decreases and physical-page returns
rule out a simple monotonic-footprint interpretation. Interior free
bytes are not necessarily physically releasable.

Second ordinary F9 prompt/confirmation restored the same save,
ACK1019 and submitted present2569, HP24/pistol77/Nuke1. Same visible
pose and HUD at present3055; paired keyboard unchanged9/9. Distinct
validated samples spanning413 presents:

| Present | Available pages | CRT footprint B | Allocated B | Free B |
|---:|---:|---:|---:|---:|
| 2632 | 1045 | 30,953,472 | 23,659,416 | 7,294,056 |
| 2675 | 606 | 32,751,616 | 27,766,408 | 4,985,208 |
| 2795 | 1097 | 30,953,472 | 25,381,224 | 5,572,248 |
| 2863 | 658 | 32,751,616 | 26,560,360 | 6,191,256 |
| 2983 | 1097 | 30,953,472 | 24,006,456 | 6,947,016 |
| 3045 | 658 | 32,751,616 | 25,649,160 | 7,102,456 |

At2632→2675 available dropped439 pages with unchanged nearby source
GPU backing and +439 pages of CRT footprint. At2675→2795 actual
footprint returned by439 pages and source backing fell52 pages;
available increased491. The recurring same footprint cohort releases
and reappears within the same ordinary visible safe pose. This is
actual physical and CRT allocation churn; not demonstrated monotonic
leak or proof of which ordinary consumer caused the churn. No new
heap/texture/sound policy is enabled on this evidence. 31 distinct
validated aggregate sequences in whole run; final completed present
3104, no persisted allocation abort; stopped externally, not a clean
campaign quit. Original uninstrumented R45 remains separate/default.
