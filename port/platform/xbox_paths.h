// OG Xbox ordinary path policy. Native WinAPI owner is xbox_files.cpp.
// Keep all paths within explicitly chosen data/home roots; do not rely on chdir.
#ifndef DUKEMP_XBOX_PATHS_H
#define DUKEMP_XBOX_PATHS_H
#include <stddef.h>
#include <string.h>

namespace duke_xbox {
enum { path_cap = 260 }; // NXDK MAX_PATH, including the terminating NUL
inline bool slash(char c) { return c == '/' || c == '\\'; }
inline char fold(char c) { return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c; }
inline bool drive(char c) { c = fold(c); return c >= 'a' && c <= 'z'; }
inline int path_cmp(const char *a, const char *b)
{
    while (*a && *b && fold(*a) == fold(*b)) { ++a; ++b; }
    return (unsigned char)fold(*a) - (unsigned char)fold(*b);
}
inline bool drive_path(const char *s) { return s && drive(s[0]) && s[1] == ':'; }
inline bool bad_component_char(unsigned char c)
{
    return c < 32 || c == 127 || c == ':' || c == '*' || c == '?' ||
           c == '"' || c == '<' || c == '>' || c == '|';
}

// Normalize relative components using backslashes. Dot/parent components are
// permitted only while still inside the selected root; do not accept drive,
// device or rooted paths here. No truncation.
inline bool relative_path(const char *in, char out[path_cap])
{
    if (!in || slash(*in) || drive_path(in)) return false;
    size_t used = 0;
    out[0] = 0;
    while (*in) {
        while (slash(*in)) ++in;
        if (!*in) break;
        const char *start = in;
        while (*in && !slash(*in)) {
            if (bad_component_char((unsigned char)*in)) return false;
            ++in;
        }
        size_t n = (size_t)(in - start);
        if (n == 1 && start[0] == '.') continue;
        if (n == 2 && start[0] == '.' && start[1] == '.') {
            if (!used) return false;
            while (used && out[used - 1] != '\\') --used;
            if (used) --used;
            out[used] = 0;
            continue;
        }
        size_t sep = used ? 1 : 0;
        if (n >= path_cap || used + sep + n >= path_cap) return false;
        if (sep) out[used++] = '\\';
        memcpy(out + used, start, n);
        used += n;
        out[used] = 0;
    }
    return true;
}

inline bool absolute_path(const char *in, char out[path_cap])
{
    if (!drive_path(in) || (in[2] && !slash(in[2]))) return false;
    char rel[path_cap];
    const char *tail = in + 2;
    while (slash(*tail)) ++tail;
    if (!relative_path(tail, rel)) return false;
    size_t n = strlen(rel);
    if (n + 3 >= path_cap) return false;
    out[0] = char(fold(in[0]) - ('a' - 'A'));
    out[1] = ':';
    out[2] = '\\';
    memcpy(out + 3, rel, n + 1);
    return true;
}

inline bool within(const char *root, const char *path)
{
    if (!root || !*root || !path) return false;
    size_t n = strlen(root);
    for (size_t i = 0; i < n; ++i)
        if (!path[i] || fold(root[i]) != fold(path[i])) return false;
    return root[n - 1] == '\\' || !path[n] || path[n] == '\\';
}
inline bool disjoint(const char *a, const char *b)
{
    return !within(a, b) && !within(b, a);
}
inline bool join(const char *root, const char *rel, char out[path_cap])
{
    size_t a = strlen(root), b = strlen(rel);
    if (!a) return false;
    size_t sep = b && root[a - 1] != '\\' ? 1 : 0;
    if (a >= path_cap || b >= path_cap || a + sep + b >= path_cap) return false;
    memcpy(out, root, a);
    if (sep) out[a++] = '\\';
    memcpy(out + a, rel, b + 1);
    return true;
}
}
#endif
