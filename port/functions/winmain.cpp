// unit: src/prism3d/winmain.cpp
// replaces: int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
// Port: the same steps in the same order. Left out: the crash log, the change of folder (port/platform/sdl_main.cpp), the path for DLLs, the start of WinSock.
#ifdef DUKEMP_XBOX
extern "C" void port_xbox_startup_mark(unsigned,unsigned);
#define PORT_BOOT_MARK(s,d) port_xbox_startup_mark((s),(unsigned)(d))
static bool port_boot_bool(unsigned s,bool v){PORT_BOOT_MARK(s,v?1:0);return v;}
#define PORT_BOOT_BOOL(s,e) port_boot_bool((s),(e))
#else
#define PORT_BOOT_MARK(s,d) ((void)0)
#define PORT_BOOT_BOOL(s,e) (e)
#endif
#define PORT_BOOT_VOID(s) PORT_BOOT_MARK((s),0xffffffffu)
extern void port_check();

extern "C" int port_main(int argc, char **argv)
{
	int size;
	char line[128];
	char path[1024];

	cdl_init(argc, argv);
	PORT_BOOT_MARK(1,argc);
	PORT_BOOT_BOOL(2,log_open(defaults.log_name, true));
	message_init();
	PORT_BOOT_VOID(3);
	process_mm_init();
	PORT_BOOT_VOID(4);
	p3shared_init(port_open_module(""));
	PORT_BOOT_VOID(5);
	_fmode = _O_BINARY;
	parse_options();
	PORT_BOOT_VOID(6);
	if (!cvar_get("GAME")) {
		if (read_ini(game_var.def_text) == "") {
			PORT_BOOT_MARK(7,0);
			error("cannot find prism3d.ini");
			_exit(-1);
		}
		PORT_BOOT_MARK(7,1);
		cvar_register_variable(&game_var, false);
	} else {PORT_BOOT_MARK(7,2);}
	PORT_BOOT_BOOL(8,core_check_system());
	PORT_BOOT_BOOL(9,core_register_window_class());
	message("<cor> starting %s...", game_var.def_text);
	vfs_init();
	PORT_BOOT_VOID(10);
	cmd_init();
	PORT_BOOT_VOID(11);
	inp_init_impulses();
	PORT_BOOT_VOID(12);
	inp_init();
	PORT_BOOT_VOID(13);
	rend_init();
	PORT_BOOT_VOID(14);
	net_init();
	PORT_BOOT_VOID(15);
	core_register_commands();
	PORT_BOOT_VOID(16);

	v_snprintf(path, sizeof(path), "%s/init.cfg", game_var.def_text);
	char *text = (char *)v_readfile(path, &size);
	PORT_BOOT_MARK(17,text?size:0xffffffffu);
	if (!text) {
		error("failed to read ini-file");
		return 1;
	}
	cmd_execute_block(text, size);
	PORT_BOOT_VOID(18);
	v_freefile(text);
	parse_late_options();
	PORT_BOOT_VOID(19);

	core = new core_t(0);
	PORT_BOOT_MARK(20,core?1:0);
	process_add(core, (unsigned int)-1, 0, 0);
	PORT_BOOT_VOID(21);
	sys_init(core);
	PORT_BOOT_VOID(22);
	verbose("<cor> detecting system capabilities");
	rgb_init();
	snd_init();
	PORT_BOOT_VOID(23);
	build_fast_sqrt();
	pml_init();
	rend_cache_init();
	rend_clear_stack();
	rend_reset_camera();
	process_set_game(game_var.def_text);
	process_init();
	PORT_BOOT_VOID(24);
	subsys = new subsys_t;
	process_add(subsys, 0, 0, 0);
	process_add(subsys, (unsigned int)-2, 1, 0);
	script_init();
	PORT_BOOT_VOID(25);
	spawn_mgr = new spawner_t;
	process_add(spawn_mgr, 1, 0, 0);
	script_link_dlls("sys", true);
	PORT_BOOT_VOID(26);
	ui_mgr = new ui_mgr_t;
	process_add(ui_mgr, (unsigned int)-3, 0, 0);
	v_snprintf(path, sizeof(path), "%s/sys", game_var.def_text);
	script_link_dlls(path, !edit_ui);
	PORT_BOOT_VOID(27);
	if (edit_ui) {
		sys_library("sys/uiedit", true);
		cvar_get("i_grabpointer")->set("0");
	}
	dlguard_proc_t *client = (dlguard_proc_t *)sys_library("sys/client", true);
	PORT_BOOT_MARK(28,client?1:0);
	if (client)
		client_if_init(client->dll_handle);
	verbose("<cor> prismtools init");
	con_init();
	PORT_BOOT_VOID(29);
	if (cdl_param("-map", 1)) {
		if (cdl_argc() == 2) {
			v_snprintf(line, sizeof(line), "map %s", cdl_argv(1));
			cmd_add(line);
		} else if (cdl_argc() == 3) {
			v_snprintf(line, sizeof(line), "map %s %s", cdl_argv(1), cdl_argv(2));
			cmd_add(line);
		}
	}
	if (cdl_param("-portcheck", 1) > 0) {  // port: ends here, without a window; port/tests
		port_check();
		process_delete_all();
	} else if (PORT_BOOT_BOOL(30,hw_open()))
		verbose("<cor> running processes");
	else {
		error("*****************************************");
		error("can't initialize gfx subsystem... exiting");
		error("*****************************************");
		process_delete_all();
	}
	process_run();
	PORT_BOOT_VOID(31);
	hw_stop_input();
	hw_close();
	script_delete_db();
	net_shutdown();
	sys_shutdown();
	pml_shutdown();
	rend_cache_shutdown();
	rend_shutdown();
	rend_empty();
	vfs_unmount_all();
	vfs_shutdown();
	core_window_shutdown();
	message_shutdown();
	p3shared_shutdown();
	rend_empty();
	cvar_free_shadows();
	log_close();
	PORT_BOOT_VOID(32);
	return 0;
}

#undef PORT_BOOT_VOID
#undef PORT_BOOT_BOOL
#undef PORT_BOOT_MARK
