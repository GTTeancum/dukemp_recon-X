# Optional existing port test-buffer memory lifetime

The existing port test harness statically allocates three ordinary
scratch shapes even when the normal game never requests those tests.
This opt-in changes only lifetime of these already existing buffers:
zeroed process-long allocation on first actual use, instead of static
startup BSS. Original CRC/read/write, decal serialization, state
functions, script/real input logic and original source exports are
unchanged. Array reference types retain exact sizes and old prefix
identity; subsequent calls return the same persistent owner with no
extra allocation or clearing. An allocation failure does not publish
an owner or a fake successful result. No new observer/test path is
introduced, invoked or exposed by this candidate.

The Xbox-only, default-OFF DUKEMP_XBOX_LAZY_CHECK_STORAGE applies to
the single existing port/engine/check.cpp translation unit.
Strict C++98 target compile preserved the original 94 global definitions;
actual BSS changed 143468→1460 bytes. The separate synthetic fixture
does **not** execute game, state, input, serialization or observer
logic; it tests only the generic storage ownership helper and equal-sized
synthetic arrays, with the existing exact aligned allocator.

```sh
port/tests/xbox_lazy_check_storage/build.sh /path/nxdk /path/llvm/bin /new/private/out
```

Real 64 MiB native fixture:
OFF PASS284059, ON PASS284076, all 142024 bytes actually zero and
all 142024 retained bytes checked, three exact owner identities,
failure publishes no pointer. OFF static BSS remains resident from
launch (16185 available pages). ON initially has16218 available pages,
then actual three owners allocate the exact requested 65536, 65536,
10952 bytes (142024 requested,142052 usable); actual free pages16186,
and all owners release/trim to initial16218 in the detached fixture.
Observed launch difference33 pages, not an assumption that malloc
uses an identical backing footprint. In the actual port these
existing test owners keep their original process lifetime once needed;
no new test is activated. Normal source native progress must still be
verified. No game data, binaries or firmware distributed.
