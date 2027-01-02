# Detached HAL color-surface ownership trial (not a production option)

Follow-up to the passive observation fixture in ../xbox_hal_surface_observe.
This trial is limited to the already checked two-color 640x480 and
1280x720 32-bit lifecycle. It does not change render submission, waiting,
retirement, DMA, or the original default build. It uses synthetic rectangles,
not retail assets.

The pinned generator changes the separately owned SDK HAL allocation into a
borrowed view of the existing PBKit color base only after the original checked
retirement predicate and physical scanout check pass. The existing checked
close restores the scanout to color zero and checks DMA before transferring
ownership of the complete color allocation to HAL. The original next mode
initialization blanks video and frees the HAL owner. Active borrowed state
rejects mode changes; the saved-data address must be empty. The independent
baseline replay verifies both original COFF objects byte-for-byte except the
timestamp, verifies original compact/dual owners, then checks all original
external symbols plus the exact additive owner symbols and exclusive link map.
No default or production game object is replaced.

## Trial 1
XBE e152864303a57af06706fbf6a6a185729ffdec6e7c51c05d6ff846de46d72103.
Actual native receipt: sequence 2, status 2, first check hold 6, zero completed
cycles, mode 640x480 and separate 1,228,800 B HAL owner. No memory saving
was established by this run. The fixture incorrectly assumed that the
successful display-open call preceded all PBKit retirements. The pinned
PBGL init calls pbgl_target_back_buffer, which calls the checked
duke_pbkit_dual_finish_wait, before returning. Thus display-open itself
actually issues/retires a frame. Trial 2 checks the real initialization
retirement and tests inactive rejection before opening instead, retaining the
explicit later present, distinct allocation and scanout guards. It adds an
explicit saved-data-address-null ownership guard. All existing production
retirement, idle, DMA and checked-close conditions remain unchanged.

## Trial 2
XBE d319ccef90b94e65f12ae167deb4e7cc66500dd4c0093b94e16c3a2c1c7a5b6d.
ISO 690cbbc3d7f673e1dfddd61a48b9d20365d1f654ed927e93c2402c5457e1aa46.
Actual native PASS: stable duplicate 496-byte terminal receipt, seq2/status1,
285 checks, hold0, four cycles, four initialization retirements, Xemu exit0.
Each cycle made 12 draws, 24 exact RGB readbacks, 13 checked presents, 13
retired scanout checks (both surfaces observed), and rejected six invalid
ownership operations. No readback error; scanout was unchanged on detachment.
After close the existing checked vblank and DMA flags were both 1. Actual HAL
debug redraw produced 216 nonzero pixels on the adopted first surface and
preserved both second-surface sentinels.

| Mode | Free pages before/after detach | Saved during live mode | HAL owner after close | Free after close |
|---|---:|---:|---:|---:|
| 640x480 | 14949 / 15249 | 300 (1,228,800 B) | 2,457,600 B | 15587 |
| 1280x720 | 12965 / 13865 | 900 (3,686,400 B) | 7,372,800 B | 14387 |
| 1280x720 repeat | 12965 / 13865 | 900 (3,686,400 B) | 7,372,800 B | 14387 |
| 640x480 return | 14949 / 15249 | 300 (1,228,800 B) | 2,457,600 B | 15587 |

Repeated live and closed physical totals agree at each mode. This is a
detached owner/lifecycle result, not proof of savings, stability, frame rate,
or campaign completion in normal gameplay. Production remains unchanged.
Next qualification: a separate pending-retirement rejection test and normal
game integration/close/reopen from the original source sequence, with
independent checked owner and baseline verification and no weakening of any
existing guards.

## Trial 3: unconsumed retirement rejection
XBE 1fb0ef99ea284d69a2099176bee5c0997ace340ee2863b100b9d12b3d942d24e.
ISO c8011e831cc4f068f421b78d2d5576a932db42453fda11cbe1e7b19ac09b2df8.
Actual native PASS: stable 496-byte terminal receipt, seq2/status1,
297 checks, hold0, 4 cycles; host exit0. Each cycle used the existing
public present/finish path to issue one unconsumed retirement, verified
the original checked-close predicate returned false and the detach was
rejected without altering HAL ownership, then consumed the retirement using
the original checked finish path. The existing synchronization source was
unchanged. All four repeated modes subsequently retained the exact Trial 2
300/900/900/300-page reductions, unchanged scanout at detach, 52 checked
presents, 96 correct RGB readbacks, 28 rejected ownership operations,
4 clean closes and guarded debug redraws. This qualifies the isolated
negative ownership case only, not normal gameplay.

