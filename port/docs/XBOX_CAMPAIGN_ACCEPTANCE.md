# Native campaign completion acceptance

The user requires a fully completable campaign, not merely boot,
menu, first-map load, or a screenshot. Generate the pinned
observational route plan from the existing upstream tests:
python3 -I port/tests/xbox_campaign_plan.py --output private-plan.json
The generator uses AST only, does not import/execute upstream tests,
and intentionally omits upstream shortcuts/teleport commands.

Actual inventory: 80 ordered route rows, 72 distinct maps, eight
episodes/three parts. First original campaign map e01_intro, first
playable e01p01_a01, final credits row e08p03_a03. All transitions and
objective categories are observation targets, not instructions to
manipulate game state.

Acceptance:
- Normal native New Game via real guest HID/XID input from visible
  menu, original difficulty and save flow.
- Verify each ordered route row on real native source; actual level
  loaded, player/camera/HUD and controls present, legitimate
  objectives/interactions completed, actual source transition to
  expected next destination. Record input action history, source
  log/owner receipts, native frames, real pool/physical memory.
- Checkpoint real save/load and restore through original menu, across
  episodes, genuine file metadata/hash. No synthetic save or direct
  source state editing. Segments may only resume from a real recorded
  prior save with exact linked checkpoint identity.
- Confirm original final boss result, finale/credits and natural
  main-menu return; final campaign 80/80 linked ordered rows. Report
  other controls/hardware (e.g. controller/audio) independently.
- Record source errors/crashes/stops/unknown progress as held or fail,
  never skip or mark pass due only to expected data or input sent.

Only ordinary actual guest input events through supported emulator
or actual controller are allowed for acceptance. Existing source
-map or -nosound diagnostics may independently isolate compatibility
issues, never count as normal campaign completion. Keep owner data,
screens, physical memory receipts and actual save files private;
source-only harness and documentation belong in Git. Do not use
teleport/give/debug helpers or source-event injection to pass.
