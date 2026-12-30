# Ordinary CRT arena granularity diagnostic (rejected)

The pinned NXDK dlmalloc source uses noncontiguous VM-backed normal
arenas with default 64 KiB granularity; direct large mmap chunks retain
their separate page-alignment contract. Test only the documented
`dlmallopt(-2, value)` setting at standalone startup, before application
allocations/workers. Both images link the exact same verified 16-byte
aligned allocator family (normalized COFF
ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12)
and each map proves all 21 family functions from that explicit owner.
No production setter or engine change.

Actual Xemu A/B, same fixture: PASS435, 74 malloc/calloc, 4 realloc,
74 frees; 100 exact readbacks totaling 10,417,201 bytes, zero live
requested bytes and same peak requested 6,295,552. Cohorts below
direct-mmap threshold, actual alignment and usable sizes verified.
Footprint B / available physical pages:

| State | 64 KiB | 16 KiB |
|---|---:|---:|
| Before | 65,536 / 15,860 | 65,536 / 15,860 |
| Full / holes / refill / grown (each) | 6,488,064 / 14,291 | 7,143,424 / 14,130 |
| Only keeper before trim | 1,572,864 / 15,492 | 7,143,424 / 14,130 |
| After live trim | 65,536 / 15,861 | 360,448 / 15,787 |
| Closed | 65,536 / 15,861 | 360,448 / 15,787 |
| Final trim and post allocation/free | 65,536 / 15,861 | 180,224 / 15,833 |

Smaller granularity cost 655,360 additional bytes and 161 fewer available
pages at the same workload peak, and retained 114,688 more bytes after
final trim. Reject 16 KiB; retain default 64 KiB. No verified normal
game benefit. Reproduce with
`port/tests/build_xbox_allocator_granularity_smoke.sh NXDK LLVM_BIN NEW_OUT`
and actual stable 38-word receipt (152 bytes). No game data needed.
