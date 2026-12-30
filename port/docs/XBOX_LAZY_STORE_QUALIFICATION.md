# Xbox lazy save-buffer ownership

The port previously held a static 64 KiB write-collection buffer for
the whole application. The target-only owner now acquires that buffer
on the existing real source store begin, flushes actual ordered writes,
then releases it on the existing end. If actual allocation is denied,
the same real writer is called directly. Release failure quarantines
the one bounded allocation and logs the actual error; later writes
are direct. It does not report successful data writes when the actual
writer fails. Oversize guards avoid integer wrap and signed result
aliasing. The existing single session boolean/nested begin behavior
and all read/seek/stat/close flush seams remain unchanged. The host
branch retains the original static buffer behavior.

Actual host O0/O2 ASan/UBSan fixture passed ordered bytes, file switches,
capacity/oversize, nested begin/end, injected short/error writes,
allocation denial and release-failure quarantine (10 allocation
calls, nine release calls). This uses synthetic mock faults only, not
a game save. Exact actual native fresh isolated file/VM receipt:
PASS 27 checks, 37 real chunked file readbacks, exact synthetic file
lengths 65,548 and 65,538 bytes and byte comparisons, session and
oversize failures both detected, pending/flushed file sizes3/6/0.
Physical page samples before/inside/after 15837/15821/15837 prove the
actual dedicated 64 KiB/16-page allocation and release around an
empty real store session. Exact old target BSS65,548 bytes vs candidate17
bytes (65,531 bytes lower). This is an independently qualified port
memory and writer lifecycle improvement, not a game save/load or
campaign acceptance claim. No actual game save content was read or
modified; original data remains private.
