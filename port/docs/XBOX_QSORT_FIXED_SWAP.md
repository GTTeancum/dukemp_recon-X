# Optional fixed-width shared sort exchange

The engine relies on the Microsoft-style ordering of equal records in
the existing platform sort. The optional Xbox build flag
`DUKEMP_XBOX_QSORT_FIXED_SWAP=1` enables only the distinct four-byte
exchange in that same sort owner. It neither changes comparisons nor
the partition, recursion replacement, ties, or other record widths.
The four-byte byte-buffer copies work without alignment assumptions;
the actual target emits two integer loads and two stores, with no new
imports or data allocation. The candidate is disabled by default.

The earlier ordinary R45 game links the platform sort object (1294
bytes, .text936). Actual pinned target default-OFF recompile is
identical to the original object after normalizing the COFF timestamp
(SHA256 911d6e8945d9ef524d1363941d3c1b4fcb8937a5289465862586794b10bd1089).
The optional ON object is 1382 bytes, .text1024 (+88) and has the same
single public function, no new imports and no new data/BSS.

Independent synthetic host A/B tests at O0/O2/Os each passed 5760
cases, including 640 four-byte cases, and 2,789,527 exact comparison
calls. Each comparison verifies the original record contents and
offsets; final bytes, tie order, and guard bytes also match. ASan and
UBSan at the same three optimization levels passed with LeakSanitizer
disabled (the environment cannot run its ptrace-based leak check).
Neither candidate speed benefit nor native gameplay with this option
has been measured. Do not enable by default on these tests alone.

Run the comparison from the port directory, using the guarded owner
twice; OFF is the original code:

```sh
c++ -std=c++17 -O2 -Dport_qsort=port_qsort_reference -c platform/sort.cpp -o ref.o
c++ -std=c++17 -O2 -DDUKEMP_XBOX=1 -DDUKEMP_XBOX_QSORT_FIXED_SWAP=1 -c platform/sort.cpp -o opt.o
c++ -std=c++17 -O2 tests/xbox_qsort_fixed_swap_smoke.cpp ref.o opt.o -o smoke
./smoke
```
