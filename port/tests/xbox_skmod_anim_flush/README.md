# Optional animation cache flush correction

Original `skmod_flush_models()` iterates the animation list but reads
its first node on every iteration. A positive-reference head therefore
prevents zero/negative-reference entries later in the list from being
released. A contiguous nonpositive prefix is still closed in the
existing order. The adjacent original model loop already evaluates its
current node.

The optional Xbox-only `DUKEMP_XBOX_SKMOD_ANIM_FLUSH` branch changes
only that animation lookup to the current node; the existing <=0
predicate, Granny close, wrapper deletion, list removal and original
load/unload order are unchanged. No original source files are modified.
The option defaults OFF. Other original callsites, including shutdown,
are unchanged. As already implemented, a wrapper close can release its
own controller reference; the live Granny affector retains its own
independent reference. No new handling of invalid Granny handles is
introduced.

The detached fixture extracts exact pinned original append/remove and
flush bodies and uses the actual original vptrlist header. Only fixture
node allocation and Granny close/return are mocked. The separate
native allocation module is test-local; it does not modify game memory
owners. All ternary refcount patterns of length0..6 (1,093 cases) plus
two original-model-list buckets exercise ordered close/delete/free,
preserved positive references, forward/reverse list links and cleanup.

Actual host O0/O2, both variants:
- OFF: 393,325 checks, 1,932 animation closes, 2,078 stranded
  nonpositive wrappers, 384 deliberately synthetic close errors.
- ON: 403,715 checks, 4,010 animation closes, zero stranded,
  1,206 deliberately synthetic close errors.

Actual pinned i386 COFF fixture XBE links separately succeeded:
OFF SHA256 a409c2e742338608833bd72a537ce16658b87277aa1fd3f166ad8e21141fdd5b;
ON SHA256 074ae933d81cdc651c7bd7e9968d560b7427dd79fb4f12e984f30a51c110caac.
Actual native standalone Xemu A/B both PASS: each two identical 48-byte
terminal records from the named linked receipt, with exact host counts
393,325 / 403,715 and all 1,093 cases per variant. Native OFF retains
2,078 nonpositive wrappers; native ON retains zero. No actual game
allocator or Granny implementation was linked into this detached fixture.

```sh
sh port/tests/xbox_skmod_anim_flush/build_native.sh NXDK LLVM_BIN NEW_OUT
```

Actual original-source Xbox Release -Os generated optional branch
compiled with normalized OFF object byte-identical to the prior
baseline and only 18 fewer raw bytes in ON. All 214 global symbol
names/types are preserved (115 definitions, 99 undefined); neither
object has constructor records. Exact isolated two-member skmod
archive preserved all other members byte-identically and ordered;
only 001_skmod.cpp.obj changed
6fa91ec61f8af43d9b58b7bea1e330b1c2e09de01c8aebabc0f32dab56026775
to c50e1b3b98b66e35cbc9e1a6d0c1f69fc8e20b4dbde23ffc53467f506c0cfe13.
The optional generated source SHA256 is
069ef5382326048d2f1480f56c268ef2970ad8be7d17c9f9d1ab7b265de52a47.
Actual normal game map transition and measured physical or game-memory
benefit remain pending. Default OFF is unchanged.
