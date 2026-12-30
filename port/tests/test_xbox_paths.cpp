// Synthetic ordinary path policy; no game data or guest.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../platform/xbox_paths.h"
using namespace duke_xbox;
int main()
{
    char d[path_cap], h[path_cap], r[path_cap], p[path_cap];
    assert(absolute_path("d:/duke-data", d) && !strcmp(d, "D:\\duke-data"));
    assert(absolute_path("E:\\UDATA\\dukemp", h) && !strcmp(h, "E:\\UDATA\\dukemp"));
    assert(disjoint(d, h));
    assert(absolute_path("D:", p) && !strcmp(p, "D:\\"));
    assert(absolute_path("D:/a/./b/../c", p) && !strcmp(p, "D:\\a\\c"));
    assert(!absolute_path("D:relative", p));
    assert(!absolute_path("D:/../escape", p));
    assert(!absolute_path("\\Device\\Harddisk", p));
    assert(relative_path("sys//./LOADERS", r) && !strcmp(r, "sys\\LOADERS"));
    assert(relative_path("duke/a/../b", r) && !strcmp(r, "duke\\b"));
    assert(!relative_path("../escape", r));
    assert(!relative_path("x/../../escape", r));
    assert(!relative_path("D:/absolute", r));
    assert(!relative_path("/rooted", r));
    assert(!relative_path("bad:name", r));
    assert(!relative_path("bad*name", r));
    assert(relative_path(".", r) && !*r);
    assert(join(d, "sys\\sys.ini", p) && !strcmp(p, "D:\\duke-data\\sys\\sys.ini"));
    assert(within(d, p));
    assert(within(d, "d:\\DUKE-DATA"));
    assert(!within(d, "D:\\duke-data-other"));
    assert(!disjoint(d, "d:\\duke-data\\save"));
    assert(!disjoint("D:\\", d));
    assert(join("D:\\", "x", p) && !strcmp(p, "D:\\x"));
    assert(path_cmp("Sys", "sys") == 0);
    assert(path_cmp("a", "B") < 0);
    char big[path_cap + 8];
    memset(big, 'x', sizeof big); big[sizeof big - 1] = 0;
    assert(!relative_path(big, r));
    assert(!join(d, big, p));
    puts("PASS Xbox path policy: explicit disjoint roots, normalization, containment, bounds");
}
