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
