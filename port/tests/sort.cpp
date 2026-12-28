// port_qsort (platform/sort.cpp) gives the order of qsort in Microsoft's library, also for equal elements and for a comparison that contradicts itself. Only on Windows.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void port_qsort(void *, size_t, size_t, int (*)(const void *, const void *));

struct item { float key; int number, more; };
static int whole(const void *a, const void *b) { return (int)(((const item *)a)->key - ((const item *)b)->key); }  // like compare_hits
static unsigned int seed = 1;
static int draw() { seed = seed * 214013 + 2531011; return seed >> 16 & 0x7fff; }

int main()
{
	static item a[700], b[700];
	int bad = 0, moved = 0;
	for (int round = 0; round < 40000; round++) {
		int n = round % 3 ? draw() % 14 : draw() % 700;
		float range = round % 5 ? 4.0f : 300.0f;
		for (int i = 0; i < n; i++) {
			a[i].key = draw() / 32768.0f * range;
			a[i].number = a[i].more = i;
		}
		memcpy(b, a, sizeof(a));
		qsort(a, n, sizeof(item), whole);
		port_qsort(b, n, sizeof(item), whole);
		bad += memcmp(a, b, n * sizeof(item)) != 0;
		for (int i = 1; i < n; i++)
			moved += a[i].number < a[i - 1].number && (int)(a[i].key - a[i - 1].key) == 0;
	}
	printf("%d of 40000 differ, equal elements exchanged %s\n", bad, moved ? "yes" : "no");
	return bad || !moved;
}
