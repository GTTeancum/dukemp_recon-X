# Exact unloaded texture cache numeric fast path

Default OFF `DUKEMP_XBOX_SOURCE_CACHE_FAST_UNLOADED` separately guarded
on original source cache owner. After existing real source slot/owner,
flags and id validation, id0 has exact zero backing and storage. The
original numeric branch only verifies used/no HW flags and increments
items/unloaded. Inline that identical branch without changing loaded
items, callback, draw, eviction or allocator behavior. At actual E03
measurement 1,859 of 2,099 matching items were unloaded; the existing
frame scan is frequent. Not a claimed speedup until native comparison.

`./build_host.sh LLVM_BIN NEW_OUT` actual O0/O2 × both storage ABIs
ASan+UBSan trap PASS65,741 each, complete totals exact and input
unchanged. LeakSanitizer disabled only because unavailable under ptrace.
Pinned target absent/0 reproduces exact current object; ON retains
all symbols and constructor, one of 63 module members changes.
Native link only, actual speed and regression pending.
