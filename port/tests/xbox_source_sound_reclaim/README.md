# Optional source-owned sound-cache pressure retirement

The optional Xbox-only candidate requires the separate actual source
sound-cache census. It never alters the decoder or media, never directly
frees an encoded buffer, and never releases source-referenced owners.
Below 512 available physical pages it may select strictly eligible
oldest original MLRU owner, using the ordinary original source free
callback. It stops at 768 pages or no candidate. Only one pending ticket
at a time on the existing ordinary ORDER_FORGET; the worker must
actually finish its original unlink and SDL frees to acknowledge it.
The original non-tagged path is unchanged. The counters distinguish
logical selected/acknowledged bytes from measured physical pages.
A source invariant mismatch disables the optional policy.

`./build_host.sh LLVM_BIN NEW_OUT` generates the exact positive fixture
from the guarded sources. It uses synthetic typed owners and a modeled
worker and scalar physical statistics, not original audio or a real
kernel. Actual O0 and O2 UBSan-trap tests passed 118 checks, including
strict exclusions, original callback order, delayed acknowledgment
until an existing final voice drop, single ticket, source reload and
ordinary untagged cleanup. No actual physical return is inferred.
The pinned real core/app OFF candidate reproduces the existing
measurement-only normalized COFF exactly; ON adds two ordinary ticket
functions, receipt and private counters; existing kernel imports and
constructor identities remain unchanged. Actual native pressure,
worker acknowledgment, source and gameplay regression are pending.
