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
