#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include "xbox_memory.h"
static unsigned long long checks;
static void ck(bool yes){++checks;if(!yes){printf("HOLD %llu\n",checks);abort();}}
