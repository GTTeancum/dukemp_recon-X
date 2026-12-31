# Optional original ZIP output-window lazy ownership

The original deflated ZIP stream allocates a full 98176-byte output
window at open, even if it is only used for whole-file reads, which
already decode directly into the caller buffer. This opt-in defers
the exact full-size output-window allocation until the first actual
partial read, then retains it through existing seek/read/reset/close
lifetimes. The original 32768-byte input and dictionary, exact output
window capacity, original decoder and every actual decode boundary stay
unchanged. An unpublished stream allocation failure frees its original
file owner; a first partial allocation failure leaves source state,
references and position untouched and returns ENOMEM. No archive,
format, music, pool or source asset change. Xbox core-only optional
DUKEMP_XBOX_ZIP_LAZY_WINDOW=ON; original source tree intact.

## Native source A/B

```sh
port/tests/xbox_zip_lazy_window/build.sh /path/nxdk /path/llvm/bin \
  /actual/pinned/inflate.cpp.obj /new/private/out
```

The fixture builds actual source ZIP open/read/seek/close and the
actual original decoder with only the three allocator/copy callback
symbols redirected to exact tracked fixture owners. Synthetic
fixed/dynamic/stored entries verified by independent zlib; SHA-256
8703ecd96de00be0626866f6b7f38bacb0d4356ded3866e73774ecfcb95f9dc7.
Before invoking the original streaming loop, bounded source preflight
verified exactly 920000 produced bytes in nine calls on the known
synthetic streams. Both native A/B results PASS (282/297 checks), 20
actual reads and 1566363 exact compared bytes, 7 whole reads, 11
positive partial and 2 zero/EOF, 12 deflated opens/closes and original
stored-file control. Candidate verifies two genuine deliberate
allocation failures and successful retry. Both close all original
owners and trim to exact own baseline65536 bytes and15842 free pages.

| Actual native sample | Original | Lazy |
|---|---:|---:|
| Per-stream requested bytes | 131100 | 32928 before partial |
| Physical page occupation after 12 opens/whole reads | 384 | 96 |
| Actual physical pages after two partial windows | 384 | 160 |
| Actual owner usable bytes after opens | 1573536 | 395616 |
| Actual owner usable bytes after partial | 1585068 | 603524 |

Exact measured savings 288 physical pages with idle/whole handles and
224 after two partial windows. Both preserve the original full window
for every partial access; original has12 such owners, candidate2. The
true retail distribution remains unknown.

The initial OFF baseline trial held at check203 on a direct backward
seek to a positive offset before the current retained window. The
original reset then calculates an unsigned available span from an
unfilled window; direct positive seek after reset is not qualified.
The corrected parity test explicitly covers backward inside the filled
retained window, rewind to zero and exact refill, followed by positive
seek inside that filled window, forward beyond-window and sequential
crossings. No original engine behavior was changed to manufacture
a pass. A reduced input/output capacity proposal was not activated:
original stored-block continuation is not proven at new boundaries.

No game data, private inputs, executable or firmware distributed.
