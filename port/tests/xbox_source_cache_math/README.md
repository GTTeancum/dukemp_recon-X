# Optional optimized source-cache accounting

This default-off option compiles only the already shared pure accounting
math in a separate O2 translation unit; scan, original owner lookup,
cadence, eligibility, release policy, source pixels and all original
engine behavior remain unchanged. Requires the existing small-storage
source cache ABI. `./build_host.sh LLVM_BIN NEW_OUT` uses the pinned
LLVM 20.1.8 compiler, the exact unmodified accounting headers and a
separate O2 wrapper. The fixture compares original and optimized totals
against an independent numerical oracle after every valid item.

Actual host O0/O2/Os each passed 379,008 checks, 8,320 cohorts and
75,776 items. Current pinned source caller OFF independently reproduces
the previous real-path COFF exactly. Its ON replacement removes only
four unused private-to-port accounting COMDAT definitions and imports
the exact wrapper; all other 62 prism3d members reproduce exactly. The
wrapper has six known public code definitions, no undefined imports or
constructors. Link proof preserves existing constructor and kernel
import identities. Isolated native normal-entry performance testing
remains pending; numerical equality is not a claimed game-speed gain.