## Optional normal-entry trial build
`port/tools/build_xbox_hal_surface_transfer_trial.py NXDK LLVM PBGL VERIFIED_D16_BUILD NEW_OUT`
is an explicit private test build, not part of the ordinary builder or a
default runtime setting. It requires both ordinary baseline verification and
the separate detached lifecycle qualification above. It regenerates and
compiles the same two ownership sources, plus a narrowly generated display
owner that tries detachment once after the first successful ordinary present
in each supported mode. On rejection that mode retains its original HAL
allocation; the numeric receipt does not claim a recovered allocation.
Successful normal shutdown records the adopted allocation through the original
checked close. The original default build and all original game sources remain
unchanged.

The original compact verifier and checked dual verifier run before relinking.
The exact original SDK HAL, checked PBKit, and display COFF are replayed and
compared apart from their timestamp. The ordinary link recipe is used without
changing any other input, and every original linker-input hash is checked
before/after. The first map audit caught a format mismatch (16-digit Rva+Base);
a second identified the two compiler-generated assert __FILE__ string symbols
and the equivalent "0" assertion string coalesced between the two replaced
objects. The corrected audit identifies those precise COMDAT literals from
their actual object bytes; all original public code/data ownership and
unrelated static ownership must match. No original guard is disabled.

Trial build R3: original public map 26,995 symbols, candidate 27,003,
eight exact extra exported ownership/receipt symbols. Unchanged static owners
match exactly. XBE 77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e;
ordinary game launch testing is separate and must establish actual allocation
savings, gameplay stability and correct close/reopen.

### Normal-entry R3 actual gameplay, Jan 1 11:50–11:56 PM ET
Private disc ISO SHA-256 fb2b780da68b6c7bfc4eadef812d29a3fdc43d3814a50e87f4e022918250293f.
All 26 original asset-file hashes matched. Actual ordinary game start reached
source 595 resolution 1280x720x32. The first real completed present published
an 88-byte stable ownership receipt: seq2/status1, mode1, one attempt/success,
3,686,400 B original owner to zero, 6,227 to 7,127 physical free pages
(+900, 3.516 MiB), borrow active, close count zero. Actual original menu,
Load Game, original Play and A01 connection ACK745 reached the saved ledge
at frame 602 (HP52/pistol107/Nuke1); genuine Left input moved to the wall at
frame616. Real F5 source747–752 performed original screenshot, map+sky saves
and 64-row callback. Two F9 inputs followed original confirmation, restored
map+sky and ACK888 with the saved ledge and HP/ammo/Nuke intact at frame701.
Escape source889–894 generated original menu thumbnail and callback.

Physical completed-present samples f598–690: 1,416 minimum free pages;
reload f698: 688 free pages (~2.69 MiB, ~61.31 MiB occupied). This is not
the 50 MiB target. No sustained 30 FPS or new campaign checkpoint established.
Actual Quit accepted at source897, both worlds saved at901–902; display
close status5 f794 with cumulative GL errors2. HAL terminal seq4/status3,
borrowed0, one close, complete 7,372,800 B color allocation adopted, free
1,998 pages. **Full normal Quit remains held:** after source907 (duke_base
unloaded), no source908–911 or new entry receipt was seen in the following
bounded ~70 host seconds. Host stopped the run explicitly; no normal-exit
or clean-reopen claim. Default owner remains unchanged, trial not promoted.
The precise cause of the stalled source teardown is not established.
Next: independently verify saved-file metadata on a private copy; compare
ordinary source shutdown and the retained-close ownership obligation before
any change. Keep existing retirement/DMA and previous held lanes untouched.

After stopping the held game run, the existing independent native save
metadata verifier on a separate copy of its HDD returned stable terminal
seq2/status1, 266 checks, zero hold, 3,408,359 bytes across 834 reads,
complete quicksave SHA-256 d50ae0922e4e05d36e0bd7cf4745fb7379af3fe00f5e7aaef4e9adce1ecb288d,
host exit0. This independently verifies persistence despite the later
shutdown hold; it does not establish clean shutdown or reopen.

