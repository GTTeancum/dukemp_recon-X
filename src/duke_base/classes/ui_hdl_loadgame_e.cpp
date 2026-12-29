// Names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/ui_hdl_loadgame_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_render.h"
#include "plugins/p3_inl.h"

// Identifiers of the buttons in the first of the four lines; names ours.
const unsigned int LOAD_BUTTON = 200;
const unsigned int DELETE_BUTTON = 500;

// One saved game of the list; names ours.
struct saved_game_t {	// size 0x64
	char name[64];
	struct _stat info;	// 0x40
};

// The newest game comes first.
int compare_saves(const void *a, const void *b)
{
	const saved_game_t *file1 = (const saved_game_t *)a;
	const saved_game_t *file2 = (const saved_game_t *)b;

	if (file1->info.st_mtime < file2->info.st_mtime) {
		return 1;
	}
	return file1->info.st_mtime > file2->info.st_mtime ? -1 : 0;
}

ui_hdl_loadgame_e::ui_hdl_loadgame_e()
{
	first = 0;
	count = 0;
	games = 0;
}

ui_hdl_loadgame_e::~ui_hdl_loadgame_e()
{
}

void ui_hdl_loadgame_e::handler()
{
	ui_handler_default_e::handler();
	update_save_pictures(false);
}

bool ui_hdl_loadgame_e::handle_view_id_message(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_id_message(id, message, data, extra);
	if (message == 5) {
		if (id == 3) {
			first = __max(0, __min(count, first - 4));
			update_arrows();
			update_games();
			update_save_pictures(true);
		} else if (id == 4) {
			first = __max(0, __min(count, first + 4));
			update_arrows();
			update_games();
			update_save_pictures(true);
		} else if (id >= LOAD_BUTTON && id <= LOAD_BUTTON + 4) {
			int index = get_selected();
			if (index > -1) {
				game_module->selected_save_name = games[index].name;
				if (game_module->is_replay_selection) {
					cmd_execute("ui s menu_episode:screen:ui_hdl_episode ui/scripts/scr_episode.sc");
				} else {
					load_selected();
				}
			}
		} else if (id >= DELETE_BUTTON && id <= DELETE_BUTTON + 4) {
			int index = get_selected();
			if (index > -1) {
				game_module->game->delete_name = games[index].name;
				cmd_execute("ui s:m delete:dialog:ui_hdl_delete_game ui/scripts/scr_delete.sc");
			}
		}
	}
	return false;
}

bool ui_hdl_loadgame_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	int step = 0;

	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (view == window && message == 10) {
		unsigned short key = *(unsigned short *)data;
		if (key == 0xcb) {
			step = -1;
		} else if (key == 0xcd) {
			step = 1;
		}
	}
	for (int i = 0; i < 4; i++) {
		if (step == 1) {
			ui_view_e *button = window->find_view_by_id(i + 200);
			if (button && window->selected_view == button) {
				button = window->find_view_by_id(i + 500);
				if (button) {
					window->set_focus(button);
					return false;
				}
			}
		} else if (step == -1) {
			ui_view_e *button = window->find_view_by_id(i + 500);
			if (button && window->selected_view == button) {
				button = window->find_view_by_id(i + 200);
				if (button) {
					window->set_focus(button);
					return false;
				}
			}
		}
	}
	return false;
}

void ui_hdl_loadgame_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	refresh_load_menu();
}

void ui_hdl_loadgame_e::refresh_load_menu()
{
	for (int i = 0; i < 4; i++) {
		ui_button_e *button = (ui_button_e *)window->find_view_by_id(i + 200);
		if (button) {
			button->set_pushed(false);
		}
		button = (ui_button_e *)window->find_view_by_id(i + 500);
		if (button) {
			button->set_pushed(false);
		}
	}
	ui_text_e *title = (ui_text_e *)window->find_view_by_id(5);
	if (title) {
		if (game_module->is_replay_selection) {
			title->text = "<FONT FACE=main_buttons.font XSCALE=0.6 YSCALE=0.6><CENTER>@@i_replay@@</CENTER></FONT>";
		} else {
			title->text = "<FONT FACE=main_buttons.font XSCALE=0.6 YSCALE=0.6><CENTER>@@i_continue@@</CENTER></FONT>";
		}
		title->on_view_changed(1);
	}
	read_games();
	update_arrows();
	update_games();
}

void ui_hdl_loadgame_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
	clear_saved_games();
}

