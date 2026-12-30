# Optional audio metadata observers: configured 16-byte allocator link

This isolated source-only link qualifies the existing independent decoder
cache-split observer and pinned SDK playback-thread observer together with
the currently published, explicit 16-byte allocator owner. It uses the
ordinary normal source path, the same verified core archives as V16 and
the actual USB keyboard adapter; there is no altered command line, no
forced map, no no-sound flag, no asset staging or guest execution in this
qualification.

`DUKEMP_XBOX_USB_KEYBOARD=1`, `DUKEMP_XBOX_AUDIO_THREAD_TRACE=1` and
`DUKEMP_XBOX_SDL_AUDIO_THREAD_TRACE=1` enable the normal keyboard and
optional observers. The updated `build_xbox_game.sh` preserves the explicit
allocator object's placement first in link flags and its map validation.
The generated optional SDK playback object inherits original SDL SDK C
flags, not the game's `-O2` or C-language standard override. All added
observers describe ordinary metadata; no sample/media contents are examined
or recorded and no device result is synthesized.

Actual full XBE link (no packaging): size 5,431,296 bytes, SHA256
`fb346593e1c0ae8c7cc28edb367ce6c538b58a25aa40e495244ca78c2443e4e1`.
Actual normalized COFF allocator SHA256 (only its standard timestamp
cleared) matches prior V16 exactly:
`ded00f96507d455ddc0e5dec7c0daef0694bc3094fc99fe5fd529827a6d01b12`.
The actual link map validates all 21 allocator functions owned by that
one explicit object with the original archive member absent. The actual
local `SDL_RunAudio` implementation is at 0x347d00 in the generated
`xbox_sdl_audio_trace.obj`. Native execution of these observers remains
a separate test.

| Actual linked receipt | VA | Bytes |
|---|---:|---:|
| duke_xbox_mix_thread_receipt | 0x51ded0 | 128 |
| duke_xbox_decoder_thread_receipt | 0x51df50 | 128 |
| duke_xbox_audio_cache_split_receipt | 0x51dfd0 | 128 |
| duke_xbox_sdl_audio_thread_receipt | 0x51f0e0 | 128 |

Addresses apply only to the exact locally linked XBE above. Recompute
from the map for every new link. The source-only synthetic cache-split
fixture independently passed both pinned Clang O0/O2 UBSan builds,
covering exact category totals/counts, cache/accounting mismatch, invalid
channels, arithmetic overflow and committed snapshot sequence. This is
not actual audio playback, controller or game progression evidence.
