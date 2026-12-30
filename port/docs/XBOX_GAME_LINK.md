# Complete Xbox source executable link

All twelve modules, 595 ordered core source units, 198 retained original
delayed constructors plus thirteen genuine native platform sources
linked successfully to an actual native XBE. Matching original src/
files remain untouched; Xbox adaptation is under port/. This is a
developer bring-up executable, not a release, and the initial native
audio callback fixture has a real outstanding hold.

Use the pinned SDK, LLVM, GNU COFF objcopy, PBGL and FFC dependencies
documented in XBOX_CORE_ARCHIVES.md and XBOX_GL1_BASELINE.md. Configure
core-only with all modules, XBOX_GRANNY_NOEXCEPT=ON (explicit audited
compatibility), GRANNY_ALLOC_TEST=OFF (ordinary production archive);
the option names are prefixed DUKEMP_. Select:
client;ds8;duke_base;gl;input;loaders;p3shared;pmd;prism3d;psm;skmod;granny.
Build target xbox_core. Build the external pinned MIT PBGL through its
own config file and the original Xiph decoder from pinned sources using
tests/build_xbox_xiph.sh. Then use tools/build_xbox_game.sh, passing
the core build and fresh output plus the named SDK/LLVM/PBGL/Xiph paths.
The script builds source and validates actual XBE stack header. It does
not package data. Users supply their legally obtained installed game
files; no game archives, executables, or generated artifacts in Git.

Actual complete first source link v2:
- PE SHA256 9a49f1ec145b947b86e6a9a7a903f2bae1f1bb611c39308c1912c671691d6910;
  i386, 16 sections, SizeOfImage 6,471,680B.
- XBE SHA256 7461ad8e31a5fbdcc8c0c0aef4e49700a6a1dc473bdb40a6efb6f0a4ee8a2685,
  5,398,528B, ordinary stack header 0x200000.
- Actual LLD map independently checked exactly 198 constructor target
  names/addresses in 12 sections in original order between retained
  sentinels; XBE raw/zero-fill matches PE. No auto game ctor or test hooks,
  no unresolved C++ throw/handler imports; genuine SDK kernel 87 ordinals;
  source port_main prism3d at 0x29f3b0; self-owned entry receipt 0x5168f0.
- Actual native stack fixture with the supported -stack:2097152 option
  passed 512 real ordinary writable pages, same thread, nested exact
  348508+195968-byte stack frames and preserved values, 15365 available
  pages before and after. Native entry v2 separately checks real current
  stack ownership. Dynamic source alloca extents remain runtime work.
- Actual native sound diagnostic opened SDK device2 with actual Xbox
  driver, 48000Hz, S16 stereo, 1024 sample blocks, but callback count
  remained zero and test cleanup failed to reach terminal status; this
  is a real hold. Source was linked, not proved audible or operational.
  Do not claim audio success until genuine callback result. The shared
  mixer uses source-derived SDL2/Xiph paths, not a dummy device.
- First actual Xemu game launch with exact user-supplied retail 1.0 disc
  files naturally reached receipt stage7: required original data files
  found, writable home initialized, source p3shared and prism3d module
  constructors returned, real port_main called. Native total16384,
  available13813 4KiB pages, actual primary stack span2097152. Installed
  1.01 patch archive is currently missing. No menu or gameplay claim;
  the next source frontier remains under investigation.
