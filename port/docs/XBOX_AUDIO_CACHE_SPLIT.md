# Actual shared decoded cache split

The 2 MiB Xbox soft cache target did not reclaim native memory in the
actual V13 normal source first-map run: shared accounting was again
7,192,714 and last observed free physical pages 493. Do not infer audio
caused the guest fault, or that a lower soft target alone works.

This optional observer samples real worker-owned metadata while the
existing mixer lock is already held, on a cache-count change or idle
return. It adds no allocation, sample read, new lock, decode request,
voice modification or audio substitution. The 2 MiB soft target and the
4 MiB LONG_STREAM threshold remain unchanged.

The own 128-byte receipt duke_xbox_audio_cache_split_receipt, little
endian words: 0–3 magic, 4 version,5 size,6 committed sequence,7 snapshots,
8 valid accounting,9 sum of shared categories,10 existing source kept,
11 decoded-only (file null),12 eligible encoded/no voices,13 referenced
encoded/voices positive,14 stored encoded-copy bytes,15 allocated
private-ring bytes,16 shared decoded sound count,17 decoded-only count,
18 eligible count,19 referenced count,20 voice count,21 shared voice
count,22 playing shared,23 ring voice count,24 playing ring,25 allocated
ring count,26 referenced shared bytes <= current LONG_STREAM threshold,
27 that count,28 largest referenced,29 largest eligible,30 invalid
metadata count,31 overflow count. Valid means exact source accounting
match and no invalid/overflow. This is not a device or playback receipt.

Referenced <=4 MiB is an **upper bound**, not proof of a loop from the
stream constructor; ordinary shared effects may be included. Existing
port_voice_stream(s,loop) uses the same genuine private ring for nonloops
or loops exceeding the threshold, but ordinary port_voice_new(s) uses
shared decode and decoded-only sounds have no encoded source to stream.
Do not lower LONG_STREAM until actual eligible/decoded-only/referenced
split and actual source stream request evidence warrants it.

The independent synthetic metadata test compiles the actual observer
against synthetic metadata only, never PCM, game data, real voice or
device. Both O0/O2 UBSan pass category sums, counts, idle/change sampling,
accounting mismatch, invalid channel and overflow handling. No
game assets are used in build validation. Actual source
current pinned V13 core + this optional platform observer and separate
SDK playback trace linked a real Xbox XBE; no native execution claim.