void ui_hdl_loadgame_e::read_games()
{
	char names[5120];
	int total;

	clear_saved_games();
	total = 0;
	memset(names, 0, sizeof(names));
	void *dir = vfs_open("save", 0, 0x1b6);
	if (dir) {
		int size = vfs_read(dir, names, sizeof(names) - 1);
		if (size > 0) {
			const char *s;
			int length;
			s = names;
			do {
				length = strlen(s);
				bool is_save = length >= 4 && !stricmp(s + length - 4, ".sav");
				if (is_save) {
					total++;
				}
				s += length + 1;
			} while (s - names < size);
			s = names;
			games = (game_state_t *)mem_sys_alloc(total * sizeof(game_state_t));
			saved_game_t *files = (saved_game_t *)mem_sys_alloc(total * sizeof(saved_game_t));
			int n = 0;
			for (; s - names < size; s += length + 1) {
				length = strlen(s);
				bool is_save = length >= 4 && !stricmp(s + length - 4, ".sav");
				if (is_save) {
					char path[256];
					memset(&files[n], 0, sizeof(saved_game_t));
					v_strncpy(files[n].name, s, strlen(s) - 4);
					sprintf(path, "save/%s", s);
					vfs_stat(path, &files[n].info);
					n++;
				}
			}
			count = n;
			qsort(files, n, sizeof(saved_game_t), compare_saves);
			for (int i = 0; i < count; i++) {
				memset(&games[i], 0, sizeof(game_state_t));
				strcpy(games[i].name, files[i].name);
				games[i].picture[0] = 0;
				games[i].load(0);
				memset(games[i].name, 0, sizeof(games[i].name));
				strcpy(games[i].name, files[i].name);
			}
			mem_sys_free(files);
			count = n;
		}
		vfs_close(dir);
	}
}

void ui_hdl_loadgame_e::clear_saved_games()
{
	first = 0;
	count = 0;
	if (games) {
		mem_sys_free(games);
	}
	games = 0;
}

static inline void reload_shader(const char *name)
{
	c_item_t *item = mm_precache(name);
	shader_t *shader = (shader_t *)ci_get_mem_fix(item);
	if (shader) {
		for (int i = 0; i < shader->resource_count; i++) {
			if (shader->resource_table[i]) {
				if (shader->resource_table[i]->flags & CI_MEM) {
					shader->resource_table[i]->ci_ops->free(shader->resource_table[i]);
				}
				if (shader->resource_table[i]->flags & CI_HW) {
					shader->resource_table[i]->ci_ops->hw_free(shader->resource_table[i]);
				}
			}
		}
		ci_unfix(item);
		ci_dec_refs(item);
	}
}

