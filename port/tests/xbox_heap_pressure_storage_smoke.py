#!/usr/bin/env python3
"""Exercise exact fresh-storage admission, using numeric fixture owners only."""
import os
from pathlib import Path
import tempfile
import subprocess

source = (Path(__file__).resolve().parents[1] / "platform/xbox_pbgl_compat.cpp").read_text()
start = source.index("void trim_heap_for_new_storage(")
end = source.index("\n#endif\npixels_t convert", start)
variant = source[start:end]
fixture = r'''
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <stdio.h>
typedef int GLint;
typedef int GLsizei;
struct texture_t {unsigned name; int internal; bool expected_mips;};
struct pixel_plan_t {unsigned bytespp;};
struct heap_trim_receipt_t {
 uint32_t sequence,attempts,last_id,minimum_pages,footprint_before,footprint_after,free_before,free_after,result;
};
static heap_trim_receipt_t duke_xbox_heap_trim_receipt;
static unsigned heap_trim_sequence,heap_trim_attempts,free_pages,queries,calls;
static bool query_before_ok=true,query_after_ok=true;
static bool port_xbox_gl1_query_free_pages(uint32_t &out){
 ++queries; if(queries==1?!query_before_ok:!query_after_ok)return false;
 out=free_pages;return true;
}
static size_t dlmalloc_footprint(){return calls?4096:8192;}
static int dlmalloc_trim(size_t pad){assert(!pad);++calls;++free_pages;return 1;}
#include "variant.inc"
static void reset(unsigned pages){free_pages=pages;queries=calls=0;query_before_ok=query_after_ok=true;}
int main(){
 texture_t t{7,0,true}; pixel_plan_t p{4};
 reset(0);trim_heap_for_new_storage(t,0,2744,true);assert(calls==1&&duke_xbox_heap_trim_receipt.minimum_pages==1&&duke_xbox_heap_trim_receipt.free_after==1);
 reset(1);trim_heap_for_new_storage(t,0,2744,true);assert(!calls);
 reset(0);trim_heap_for_new_storage(t,0,2744,false);assert(!calls&&!queries);
 reset(1);trim_heap_for_new_storage(t,0,8192,false);assert(calls==1&&duke_xbox_heap_trim_receipt.minimum_pages==2);
 reset(0);trim_heap_for_new_storage(t,1,8192,true);assert(!calls&&!queries);
 reset(0);t.internal=1;trim_heap_for_new_storage(t,0,8192,true);assert(!calls&&!queries);t.internal=0;
 reset(0);trim_heap_for_new_storage(t,0,0,true);trim_heap_for_new_storage(t,0,67108865u,true);assert(!calls&&!queries);
 reset(0);query_before_ok=false;trim_heap_for_new_storage(t,0,8192,true);assert(!calls);
 reset(0);query_after_ok=false;trim_heap_for_new_storage(t,0,8192,true);assert(calls==1&&duke_xbox_heap_trim_receipt.free_after==UINT32_MAX);
 reset(21);trim_heap_for_new_image(t,0,128,128,p);assert(calls==1&&duke_xbox_heap_trim_receipt.minimum_pages==22);
 reset(22);trim_heap_for_new_image(t,0,128,128,p);assert(!calls);
 reset(5);trim_heap_for_new_storage(t,0,21872,true);assert(calls==1&&duke_xbox_heap_trim_receipt.minimum_pages==6);
 assert(duke_xbox_heap_trim_receipt.last_id==7&&duke_xbox_heap_trim_receipt.footprint_before==8192&&duke_xbox_heap_trim_receipt.footprint_after==4096);
 puts("PASS 13 fresh-storage admission cases (numeric fixture owner)");
}
'''
with tempfile.TemporaryDirectory(prefix="duke-heap-storage-") as d:
 p=Path(d);(p/"variant.inc").write_text(variant);(p/"test.cpp").write_text(fixture)
 for opt in ["-O0","-O2"]:
  subprocess.run([os.environ.get("CXX","c++"),"-std=c++17",opt,"-Wall","-Wextra","-Werror","-fsanitize=undefined",str(p/"test.cpp"),"-o",str(p/"test")],check=True)
  subprocess.run([str(p/"test")],check=True)
