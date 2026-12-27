// unit: src/prism3d/vfs_os.cpp
// replaces: static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order)
// Port: the names come from port_list instead of FindFirstFile; the body of the loop is that of the original.
struct os_scan_t {
	char *path;
	int left;
	vfs_inode *dir;
	vfs_mount *m;
	int order;
	int base;
};

static void os_scan_entry(void *user, const char *name)
{
	os_scan_t *s = (os_scan_t *)user;
	char *path = s->path;
	int left = s->left, base = s->base;
	vfs_inode *dir = s->dir;
	vfs_mount *m = s->m;
	struct _stat st;
	vfs_dirent *e, *up;
	int length = strlen(name);

	if (v_snprintf(path + base, left, "%s", name) >= left)
		return;
	if (_stat(path, &st) < 0)
		return;
	if (VFS_IS_DIR(st.st_mode)) {
		if (left < 2)
			return;
		strcpy(path + base + length, "/");
		e = vfs_find_dir(dir, name, length);
		if (VFS_IS_ERR(e)) {
			e = vfs_new_dirent(name, length);
			if (VFS_IS_ERR(e))
				return;
			e->inode = vfs_new_dir();
			if (VFS_IS_ERR(e->inode)) {
				vfs_free_dirent(e);
				return;
			}
			e->order = s->order;
			vfs_add_dirent(dir, e);
			e->inode->parent = dir;
			up = vfs_new_dirent("..", 2);
			up->order = 0xffff;
			up->inode = dir;
			dir->refs++;
			vfs_add_dirent(e->inode, up);
		}
		vfs_mount_add(m, e->inode);
		os_scan(path, left - length - 1, e->inode, m, s->order);
	} else {
		e = vfs_new_dirent(name, length);
		if (VFS_IS_ERR(e))
			return;
		e->inode = vfs_new_os_inode(path + strlen(m->name));
		if (VFS_IS_ERR(e->inode)) {
			vfs_free_dirent(e);
			return;
		}
		e->inode->mode = _S_IFREG;
		e->order = s->order;
		vfs_mount_add(m, e->inode);
		vfs_add_dirent(dir, e);
	}
}

static int os_scan(char *path, int left, vfs_inode *dir, vfs_mount *m, int order)
{
	os_scan_t s = { path, left, dir, m, order, (int)strlen(path) };
	char folder[512];

	strcpy(folder, path);
	return port_list(folder, os_scan_entry, &s) ? 0 : -ENOENT;
}
// unit: src/prism3d/vfs_os.cpp
// replaces: static long os_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
// Port: the state of a level is stored in tens of thousands of writes of a few bytes, and each is a call of the system: a small device stood still for a third of a second at
// each save. While the state is stored (port_store_begin, port_store_end) they are collected.
static struct {
	bool open;
	int fd;
	unsigned int used;
	char data[1 << 16];
} store;

static long store_flush()
{
	unsigned int done = 0, used = store.used;
	store.used = 0;
	while (done < used) {
		long r = _write(store.fd, store.data + done, used - done);
		if (r <= 0) {
			error("<vfs_os> cannot write: %s", strerror(errno));
			return -errno;
		}
		done += r;
	}
	return 0;
}

void port_store_begin() { store.open = true; }

void port_store_end()
{
	store_flush();
	store.open = false;
}

static long os_write(vfs_file *f, const void *buf, unsigned int size, long *pos)
{
	long r;

	if (store.used && (store.fd != f->fd || store.used + size > sizeof(store.data)) && (r = store_flush()) < 0)
		return r;
	if (store.open && size < sizeof(store.data)) {
		memcpy(store.data + store.used, buf, size);
		store.fd = f->fd;
		store.used += size;
		r = size;
	} else
		r = _write(f->fd, buf, size);
	*pos += r;
	return r;
}
