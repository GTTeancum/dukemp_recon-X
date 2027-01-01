# Original Granny binding copy lifetime

Both `DUKEMP_XBOX_GRANNY_COPY_BINDING_MEASURE` and the separate
`DUKEMP_XBOX_GRANNY_COPY_BINDING_SKIP` require the audited Xbox Granny
core, are default OFF, and cannot be enabled together. The measurement
uses only the known owned array counts and distinct allocation
identity before the unchanged original Relink; never publishes pointers
or reads model content. Skip candidate retains all other original
mesh references, strings, texture references and unknown binding field,
and lets original Relink rebuild the two known arrays as before.

`./build_host.sh LLVM_BIN NEW_OUT`: actual original array ownership,
exact Build and FindHeaviestBones methods, synthetic typed positive
owners and weights. O0/O2/Os each passed 262,753 checks/288 cohorts;
202,292 baseline copied bytes vs 9,136 candidate copied bytes (193,156
synthetic duplicate bytes omitted), all final values/reference counts
match. Exact baseline OFF and both current target ON objects were
independently compiled; all other 85 Granny members are unchanged.

Actual separate metadata-only E03 startup observed 185 completed
original copies, 184,412 cumulative duplicate requested bytes and
12,468 peak in a single copy, no invalid receipts, independently seen
in two epochs. This is a small transient workload, not a persistent
physical saving. No skip mode has run natively, no production activation.
