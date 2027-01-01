# Optional terminal public audio admission receipt

An actual ordinary first-map load reported that the original sound-device
read path could not admit a sound. The original supplied ZIPFS member is
present; the high-level message means port_sound_new returned null, not
that an archive entry is missing or that any particular lower-level
failure is established. The existing successful-order receipts cannot
explain a constructor which did not publish an order.

This isolated, default-off candidate observes only the terminal public
admission outcome on the original producer. It records one of six
coarse categories: invalid public argument, unavailable output device,
sound-owner allocation returned null, ordinary encoded-copy allocation
returned null, other rejected admission (reason deliberately unspecified),
or original sound order successfully queued. It does not label a generic
rejection as invalid audio or a decoder fault. Queued is not proof of
worker acceptance, callback delivery, or actual audible output. No
file names, addresses, allocation sizes, encoded bytes or samples are
recorded. It does not change any original guard/allocation, attempt,
decoder behavior, cleanup, retry, owner lifetime, or source result.

The generated source remains off unless explicitly opted in. Prepare a
fresh private source copy with the pinned generator:

```sh
python3 -I port/tools/prepare_xbox_audio_admission.py ORIGINAL_PINNED_SOUND_CPP NEW_SOUND_CPP
```

The unchanged production source and app128 preparation remain separate.
The tool checks the original input identities and asserts each exact
source anchor; it does not change any encoded-content handling block.
The actual current app128 generated output is 43,952 bytes, SHA256
`96cbcdbc99f278612b7c5a2f6648075055750c26b86cd9a09d5a88766773b828`.
The receipt header is 2,361 bytes, SHA256
`1a478d75f3f875ba5a54460c8ef5f28cf8f1edeef1e7eb6842f3539b3e99da2a`.

Independent actual root compile using the exact recovered native
sdl_sound target argv, with only dependency outputs redirected and a
canonical VFS source overlay, gave:

- OFF: 42,947-byte COFF, normalized SHA256
  `bf5b267819dc90b422276c0ad5483b3198f497f312b69ccb38328260b85e1092`,
  exact retained original object after zeroing only the COFF timestamp.
- ON (explicit DUKEMP_XBOX_AUDIO_ADMISSION_MEASURE=1): 44,258-byte COFF,
  normalized SHA256
  `00ed0469d3ad6685fb13e24bad3e4a6d8bdb45f33ce26c049c6fbcf7c247bd15`.
  Public defined symbol set adds exactly one receipt, undefined symbol
  set identical, no loss of original owner. Existing unrelated warnings
  in other optional metadata receipts were identical in both compiles.

Host-only metadata test `port/tests/xbox_audio_admission_smoke.cpp`
passed 55 exact checks at both O0 and O2 under pinned clang20/lli,
trap UBSan. These test only metadata counter classification, terminal
publication, sticky omitted and bounded counter behavior; there is no
runtime allocation failure injection or encoded input. There is no native
link, activation or physical audio result yet. The appropriate independent
positive native fixture is a synthetic WAV-only lifecycle with normal
public argument guards, ordinary opened device, two voices sharing one
source, normal finite nonmusical pulses, mute, real teardown and reopen.
No protected music or game data is needed. Do not activate this candidate
in a normal game until independently qualified.

## Standalone synthetic WAV-only target fixture

The exact standalone `port/tests/xbox_wav_admission_lifecycle.cpp` and
`port/tests/build_xbox_wav_admission_lifecycle.sh` exercise the public
application audio admission and lifecycle path using two synthetic
nonmusical scalar pulses. No original game music, encoded fixture
input or decoder changes are used; the pinned already-built public
archive is link-only. Root reproduced host O0/O2 metadata PASS55
and exact i386 COFF OFF equality excluding timestamp; ON added only
the intended receipt with identical undefined imports. The actual
fixture linked with the explicit 21 allocator, 9 SDL atomic, 6 HAL
audio and 30 SDL audio owners, exact application/stacks/trace owners,
and the extra 76-byte admission receipt. Native terminal validation,
actual output and production activation remain unproven; this is a
detached build, not a change to the ordinary game.
