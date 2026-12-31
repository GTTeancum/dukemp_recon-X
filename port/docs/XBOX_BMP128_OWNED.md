# Optional owned RGB checkpoint bitmap payload

Original `picture_taken` owns a mutable 128×64 RGB resample until
it returns. Original `write_bmp` sends two header writes, allocates
24,576 bytes for the vertically flipped BGR image, sends one full
payload write, then frees the temporary. R50's bounded outer row
capture removes the original 921,600B backing image, but the second
resample and original writer allocation remain. This candidate
removes only the third logical 24,576B allocation (six requested
4KiB pages, not a measured physical saving).

`DUKEMP_XBOX_BMP128_OWNED=ON` is core-only, default OFF, and
applies only to the shared actual bitmap writer and original picture
callback. It enters the owned writer only for the local `scaled`
RGB128×64 buffer with exact pitch and size. The owned conversion is an
involution: pair top/bottom rows while switching R/B, send exactly
one original-length synchronous VFS write, then involute again to
restore every original RGB byte even on short/error return. The
original two headers, length/order of each write, ignored write
results and original success convention remain unchanged. Original
const writer and all other dimensions retain the original allocation
path. Original callback, screenshot flags, files and checkpoint
serialization are unchanged. VFS synchronous lifetime follows the
actual regular-file `_write`/WriteFile contract and original immediate
free after return. No streaming, partial-write retry or new disk
integrity claim. No production activation.

Independent root host exact tests O0/O2 trap-UBSan both passed48
numeric payload patterns, one full write each, six invalid-shape
rejections,2,786,792 compared bytes,755,224 guard checks. Exact
original full writer synthetic sink O0/O2 trap-UBSan independently
passed384 cases,12,631,680 exact bytes and12,288 guards, exercising
all64 combinations of full,short,zero,negative outcomes across the
two headers and single payload, original const/fallback paths,
nonexact odd pitch, allocation failure and exact bytes restored.
The selected redundant allocation is intentionally absent; no claim
that an earlier allocation failure still occurs. No actual game
file or game state in these fixtures.

Root fresh CMake OFF/ON with existing menu/checkpoint owners both
configured599 command rows; only two intended source flags ON. Exact
generated overlay identity verified independently against OFF text
for both owners. Actual target Release COFF bitmap1110→2007B,
callback5986→6156B in this full-core configuration. Global identities
unchanged except one matching same-module specialized writer definition
and import; three local bitmap helpers only. Detached actual native
execution and normal candidate link/qualification still pending.

The existing R50 genuine rooftop checkpoint source path saves and
cold restores a real A02 pose without this option. Keep this separate
until actual native and normal replay qualification are complete.