### Repeat R3, menu-only normal Quit and reopen, Jan 2 12:04 AM ET
Same verified private XBE/ISO and independent copy of the prior durable HDD.
First real present again recovered exactly 900 pages (6,226 to 7,126).
Original 720p menu loaded normally. Genuine keyboard Quit accepted; original
source 620–627 completed skmod, duke_base, loaders, GL, DS8 and input
unloads, then sys shutdown. Display close status5 at f279, cumulative GL0,
free5,933. HAL ownership receipt seq4/status3, adopted 7,372,800 B, no
borrow, one successful close, free5,933. Same guest then observed expected new
entry stage7 with distinct stack allocation and a fresh 720p first present,
again +900 pages (6,231 to 7,131); genuine reopened main menu visible.
Thus menu-only normal Quit/reopen passes with this candidate. The earlier
post-reload full game shutdown hold remains separate and unresolved.
Next repeat from the reopened instance: actual saved-level Play, normal Quit
without F9, to distinguish a general loaded-world teardown issue from the
reload path. Neither default promotion nor campaign progress is implied.

The reopened instance's genuine Load Game/Play then reached original
A01 ACK745 and frame560, same HP52/pistol107/Nuke1 ledge. Left movement
and real F5 source746–751 passed; no F9 was invoked. Escape752–757 menu
thumbnail callback, Quit760 and original world saves764–765. Actual
display close status5 f669, GL1, free1743; HAL seq4/status3, full adopted
7,372,800 B owner, borrow0, close1. Full shutdown again stopped logging
after source770 (duke_base unloaded): no GL/DS8/input/sys shutdown or
new entry in the following bounded ~75 host seconds. Host stopped the
run explicitly. Minimum live completed-present sample701 physical pages.
Thus F9 is not necessary to reproduce the loaded-world teardown hold;
menu-only normal shutdown/reopen passes, loaded-world shutdown remains
held. The precise reason is not yet known.

A separate opt-in shutdown-only observer was prepared using
`prepare_xbox_library_shutdown_measure.py` and
`build_xbox_library_shutdown_measure.py`. It records numeric boundary
markers before/after ordinary module unlock, DLL shutdown callback,
message, and normal proc clear; GL's existing DLL shutdown wrapper
records entry/return. It does not change any source decisions, source
loggers, game state, renderer, allocator, or retirement.
The generator pins the exact already-applied sys source and original
GL DLL source. Two real units are compiled with the exact normal core
recipe and namespaced through its existing module isolation; baseline
raw and isolated COFF replay passes, original constructor records are
identical, every other archive member byte-identical, and the actual
link public map adds exactly two numeric receipt/marker symbols.
Unrelated static owner mappings are unchanged.
Diagnostic R2 XBE d4efe62b67676756339a2745edf2013d1ac917125467cafeef3c0d84ef4148f3.
Normal-entry native verification pending; prior held lanes and baseline
remain untouched.

### Boundary observer R2 normal-entry native result, Jan 2 12:15 AM ET
Exact diagnostic XBE above; private disc ISO
83e4dd52534614dcc4ed3da5ca8f23c6a54cfdb940a77adebda37480ef5dc548.
Ordinary 720p startup again gained 900 physical pages (6228→7128).
Original A01 ACK745, f464 saved ledge with HP52/pistol107/Nuke1; actual
Left movement f472 and F5 source746–751 original map+sky save and
64-row callback, no F9. Escape752–757 returned menu with actual callback.
Quit760, original both map saves, display close status5 f547 cum GL1,
HAL terminal status3 close1/no borrow/adopted7,372,800 B/free3317.
**This time normal full Quit passed:** source 766–774 includes GL, DS8,
input and sys shutdown, followed by expected distinct new entry stage7.
Actual stable 180-byte shutdown receipt seq96/status1/events48/last
module0 phase8, each module 0–7 at phase8, GL enter1/return1. Fresh
reopened 720p first present again gained 900 pages (6231→7131).
Live completed-present minimum was 1512 pages; previous holds were
688/701 and close free1998/1743 versus this run's3317. The observer and
run timing/layout are different: this is a measured successful run, not
a resolution or proof of the reason for earlier holds. Continue a repeat
through actual loaded-world shutdown at comparable pressure without
forcing allocation or source state.

