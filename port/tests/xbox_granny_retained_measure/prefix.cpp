// Synthetic numeric observer helper test, not game receipt or actual list.
#define DUKEMP_XBOX 1
#define DUKEMP_XBOX_GRANNY_TEXTURE_THIRD_MEASURE 1
#define DUKEMP_XBOX_GRANNY_CONTROL_COUNTS_MEASURE 1
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
struct texture { unsigned char shape[108]; };
template<class T> struct counted { unsigned char shape[12]; };
template<class T> struct owner_node { unsigned char shape[12]; };
template<class T> struct collection{
 struct element{};
 int pending,expired;
 int GetCount(){return pending;}
 int GetUnusedCount(){return expired;}
};
static unsigned checks;
static void ck(bool ok){++checks;if(!ok){fprintf(stderr,"HOLD synthetic observer %u\n",checks);abort();}}
