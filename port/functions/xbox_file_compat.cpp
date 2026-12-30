// unit: src/p3shared/file.cpp
// replaces: void v_remove(const char *name)
// Xbox: native current directory is fixed; route deletes only to home.
void v_remove(const char *name)
{
#if defined(DUKEMP_XBOX)
    port_xbox_unlink(name);
#else
    remove(name);
#endif
}

// unit: src/p3shared/file.cpp
// replaces: unsigned int v_filesize(FILE *f)
// Xbox PDCLib FILE is not the separate native CRT fd table; preserve position.
unsigned int v_filesize(FILE *f)
{
#if defined(DUKEMP_XBOX)
    if (!f) return (unsigned int)-1;
    long before = ftell(f);
    if (before < 0 || fseek(f, 0, SEEK_END)) return (unsigned int)-1;
    long size = ftell(f);
    if (fseek(f, before, SEEK_SET) || size < 0) return (unsigned int)-1;
    return (unsigned int)size;
#else
    return filelength(fileno(f));
#endif
}

// unit: src/duke_base/game_module.cpp
// replaces: int rename_file(const char *from, const char *to)
// Xbox: do not rename anything in the immutable data root.
int rename_file(const char *from, const char *to)
{
#if defined(DUKEMP_XBOX)
    return port_xbox_rename(from, to);
#else
    return rename(from, to);
#endif
}

// unit: src/p3shared/file.cpp
// replaces: bool v_rmdir(const char *path)
// Xbox: remove only an explicitly home-owned empty directory.
bool v_rmdir(const char *path)
{
#if defined(DUKEMP_XBOX)
    return port_xbox_rmdir(path) != 0;
#else
    return rmdir(path) != 0;
#endif
}