Same observer guest reopened, loaded the just-saved wall/ledge through
original menus, and reached ACK745 (frame931) with same HP52/pistol107/Nuke1.
Real Right movement, F5 (source746–751 from typed log ring), two real F9
confirmation inputs, restored ACK888 and visible frame1006 at the saved
ledge, HP/ammo/Nuke matched. Actual Escape thumbnail source889–894,
Quit897 and two world saves901–902. Display close status5 f1103 GL2,
HAL adopted 7,372,800 B and borrow0/close1, free2623.
Actual expected fresh stage1/stage7 entry followed ~4.3 host seconds
after display close; new 720p first present again +900 pages. Final
library boundary receipt and source908–911 were not sampled before this
restart, so do not claim that exact full shutdown marker a second time.
This differs from the prior held runs (no new entry over 70–75 seconds).
The diagnostic run had more free memory at close than both held
non-observer runs; no causal attribution or production promotion.
Host stopped after observing the fresh entry/actual 720p startup.

### Ordinary 640×480 paired-profile comparison, Jan 2 06:57 AM ET

A and B use the already existing exact normal HD baseline
XBE 0d940e09f2454547a34e9f7364e2570a7258b33bee28856141a68eda2a56d350
and dedicated three-owner R3 HAL candidate XBE
77fc932530935f1939404511fcc55ca93456fd8e912996a4c79530624feb115e.
The private discs have 26 identical original data files; both start
from copies of the same genuine 4:3 graffiti checkpoint HDD
f4b0d95a379e9c3fac1e0d0350e39aeb96c3ef84c46ed43ed7948875b200d96f
and matching 640 profile. No relink, new overlay, or guard change.
640 mode retains D24S8; both actual displays are 640×480x32/pitch2560.

A actual mode before9148→8210, first complete f1 free8210,
GL0; f0 whole physical census stack515/image1315, CRT3,670,016.
Original named My Game → Play ACK746, f715 rooftop health52/pistol107/
Nuke1. Genuine Right movement f730 down to billboard ledge and F5
source749–754 (64 row callback) f750 PROGRESS SAVED. Genuine two-step
F9 prompt f764/restore ACK890 f795 same position and HUD. Subsequent
movement f807, Escape thumbnail894, ordinary Quit899, disconnect902,
original saves903–904 and module shutdown. Actual terminal display
status5 f907 dimensions/pointers zero, GL0/free4362, then distinct
fresh entry and re-opened 640 first-present free8215. The first
epoch minimum sampled free2207; whole-memory f840 also2207.
Baseline host stopped after fresh entry, not an interrupted Quit.

B actual stage7 retained14132 vs A14131 (one page of unrelated
kernel pool variation); mode before9149→8211 same 938-page
mode cost; whole f0 before transfer stack515/image1315 and CRT
3,670,016 identical. **B actual first completed present f1 8511p,
GL0; HAL stable seq2/status1 mode1 attempt/success1, width640
height480 surface1,228,800 B, physical free8211→8511
(+300 pages = exactly 1,228,800 B / 1.172 MiB), separate HAL
backing1,228,800→0, borrowed1/close0.** This is direct owner
evidence, not a dynamic gameplay delta. The first-present A→B
difference is301 pages, of which300 are the recorded HAL transfer
and one the pre-existing initial difference. Dedicated B receipt
address/owner is independently map verified; strict generic
unchanged-receipt-owner checks were not relaxed. Ordinary B
gameplay, save, restore, close/reopen and sustained timing remain
separate pending steps at this checkpoint. No production default
promotion or universal memory/FPS claim.

### Ordinary 640×480 R3 complete paired lifecycle, Jan 2 07:02 AM ET

Same B exact candidate and unchanged data/profile above. Through the
original Load Game/My Game/Play UI, source ACK745 and actual f484
loaded the same 4:3 upper rooftop, health52/pistol107/Nuke1. Genuine
Right movement f491 reached the matching lower billboard/AC ledge.
F5 source748/751–753 original map/sky and 64-row callback, f505
PROGRESS SAVED. Genuine F9 prompt f512, second F9 original quickload
759–760, restored sky886 and connection ACK889; f626 actual same
lower ledge/HUD, further actual Right f638. Original Esc menu
thumbnail callback893 and ordinary Quit898, original disconnect901
and map/sky saves902–903, module shutdown through908.

