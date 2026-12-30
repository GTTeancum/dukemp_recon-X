#!/usr/bin/env python3
"""Detached named texture-owner lifecycle queries. No pixel or game data."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit("usage: prepare_xbox_pbgl_texture_owners.py EXACT_CENSUS_CPP NEW_OUT_C")
src=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(src).hexdigest()!="c0713c5169bf3fe2cc1222663e5b40b81265f877b0d77dc2314c5f3a7c5d2d7b":
    raise SystemExit("unexpected exact census source")
anchor=b"static void census_texture_state(uint32_t event)\n"
if src.count(anchor)!=1:raise SystemExit("unexpected source anchor")
insert=b"""/* Optional diagnostic for existing actual source GL names.  The renderer
 * thread alone calls this at a source-safe read-only point.  Return zero
 * for default/unknown/unallocated/invalid names; don't query arbitrary bases.
 * Never modify binding, texture, GL error or census event state. */
uint32_t duke_pbgl_owner_physical(GLuint id)
{
    if (!textures || !id || id >= tex_cap || tex_cap > 4096u) return 0;
    const texture_t *t = textures + id;
    if (!t->used || !t->allocated || !t->data || !t->total ||
        !t->size || t->size > t->total) return 0;
    return known_allocation_size(t->data, t->total);
}

/* Exact disappearance of a valid named slot after existing tex_free memset. */
uint32_t duke_pbgl_owner_absent(GLuint id)
{
    if (!textures || !id || id >= tex_cap || tex_cap > 4096u) return 0;
    const texture_t *t = textures + id;
    return !t->used && !t->allocated && !t->data && !t->total && !t->size;
}

"""
out=src.replace(anchor,insert+anchor)
if hashlib.sha256(out).hexdigest()!="95e0f4a7de435c08e85982c018e32a41618ed9ef788f63fe37ef2b32b12a9a94":raise SystemExit("unexpected owner source digest")
with pathlib.Path(sys.argv[2]).open("xb") as f:f.write(out)
