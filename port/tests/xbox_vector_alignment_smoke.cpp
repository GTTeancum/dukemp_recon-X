// Game-free ordinary vector/buffer compatibility fixture. Tests the
// existing shared vector helpers with legal 4/8/12-mod-16 scalar inputs,
// and ordinary aligned heap vector storage; no original game data.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "vectors.h"
#if defined(DUKEMP_VECTOR_NATIVE)
#include <windows.h>
#endif

struct receipt_t {
    uint32_t magic[4],version,size,sequence,status,checks,failed,
        residue_mask,heap_alignment,vector_align,heap_growth,math_values,
        color_values,guards,packed_cases;
};
static_assert(sizeof(receipt_t)==72,"vector receipt size");
extern "C" {
alignas(16) volatile receipt_t duke_vector_alignment_receipt={
    {0x454b5544,0x41434556,0x31474c41,0x54504352},1,sizeof(receipt_t),
    0,0,0,0,0,0,0,0,0,0,0,0
};
}
static bool ck(bool ok) {
    if(ok) { ++duke_vector_alignment_receipt.checks;return true; }
    duke_vector_alignment_receipt.failed=duke_vector_alignment_receipt.checks+1;
    return false;
}
static bool run() {
    // The port's default vector types require native full-vector alignment.
    // Packed source manager inputs are not required to satisfy that.
    if(!ck(sizeof(float4)==16 && alignof(float4)==16 && sizeof(int4)==16 &&
           alignof(int4)==16 && sizeof(byte16)==16 && alignof(byte16)==16))return false;
    duke_vector_alignment_receipt.vector_align=alignof(float4);

    // Exercise the shared vector path on the same ordinary allocator used
    // by production, including realloc growth preserving actual typed rows.
    float4 *rows=(float4*)malloc(4*sizeof(float4));
    if(!ck(rows!=nullptr))return false;
    duke_vector_alignment_receipt.heap_alignment=(uint32_t)((uintptr_t)rows&15u);
    if(!ck(duke_vector_alignment_receipt.heap_alignment==0)){free(rows);return false;}
    const float4 original[4]={{1,2,3,4},{-2,0,5,1},{3,4,-1,2},{7,8,9,10}};
    memcpy(rows,original,sizeof(original));
    float4 *grown=(float4*)realloc(rows,8*sizeof(float4));
    if(!ck(grown!=nullptr)){free(rows);return false;}
    rows=grown;
    if(!ck(((uintptr_t)rows&15u)==0 && !memcmp(rows,original,sizeof(original)))){free(rows);return false;}
    duke_vector_alignment_receipt.heap_growth=1;

    // Original source pool blocks, list suballocations and immediate
    // cache slices may be only 4/8-byte aligned. Use actual typed synthetic
    // scalar arrays at all valid residues; never cast them to float4*.
    alignas(16) float packed[32],result[32];
    alignas(16) unsigned char ca[64],cb[64],co[64];
    const float guard=-12345.5f;
    for(unsigned residue=0;residue<4;++residue) {
        float *src=packed+4+residue,*dst=result+4+residue;
        if(!ck(((uintptr_t)src&15u)==residue*4 && ((uintptr_t)dst&15u)==residue*4)){free(rows);return false;}
        duke_vector_alignment_receipt.residue_mask|=1u<<residue;
        for(unsigned i=0;i<32;++i)packed[i]=result[i]=guard;
        for(unsigned i=0;i<12;++i)src[i]=(float)((int)i-5);

        float4 gathered[3];
        if(!ck(((uintptr_t)gathered&15u)==0)){free(rows);return false;}
        get_points(src,gathered);
        for(unsigned axis=0;axis<3;++axis)for(unsigned lane=0;lane<4;++lane) {
            if(!ck(gathered[axis][lane]==src[axis+3*lane])){free(rows);return false;}
            ++duke_vector_alignment_receipt.math_values;
        }
        for(unsigned point=0;point<4;++point) {
            const float *v=src+point*3;
            const float4 q=get3(v);
            if(!ck(q[0]==v[0]&&q[1]==v[1]&&q[2]==v[2]&&q[3]==0)){free(rows);return false;}
            duke_vector_alignment_receipt.math_values+=4;
            const float4 r=turn3(rows,v);
            for(unsigned lane=0;lane<4;++lane) {
                float expected=(original[0][lane]*v[0]+original[1][lane]*v[1])+original[2][lane]*v[2];
                if(!ck(r[lane]==expected)){free(rows);return false;}
                ++duke_vector_alignment_receipt.math_values;
            }
            put3(dst+point*3,r);
            if(!ck(dst[point*3]==r[0]&&dst[point*3+1]==r[1]&&dst[point*3+2]==r[2])){free(rows);return false;}
            duke_vector_alignment_receipt.math_values+=3;
        }
        for(unsigned i=0;i<32;++i) {
            bool inside=i>=4+residue&&i<16+residue;
            if(!inside) {
                if(!ck(packed[i]==guard&&result[i]==guard)){free(rows);return false;}
                duke_vector_alignment_receipt.guards+=2;
            }
        }

        // Actual shared byte-vector color arithmetic through memcpy bridges
        // exactly as packed renderer streams do, rather than alignment casts.
        unsigned off=16+residue*4;
        for(unsigned seed=0;seed<16;++seed) {
            memset(ca,0x5a,sizeof(ca));memset(cb,0x6b,sizeof(cb));memset(co,0x7c,sizeof(co));
            for(unsigned lane=0;lane<16;++lane) {
                ca[off+lane]=(unsigned char)(seed*17+lane*13);
                cb[off+lane]=(unsigned char)(seed*7+lane*29);
            }
            byte16 a,b;memcpy(&a,ca+off,sizeof(a));memcpy(&b,cb+off,sizeof(b));
            byte16 out=add_colors(a,b);memcpy(co+off,&out,sizeof(out));
            for(unsigned lane=0;lane<16;++lane) {
                unsigned sum=(unsigned)ca[off+lane]+cb[off+lane];
                if(!ck(co[off+lane]==(sum>255?255:sum))){free(rows);return false;}
                ++duke_vector_alignment_receipt.color_values;
            }
            out=scale_colors(a,b);memcpy(co+off,&out,sizeof(out));
            for(unsigned lane=0;lane<16;++lane) {
                unsigned product=(unsigned)ca[off+lane]*cb[off+lane];
                if(!ck(co[off+lane]==(product>>8))){free(rows);return false;}
                ++duke_vector_alignment_receipt.color_values;
            }
            for(unsigned i=0;i<64;++i)if(i<off||i>=off+16) {
                if(!ck(ca[i]==0x5a&&cb[i]==0x6b&&co[i]==0x7c)){free(rows);return false;}
                duke_vector_alignment_receipt.guards+=3;
            }
            ++duke_vector_alignment_receipt.packed_cases;
        }
    }
    const float4 square={0,1,4,16},sqrt_expected={0,1,2,4};
    const float4 r=roots(square);
    for(unsigned i=0;i<4;++i) {
        if(!ck(r[i]==sqrt_expected[i])){free(rows);return false;}
        ++duke_vector_alignment_receipt.math_values;
    }
    free(rows);
    return ck(duke_vector_alignment_receipt.residue_mask==15);
}
int main() {
    bool pass=run();
    duke_vector_alignment_receipt.status=pass?1:2;
    __atomic_store_n(&duke_vector_alignment_receipt.sequence,2,__ATOMIC_RELEASE);
    printf("%s shared vector alignment: %u checks, residue mask %u, math %u, color %u, guards %u, packed cases %u\n",
        pass?"PASS":"HOLD",duke_vector_alignment_receipt.checks,
        duke_vector_alignment_receipt.residue_mask,duke_vector_alignment_receipt.math_values,
        duke_vector_alignment_receipt.color_values,duke_vector_alignment_receipt.guards,
        duke_vector_alignment_receipt.packed_cases);
#if defined(DUKEMP_VECTOR_NATIVE)
    for(;;)Sleep(1000);
#endif
    return pass?0:1;
}
