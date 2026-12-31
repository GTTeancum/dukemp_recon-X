#include "xbox_save_sha256_selftest.h"
#include <stdio.h>
int main(){unsigned n=0; bool ok=port_save_sha256_selftest(n); printf("%u %d\n",n,ok); return !ok;}
