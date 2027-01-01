# Optional interrupted script command cleanup

The source destructor previously removed the list's nodes, leaving
separately allocated command payloads after interruption. The optional
Xbox-only source overlay uses the original shared `remove_first`
operation and deletes each payload, preserving the completion path's
node-first order. Original `src/` remains untouched. Default OFF.

Generate the corrected-only fixture from the exact repository source
and overlay using `generate.py`; it uses test-local allocation hooks
and never launches retail code or uses game assets. Build/run host:
`./build_host.sh LLVM_BIN NEW_OUT`. Native build: `./build_native.sh NXDK LLVM_BIN NEW_OUT`
(pinned NXDK 112f0f4a, LLVM 20.1.8). The valid positive test exercises
empty lists, all subsets of already-completed commands through 12 items,
and repeated cleanup, checking returned payload/node identities and
order. Host O0, O2 and Os each actually passed 1,507,353 checks over
8,191 cohorts, 90,114 payload frees and 90,114 node frees, including
45,057 destructor cleanup payloads. A separate corrected-only Xemu fixture actually passed the same
counts, with two byte-identical terminal 48-byte receipts and normal
host runner exit. This is a native isolated test, not production
activation. XBE SHA-256 e59305c1c515c833b7a6ce4a16f20bfc9ef0346561f7c05c9221e8dbe1cb2711. No exact production-memory saving
or campaign assertion is made.
