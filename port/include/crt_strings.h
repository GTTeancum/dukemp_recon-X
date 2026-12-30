// Shared ordinary VC-compatible string helpers from crt_posix.h.
#ifndef PORT_CRT_STRINGS_H
#define PORT_CRT_STRINGS_H
#include <string.h>

inline char *port_strlwr(char *s) { for (char *p = s; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32; return s; }
inline char *port_strupr(char *s) { for (char *p = s; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32; return s; }
inline char *port_strrev(char *s) { size_t n = strlen(s); for (size_t i = 0; i < n / 2; i++) { char c = s[i]; s[i] = s[n - 1 - i]; s[n - 1 - i] = c; } return s; }
inline char *port_itoa(int value, char *d, int base)
{
	char t[40];
	int n = 0, i = 0;
	unsigned int v = base == 10 && value < 0 ? 0u - (unsigned int)value : (unsigned int)value;
	do t[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[v % base]; while (v /= base);
	if (base == 10 && value < 0) t[n++] = '-';
	while (n) d[i++] = t[--n];
	d[i] = 0;
	return d;
}
#endif