void ui_hdl_loadgame_e::update_games()
{
	for (int i = 0; i < 4; i++) {
		char str[1024];
		if (first + i < count) {
			int episode, part;
			ui_view_e *view;
			ui_text_e *text;
			char name[256], episode_text[256], part_text[256], powers[256];
			char awards[256];

			games[first + i].get_next_part(&episode, &part, -1, -1);
			view = window->find_view_by_id(i + 200);
			if (view) {
				view->set_active(true);
			}
			view = window->find_view_by_id(i + 500);
			if (view) {
				view->set_visible(true);
			}
			view = window->find_view_by_id(i + 600);
			if (view) {
				view->set_visible(true);
			}
			view = window->find_view_by_id(i + 700);
			if (view) {
				view->set_visible(true);
			}
			view = window->find_view_by_id(i + 800);
			if (view) {
				view->set_visible(true);
			}
			text = (ui_text_e *)window->find_view_by_id(i + 300);
			if (text) {
				text->set_visible(true);
				strcpy(name, games[first + i].name);
				strupr(name);
				strcat(name, "<br>");
				if (games[first + i].is_finished(games[first + i].difficulty)) {
					sprintf(episode_text, "@@i_complete@@<br>");
				} else {
					sprintf(episode_text, "@@i_episode@@ %d<br>", episode + 1);
				}
				const int &difficulty = games[first + i].difficulty;
				if (games[first + i].finished[difficulty][0][0]) {
					sprintf(str, "<FONT FACE=smallhud.font XSCALE=0.625 YSCALE=0.625><COLOR VALUE=%08X>%s%s<COLOR VALUE=%08X>%s%s%s%s</FONT>", 0xffffcc99, name, episode_text, 0xff5eb6e0, "@@i_time@@:<br>", "@@i_kills@@:<br>", "@@i_secrets@@:<br>", "@@i_nukes@@:<br>");
				} else {
					sprintf(str, "<FONT FACE=smallhud.font XSCALE=0.625 YSCALE=0.625><COLOR VALUE=%08X>%s%s</FONT>", 0xffffcc99, name, episode_text);
				}
				text->text = str;
				text->on_view_changed(1);
			}
			text = (ui_text_e *)window->find_view_by_id(i + 400);
			if (text) {
				get_powers_text(first + i, powers, sizeof(powers));
				text->set_visible(true);
				if (games[first + i].is_finished(games[first + i].difficulty)) {
					sprintf(part_text, " <br>");
				} else {
					sprintf(part_text, "@@i_part@@ %d<br>", part + 1);
				}
				const int &difficulty = games[first + i].difficulty;
				if (games[first + i].finished[difficulty][0][0]) {
					char lines[8][256];	// four are used; the size follows from the stack frame
					float total, possible;
					int seconds = (int)games[first + i].get_total(RESULT_TIME, difficulty, &possible);
					int hours = seconds / 3600;
					seconds -= hours * 3600;
					int minutes = seconds / 60;
					seconds -= minutes * 60;
					sprintf(lines[0], "%02d:%02d:%02d<br>", hours, minutes, seconds);
					total = games[first + i].get_total(RESULT_KILLS, games[first + i].difficulty, &possible);
					sprintf(lines[1], "%d/%d<br>", (int)total, (int)__max(possible, total));
					total = games[first + i].get_total(RESULT_SECRETS, games[first + i].difficulty, &possible);
					sprintf(lines[2], "%d/%d<br>", (int)total, (int)__max(possible, total));
					total = games[first + i].get_total(RESULT_NUKES, games[first + i].difficulty, &possible);
					sprintf(lines[3], "%d/%d<br>", (int)total, (int)__max(possible, total));
					sprintf(str, "<FONT FACE=smallhud.font XSCALE=0.625 YSCALE=0.625><RIGHT> <br><COLOR VALUE=%08X>%s<COLOR VALUE=%08X>%s%s%s%s</FONT></RIGHT><COLOR VALUE=FFFFFFFF>%s", 0xffffcc99, part_text, 0xff5eb6e0, lines[0], lines[1], lines[2], lines[3], powers);
				} else {
					sprintf(str, "<FONT FACE=smallhud.font XSCALE=0.625 YSCALE=0.625><RIGHT> <br><COLOR VALUE=%08X>%s<COLOR VALUE=%08X><br> <br><CENTER>@@i_no_parts_comp@@<br><COLOR VALUE=FFFFFFFF>%s</CENTER>", 0xffffcc99, part_text, 0xff5eb6e0, powers);
				}
				text->text = str;
				text->on_view_changed(1);
			}
			get_awards_text(first + i, awards, sizeof(awards));
			text = (ui_text_e *)window->find_view_by_id(i + 800);
			if (text) {
				text->text = awards;
				text->on_view_changed(1);
			}
			sprintf(games[first + i].picture, "%s/game%02d.bmp", map_dir, i + 1);
			games[first + i].load(SAVE_PICTURE);
			sprintf(str, "ui/shd_loadgame/game%02d.shd", i + 1);
			reload_shader(str);
		} else {
			ui_view_e *view;
			ui_text_e *text = (ui_text_e *)window->find_view_by_id(i + 300);
			if (text) {
				sprintf(str, "<FONT FACE=smallhud.font XSCALE=0.625 YSCALE=0.625><COLOR VALUE=A0A0A0A0>@@i_empty@@</FONT>");
				text->text = str;
				text->on_view_changed(1);
			}
			view = window->find_view_by_id(i + 400);
			if (view) {
				view->set_visible(false);
			}
			view = window->find_view_by_id(i + 200);
			if (view) {
				view->set_active(false);
			}
			view = window->find_view_by_id(i + 500);
			if (view) {
				view->set_visible(false);
			}
			view = window->find_view_by_id(i + 600);
			if (view) {
				view->set_visible(false);
			}
			view = window->find_view_by_id(i + 100);
			if (view) {
				view->set_visible(false);
			}
			view = window->find_view_by_id(i + 700);
			if (view) {
				view->set_visible(false);
			}
			view = window->find_view_by_id(i + 800);
			if (view) {
				view->set_visible(false);
			}
		}
	}
}

void ui_hdl_loadgame_e::update_save_pictures(bool force)
{
	for (int i = 0; i < 4; i++) {
		if (first + i < count) {
			int episode, part;
			games[first + i].get_next_part(&episode, &part, -1, -1);
			episode++;
			part++;
			int line = i + 1;
			ui_view_e *button = window->find_view_by_id(line + 99 + 100);
			if (button) {
				ui_text_e *image = (ui_text_e *)window->find_view_by_id(line + 99);
				if (image) {
					char str[1024];
					bool found = false;
					void *file = vfs_open(games[first + i].picture, 0, 0x1b6);
					if (file) {
						struct _stat info;
						vfs_fstat(file, &info);
						if (info.st_size > 0) {
							found = true;
						}
						vfs_close(file);
					}
					if (button->is_enabled() && button->is_selected()) {
						if (found) {
							sprintf(str, "<IMG SRC=ui/shd_loadgame/game%02d_sel.shd XSCALE=STRETCH YSCALE=STRETCH>", line);
						} else {
							sprintf(str, "<IMG SRC=ui/shd_loadgame/unknown_sel.shd>");
						}
					} else if (found) {
						sprintf(str, "<IMG SRC=ui/shd_loadgame/game%02d.shd XSCALE=STRETCH YSCALE=STRETCH>", line);
					} else {
						sprintf(str, "<IMG SRC=ui/shd_loadgame/unknown.shd>");
					}
					if (strcmp(image->text.get_text(), str) || force) {
						image->text = str;
						image->on_view_changed(1);
						image->set_visible(true);
					}
				}
			}
		}
	}
}

