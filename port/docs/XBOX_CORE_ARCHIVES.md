# Native Xbox core archive build

The original matched `src/` remains untouched. The Xbox core-only target
uses the existing overlay/module inventory and explicitly stops before
a complete game executable. It is a real source build rather than a
fake main or a linked image with replacement services that report
success. Host SDL3 builds remain on the original CMake path.

Use a pinned NXDK checkout, pinned LLVM tools and GNU binutils objcopy
with i386 PE/COFF support. Example (all paths must be supplied from the
developer's own toolchain):

```sh
cmake -S port -B /private/core -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=/absolute/repository/port/toolchain-xbox-core.cmake \
  -DDUKEMP_XBOX_CORE_ONLY=ON \
  '-DDUKEMP_MODULES=p3shared;prism3d;loaders;pmd;psm;client;duke_base' \
  -DDUKEMP_NXDK_DIR=/absolute/nxdk \
  -DDUKEMP_LLVM_DIR=/absolute/llvm/bin \
  -DDUKEMP_NXDK_COFF_OBJCOPY=/usr/bin/objcopy \
  -DDUKEMP_FFC_DIR=/absolute/ffc \
  -DCMAKE_BUILD_TYPE=Release
cmake --build /private/core --target xbox_core
```

With no module list, only p3shared is selected. The toolchain explicitly
uses i386-pc-win32 and Pentium III; no Pentium IV/SSE2 target assumption.
For Xbox COFF constructor ownership, GNU objcopy renames actual
.CRT$XCU sections in the explicit backend, preserving data and
relocations, and the generated sentinel sections have matching read-only
attributes. The existing original module manager executes the relocated
constructors at module-open time. The native synthetic two-module
diagnostic in XBOX_BRINGUP.md proved the dependency and constructor
order, isolated duplicate exports, and repeated-open guard.

## Actual build evidence

- 96 p3shared objects built using the explicit Xbox toolchain and
  archive/table path. 14 constructor slots independently verified.
  p3shared archive SHA256 54181dc9e0ed604a42fafc138b55c8105e8806c17e8f71865d4b63e2798a29b7.
- One broader actual build completed 502 original ordered COFF objects,
  seven archives, generated module table and module-manager COFF object:

| Archive | Members | Retained constructor slots |
| --- | ---: | ---: |
| client | 3 | 0 |
| duke_base | 317 | 130 |
| loaders | 14 | 0 |
| p3shared | 96 | 14 |
| pmd | 5 | 1 |
| prism3d | 63 | 21 |
| psm | 4 | 0 |
| Total | 502 | 166 |

Independent readback checked original/isolated constructor data and
mapped relocation identity for all 502 objects, ordered archive member
lists, byte-identical p3shared archive to the single-module build, and
actual table/manager COFF objects. The original source tree remained
byte-for-byte unchanged. P3shared disassembly had no observed SSE2 XMM
mnemonics; this is a partial actual ISA audit, not a claim of all modules
tested on physical hardware.

The shared legacy CRT aliases and correct original i386 fastcall
trampoline signatures are source-level target compatibility changes;
missing functionality is never replaced with success placeholders. The
new Xbox main/optional platform source preserves genuine entry order but
is not yet linked with all game modules. Actual graphical/audio/input backends, final linking and normal game start remain open. Nothing here proves a native
game menu or level. Game data, generated objects, binaries and firmware
must stay out of Git.


## Shared numeric owner and experimental Granny archive build

The actual NXDK floating decimal conversion stubs cannot parse game data.
The Xbox-only prelude redirects decimal and the six real float-scan
calls through one shared source owner, using the external MIT
[ffc.h](https://github.com/kolemannix/ffc.h) release v26.12.01,
commit 7ded1cc961cc725b8cf9dfe0d0762a562716e9d0; CMake checks the exact
header SHA256 efadfb5acdd4c25132ed371f95e933bd4a951f092adf0db3b7a355055ebc669c.
No dependency vendoring. Scope is the known C-locale decimal/inf/nan
and actual scan grammar, not a claim of all libc formats. The seven
ordinary core archives rebuilt from scratch; actual original textpars
and game_track objects reference port_xbox_strtod and port_xbox_sscanf.
The forced prelude dependency is explicit because the incremental
Generic COFF build otherwise retained stale objects. Native decimal
owner isolated tests v1 and reproducible v2 passed 7 actual checks each. The complete game parser
has not been exercised on Xbox.

The explicitly opt-in DUKEMP_XBOX_GRANNY_NOEXCEPT source overlay models
the sole original explicit C++ throw as actual partial allocation
failure, returns the original catch's error, preserves reverse member
destruction and does not publish a failed session. Only the audited
closed-world Xbox source has the adaptation (86 original catch-all
pairs, sole explicit allocation failure, known static callbacks). Host
exception behavior remains unchanged. This is not an implementation of
general C++ exceptions, and remains restricted to the audited static Xbox source. The actual
original-host exception oracle and native Xbox error-lifetime fixture now
pass identical four failure results, no handle publication, zero live
allocation delta, and genuine warm open/close. See tests/granny_alloc_smoke.
The ordinary SDK C header requirements force Xbox C11 for the 18 C
units; host remains GNU89. An actual opt-in build created nine archives,
590 ordered units (previous 502 + original Granny86 + skmod2), with
generated module table and manager. Granny archive SHA256
7472fdfe3fe6b98f200035a1570c362c1943ba3aae57a08fa50ae4a0dba63a48,
skmod archive SHA256
16f03eab02878ee2887b942d51a532eb1553347ac3eefc9969497c52542abeb7.
The exact production archive has no test instrumentation. No full
executable link, gameplay or menu is implied. Native GL module inventory selects the
three original fixed-function source units; the target display/format
adapter is separately being validated.


The subsequent actual all-12-module production core build (test
instrumentation OFF) compiled and isolated all 595 ordered units. Independent
readback checked archive member order, raw constructor data and
relocation identity for every object; 198 delayed constructor slots
(duke_base130, Granny32, p3shared14, prism3d21, pmd1, others0).
Includes three original GL units and real ds8/input modules.
GL archive SHA256 853df6662842379456819088d97682b1dd12ebc81d37f72af2bcec39bd8d0e0b.
Final native platform link/normal game entry is still separate.

The source instruction audit found actual static frame reservations
348,508 bytes (game_base_proc load_game), 195,968 bytes (save state),
68,548 bytes (shader loader), and several other frames above the SDK
64 KiB link default. The final link path requires ordinary 2 MiB
stack sizing using the supported SDK linker flag. The native entry
receipt v2 records the real current thread stack base, limit, local
address and span before handing control to the game. A smaller actual
stack is a real hold, not a presumed allocation. No claim for dynamic
asset-dependent alloca or actual on-target main stack before launch.
