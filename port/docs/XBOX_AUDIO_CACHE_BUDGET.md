# Native soft shared decoded audio budget

The actual V12 normal New Game run reached the avatar/HUD source path
with 493 physical pages last observed available. The real decoder
receipt had returned from 315 decode calls, and the existing source
shared decoded cache count peaked at 7,192,714 bytes (menu 2,579,670).
This is actual memory pressure, not proof that audio caused a guest
reboot or that any hardware output completed.

Only Xbox changes the shared decoded cache's existing **soft** target
from 16 MiB to 2 MiB. The source already evicts the oldest inactive,
encoded, decoded sound before attempting a new shared allocation. If
nothing eligible remains, the original loop breaks and allocation
proceeds, even if the target is exceeded. Live voices, decoded-only WAV
data, private streaming rings, source decode/resampling, source clip
data and the original 4 MiB long-stream threshold are unchanged. No
cache success, dropped sound, hardware readiness or playback is faked.

Synthetic metadata tests compile the byte-exact original eviction loop
from the current source with both original host and Xbox budgets.
O0/O2 UBSan passed seven cases per mode: exact target, eligible oldest
eviction, no eligible live/decoded-only retention, one oversized
request, private ring bypass, source tie order and encoded-not-decoded
exclusion. No audio samples, sound files, real voice or actual device
are involved in the policy test.

The actual shared mixer target links with pinned NXDK SDL2 and Xiph in
the existing no-media thread trace fixture. Host O0/O2 object files are
byte-identical to the prior mixer. Normal source native re-run must
measure actual shared cache peak/physical pages and gameplay behavior;
the 2 MiB target is not a hard allocation cap or proof of reclaimed RAM.

Actual V13 normal source rerun with the 2 MiB candidate and 12 MiB
source pool reached the same first campaign HUD frontier. Real
standard USB Up/Return selected New Game Normal; source e01_intro
server/connection/player ACK, avatar, camera and scr_hud.sc read
completed. At 697 real presents, 55 uploads, 493 physical pages
remained. The actual decoder had exactly 315 starts/315 returns,
7,192,714 bytes current/peak, identical to V12 at this frontier.
Thus the candidate has not reclaimed memory in the observed level
entry. The ordinary soft target allows excess when nothing eligible
can be evicted. No app mixer callback receipt or audible playback
was observed. Do not count this as a level or campaign pass.

V13 ordinary XBE SHA256
8beb105f3b8b79237231e9bbf2bd9f64effef9e47d0d534ebe3dee6516cf610a.
