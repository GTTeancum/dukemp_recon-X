# Optional inline first q4 VFS lists

The original fixed sixteen-entry directory hash and sorted sentinel-terminated
lists remain intact. With the optional compact directory owner and q4 growth,
four first-list slots (16 bytes each) now share the directory inode's true
lifetime. A list initially owns one exact inline slot; a list whose source
extent grows past four pointer words migrates to a separate ordinary owner,
copies the original extent including its terminator, then publishes through
the original source insertion. Released inline slots can be used again.
The existing separate vfs_make_dir/root path remains independent. Exact
inline identity and duplicate ownership are checked before original source
list traversal, growth and release. No interior pointer is passed to
external realloc/free. The OFF build and original source tree remain intact.

Opt in to DUKEMP_XBOX_VFS_INLINE_Q4=ON only with Xbox core, compact directory
inode and explicit small-bucket q4 policy. Only the two VFS source units
receive the new definition. The exact overlay is applied after the compact
directory, compact ZIP and q4 overlays.

## Detached native validation

```sh
port/tests/xbox_vfs_inline_q4/build.sh /path/nxdk /path/llvm/bin /new/private/out
```

Four actual 64 MiB Xbox fixtures use original source insertion, enumeration,
prune, retained directory snapshots, close and actual allocator ownership.
They reproduce the measured aggregate count 3293 directories, 15561 lists,
23459 entries (39020 entry/terminator slots), with two deliberately
different *synthetic* per-directory distributions. Actual original directory
distribution is not inferred from these tests. All four link maps prove
the exact 21-function allocator owner.

| Fixture | Actual checks | Occupied pages before→full change | Live inline slots | Live external lists |
|---|---:|---:|---:|---:|
| balanced OFF | 535793 | 609 | 0 | 15561 |
| balanced ON | 517382 | 561 | 12913 | 2648 |
| skew OFF | 535793 | 609 | 0 | 15561 |
| skew ON | 540598 | 593 | 7789 | 7772 |

All four terminal receipts seq2/status1/hold0, each 208 bytes. All preserve
15561 exact bucket-order checks, 4391 actual directory snapshots, 1098
retained open files, and full final owner release. Candidate balanced
histogram 64/1/0/0/3228 (0..4 inline slots), 13237 births and 324 exact
migrations; skew histogram 20/0/2651/1/621, 8113 births and 324 migrations.
Within-cycle actual balanced savings 48 pages (196608 bytes), skew savings
16 pages (65536 bytes). All close and trim to zero live owners and their
own 65536-byte baseline allocator footprint. Compare before-minus-full,
not absolute free pages across separate guest boots. This is actual
qualification for the two measured distributions, not a campaign
completion or universal savings statement.

No game assets, private inputs, binaries or firmware accompany the source.
