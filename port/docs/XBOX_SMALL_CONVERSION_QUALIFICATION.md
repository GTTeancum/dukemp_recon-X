# Optional reuse of the existing bounded texture conversion scratch

A texture conversion for at most 4096 bytes previously obtained a
separate malloc or one-page VirtualAlloc owner even though the serial
chunk converter already owns a static aligned 4096-byte scratch.
DUKEMP_XBOX_SMALL_CONVERSION=1 uses that same buffer for the small
whole-input path, with no owned pointer and no release of static memory.
The original conversion coefficients, GL format and exact synchronous
glTexImage/SubImage calls are maintained. Larger fallback conversions,
direct zero-scratch paths and original mip generation semantics remain
unchanged. The pinned PBGL consumes the supplied data during the call;
the optional candidate does not claim that its independent auto-mip
temporary allocations have been eliminated.

The fixed 52-byte numeric duke_xbox_small_convert_receipt records
the actual small fallback uses, bytes, maximum and free pages immediately
before and after conversion. It contains no source texture bytes.

## Native fixture

```sh
port/tests/build_xbox_gl1_small_conversion_smoke.sh /path/nxdk /path/pbgl \
  /path/llvm/bin /new/private/out
```

Actual 64 MiB Xemu PASS14, terminal seq2/status1/hold0, four actual
small scratch uses (4096, 1024, 256, 48 bytes), same actual free pages
before and after each conversion and no VirtualAlloc scratch.
Six actual GL texture readbacks / 9792 exact compared bytes:
32x32 BGRA base boundary, explicit 16x16 mip, separate 8x8 image,
bounded 4x3 subregion, direct 4x4 RGBA bypass (count unchanged), and
re-read of the original 32x32 after scratch reuse. All closes passed.
This is native validation of the existing whole-conversion fallback,
not a claim that the preceding R17 failure was necessarily a small
request or that full-game memory pressure has been solved. No game
material, firmware or executable distributed.