void ui_hdl_loadgame_e::get_awards_text(int index, char *str, int size)
{
	unsigned int colors[3] = { 0xff00ef28, 0xff12aeff, 0xff1e1dff };
	char text[255];
	char part[256];
	float possible;
	int i;

	memset(text, 0, sizeof(text));
	for (i = 0; i <= 2; i++) {
		if (games[index].is_finished(i)) {
			sprintf(part, "%c", i + 'J');
			strcat(text, part);
		} else if (games[index].difficulty == i || games[index].is_started(i)) {
			sprintf(part, "%c", i + 'M');
			strcat(text, part);
		}
	}
	strcat(text, " <br>");
	for (i = 0; i < 3; i++) {
		char awards[256];
		awards[0] = 0;
		if (games[index].get_total(RESULT_NUKES, i, &possible) >= possible) {
			strcat(awards, "A");
		}
		if (games[index].get_total(RESULT_SECRETS, i, &possible) >= possible) {
			strcat(awards, "C");
		}
		if (games[index].get_total(RESULT_KILLS, i, &possible) >= possible) {
			strcat(awards, "D");
		}
		if (awards[0]) {
			sprintf(part, "<COLOR VALUE=%08X>%s", colors[i], awards);
			strcat(text, part);
		}
		strcat(text, " <br>");
	}
	sprintf(str, "<FONT FACE=awards.font XSCALE=0.8 YSCALE=0.8>%s</FONT>", text);
}

void ui_hdl_loadgame_e::get_powers_text(int index, char *str, int size)
{
	char text[50];

	memset(text, 0, sizeof(text));
	if (games[index].field_1b8 > 0.0f) {
		strcat(text, "E");
	}
	if (games[index].has_mighty_boot > 0.0f) {
		strcat(text, "F");
	}
	if (games[index].has_mighty_duke > 0.0f) {
		strcat(text, "G");
	}
	if (games[index].x3000_unlocked > 0.0f) {
		strcat(text, "H");
	}
	if (games[index].wozma_defeated > 0.0f) {
		strcat(text, "W");
	}
	if (games[index].cheats_used[0] || games[index].cheats_used[1] || games[index].cheats_used[2]) {
		strcat(text, "I");
	}
	sprintf(str, "<FONT FACE=awards.font XSCALE=0.8 YSCALE=0.8>%s</FONT>", text);
}

void ui_hdl_loadgame_e::update_arrows()
{
	ui_view_e *arrow;

	if (count < 5) {
		arrow = window->find_view_by_id(3);
		if (arrow) {
			arrow->set_active(false);
			arrow->set_visible(false);
		}
		arrow = window->find_view_by_id(4);
		if (arrow) {
			arrow->set_active(false);
			arrow->set_visible(false);
		}
		return;
	}
	if (first > 0) {
		arrow = window->find_view_by_id(3);
		if (arrow) {
			arrow->set_active(true);
			arrow->set_visible(true);
		}
	} else {
		arrow = window->find_view_by_id(3);
		if (arrow) {
			arrow->set_active(false);
			arrow->set_visible(false);
		}
	}
	if (first < count - 4) {
		arrow = window->find_view_by_id(4);
		if (arrow) {
			arrow->set_active(true);
			arrow->set_visible(true);
		}
	} else {
		arrow = window->find_view_by_id(4);
		if (arrow) {
			arrow->set_active(false);
			arrow->set_visible(false);
		}
	}
}

void ui_hdl_loadgame_e::load_selected()
{
	int index = get_selected();
	if (index > -1 && index < count) {
		char command[256];
		sprintf(command, "load \"%s\"", games[index].name);
		cmd_execute(command);
	}
}

int ui_hdl_loadgame_e::get_selected()
{
	int line = -1;

	for (int i = 0; i < 4; i++) {
		ui_button_e *button = (ui_button_e *)window->find_view_by_id(i + 200);
		if (button && button->is_pushed()) {
			line = i;
			break;
		}
		button = (ui_button_e *)window->find_view_by_id(i + 500);
		if (button && button->is_pushed()) {
			line = i;
			break;
		}
	}
	if (line != -1) {
		line += first;
	}
	return line;
}
