// Passive source hash-table allocation and empty-owner accounting.
#ifndef DUKEMP_XBOX_HASH_TABLE_MEASURE_H
#define DUKEMP_XBOX_HASH_TABLE_MEASURE_H
#include <stdint.h>
struct hash_measure_snapshot {
    const void *owner;
    void *base;
    int level;
    uint32_t kind,keys,values,requested,usable,valid;
};
extern "C" {
void duke_hash_measure_capture(hash_measure_snapshot*,const void*,void*,int,int,int,unsigned);
void duke_hash_measure_grow(const hash_measure_snapshot*,const hash_measure_snapshot*);
void duke_hash_measure_dtor_begin(const hash_measure_snapshot*);
void duke_hash_measure_dtor_end(const hash_measure_snapshot*,void*,int,int);
void duke_hash_measure_empty(const hash_measure_snapshot*,void*,int,int,int,unsigned);
void duke_hash_measure_reuse(const hash_measure_snapshot*,void*,int,int,int);
}
#endif