**Actual terminal HAL and new entry pass:** display f731/status5
sequence2930, dimensions and pointers zero, completed=attempted,
GL0, free3911. Stable HAL seq4/status3, borrowed0, close1,
adopted full 2,457,600 B, free3911. Genuine subsequent distinct
entry stage7 with stack span2 MiB and retained14137, actual new
mode-open free8215→8515 and stable HAL seq2/status1 borrow1,
again exact **+300 physical pages / 1.172 MiB**. New 640 completed
present(s) GL0. Host stopped after actual normal restart, not
an interrupted game Quit. No later named-save metadata claim.

For comparable actual captures A→B free pages at initial roof
f715/f484 were 2730→2972, lower ledge f730/f491 2685→2819,
F5 f750/f505 2680→2814 and F9 prompt f764/f512 2749→3124;
these vary with original activity and allocation history. Around
initial loaded roof, the same CRT arena size19,529,592 had
237,568 B more mapped B capacity (58 pages), so dynamic net
headroom is not the exact 300-page owner saving. Both original
mode costs and stack/image/CRT startup ownership matched,
apart from one initial kernel page. No new release policy,
default promotion, FPS, 50 MiB worst-case or campaign claim.

Independent native review found 390 valid B completed display samples
in the first epoch, minimum2357 pages (54.793 MiB occupied)
versus A2207 (55.379 MiB occupied). At the matched restored ledge
(A f795/f807, B f626/f638, same 945 images+2 subuploads)
free2337→2487 (+150), and late menu free2207→2357. The later matched
whole census shows B CRT mapped capacity +151 pages (618,496 B)
at equal stack/image owners, consistent with most of the variation.
Terminal free A4362 vs B3911 is not a leak: B has adopted both
color surfaces during close and retained larger CRT capacity;
actual fresh first-present and new ownership receipt re-established
the same direct saving. This confirms this ordinary 640 lifecycle,
not a full-game worst-case qualification.

### Same-process original Graphics menu cycle, Jan 2 07:30 AM ET

Exact same B candidate, unchanged HDTV profile and same named-save
starting disk. One genuine entry stage7 (t86.989, retained14133,
2 MiB stack span); no reboot between these four original mode opens.
Actual Graphics menu resolution/Accept controls caused the initial
640 normalization, then 1280×720, then 640×480 again. Original
source shutdown/init pairs 616/617, 621/622, 630/631; actual 720
pitch5120 and returned 640 pitch2560. All completed displays GL0.

| Actual open | HAL sequence | Free before → after | Retired independent backing | Close sequence / adopted bytes |
|---|---:|---:|---:|---:|
| 640 initial | 2 | 8212 → 8512 (+300p) | 1,228,800 | 4 / 2,457,600 |
| 640 normalized | 6 | 5868 → 6168 (+300p) | 1,228,800 | 8 / 2,457,600 |
| 1280×720 | 10 | 3884 → 4784 (+900p) | 3,686,400 | 12 / 7,372,800 |
| 640 returned | 14 | 5868 → 6168 (+300p) | 1,228,800 | 16 / 2,457,600 |

Retired backing zero after each; each actual close status3, borrow0.
Attempt/success counts 4/4 and close count4 at terminal. Mode2/3/4
initial CRT footprint exactly12,316,672 B, stack611/image1315 pages.
Settled menu free floor 6034 during normalized640, 4616 at720,
6003 after returned640. The 900 and 300 page gains are independent
live-mode savings, not additive memory. Menu-only occupancy is not
gameplay budget or a general leak qualification.

Actual ordinary Quit selected at f5356, confirmation f5467; Y
source640, original unload643–647. Final display status5 seq22160
f5534 completed=attempted, dimensions/pointers/vblank zero, GL0,
free7056; HAL seq16/status3 close4 adopted2,457,600 B free7056.
Distinct new actual entry stage7 t600, retained14137, 2 MiB span,
first mode640 free8215→8515 and HAL seq2/status1 again +300p.
Actual new completed frame f1 GL0. Host stopped only after normal
restart. No default promotion, hardware FPS or campaign claim.
