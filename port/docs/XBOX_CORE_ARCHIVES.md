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
is not yet linked with all game modules. Granny exceptions and skmod,
real decimal parsing, actual graphical/audio/input backends, final
linking and normal game start remain open. Nothing here proves a native
game menu or level. Game data, generated objects, binaries and firmware
must stay out of Git.
