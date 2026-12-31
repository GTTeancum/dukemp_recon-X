// qsort as in Microsoft's C library, for the engine. Which of two equal elements comes first is up to the library, and the engine depends on it: what a bullet
// hits is sorted by whole units of the squared distance, so two things at nearly the same place are equal. Microsoft's exchanges two equal elements; others
// leave them. tests/sort.cpp compares this one with the original's library, msvcrt.dll.
#include <stddef.h>

typedef int compare_t(const void *, const void *);

static void exchange(char *a, char *b, size_t size)
{
	if (a == b)
		return;
#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_QSORT_FIXED_SWAP) && DUKEMP_XBOX_QSORT_FIXED_SWAP
    if (size == 4) {
        char temp[4];
        __builtin_memcpy(temp,a,4);
        __builtin_memcpy(a,b,4);
        __builtin_memcpy(b,temp,4);
        return;
    }
#endif
	for (; size; size--) {
		char c = *a;
		*a++ = *b;
		*b++ = c;
	}
}

// Up to 8 elements: the greatest one goes to the end, then the same with the rest.
static void sort_few(char *low, char *high, size_t size, compare_t *compare)
{
	for (; high > low; high -= size) {
		char *greatest = low;
		for (char *p = low + size; p <= high; p += size)
			if (compare(p, greatest) > 0)
				greatest = p;
		exchange(greatest, high, size);
	}
}

void port_qsort(void *base, size_t count, size_t size, compare_t *compare)
{
	if (count < 2 || !size)
		return;
	char *low = (char *)base, *high = low + (count - 1) * size;
	struct { char *low, *high; } later[8 * sizeof(size_t)];  // the longer part waits, so there are at most as many as a size has bits
	int waiting = 0;
	for (;;) {
		size_t n = (high - low) / size + 1;
		if (n <= 8) {
			sort_few(low, high, size, compare);
		} else {
			char *middle = low + n / 2 * size;  // the one in the middle of these three divides the rest
			if (compare(low, middle) > 0)
				exchange(low, middle, size);
			if (compare(low, high) > 0)
				exchange(low, high, size);
			if (compare(middle, high) > 0)
				exchange(middle, high, size);
			char *up = low, *down = high;
			for (;;) {
				if (middle > up)
					do up += size; while (up < middle && compare(up, middle) <= 0);
				if (middle <= up)
					do up += size; while (up <= high && compare(up, middle) <= 0);
				do down -= size; while (down > middle && compare(down, middle) > 0);
				if (down < up)
					break;
				exchange(up, down, size);
				if (middle == down)
					middle = up;
			}
			down += size;  // those equal to the middle one stay out of both parts
			if (middle < down)
				do down -= size; while (down > middle && compare(down, middle) == 0);
			if (middle >= down)
				do down -= size; while (down > low && compare(down, middle) == 0);
			bool first = low < down, second = up < high;
			if (first && second) {
				bool longer = down - low >= high - up;
				later[waiting].low = longer ? low : up;
				later[waiting++].high = longer ? down : high;
				(longer ? low : high) = longer ? up : down;
				continue;
			}
			if (first || second) {
				(first ? high : low) = first ? down : up;
				continue;
			}
		}
		if (!waiting--)
			return;
		low = later[waiting].low;
		high = later[waiting].high;
	}
}
