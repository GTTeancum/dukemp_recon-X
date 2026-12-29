// Names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "game/gen/end_part_e.h"
#include "p3/p3_defs.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_part_end_e::ui_hdl_part_end_e()
{
	end_part = 0;
	last_part = false;
	have_story = false;
	state = 0;
	delay = 0;
	end_time = 0;
	memset(sounds, 0, sizeof(sounds));
	memset(buttons, 0, sizeof(buttons));
}

ui_hdl_part_end_e::~ui_hdl_part_end_e()
{
}

void ui_hdl_part_end_e::on_window_attach()
{
	ui_handler_default_e::on_window_attach();
	sounds[PE_COUNT] = snd_new("sounds/ui/pe_count.ogg", 0, (entity_proc_t *)-1);
	sounds[PE_NOT_ALL] = snd_new("sounds/ui/pe_notall.ogg", 0, (entity_proc_t *)-1);
	sounds[PE_GOT_ALL] = snd_new("sounds/ui/pe_gotall.ogg", 0, (entity_proc_t *)-1);
	sounds[PE_EVERYTHING] = snd_new("sounds/ui/pe_everything.ogg", 0, (entity_proc_t *)-1);
}

void ui_hdl_part_end_e::on_window_detach()
{
	ui_handler_default_e::on_window_detach();
	for (int i = 0; i < 4; i++) {
		if (sounds[i]) {
			snd_delete(sounds[i]);
		}
		sounds[i] = 0;
	}
}

void ui_hdl_part_end_e::set_count_delay(float seconds)
{
	delay = seconds;
}

void ui_hdl_part_end_e::set_player_stats(const player_stats_t *s)
{
	if (s) {
		memcpy(&stats, s, sizeof(stats));
	}
}

void ui_hdl_part_end_e::set_story_text(const char *story)
{
	char str[256];

	if (story && story[0]) {
		have_story = true;
	} else {
		have_story = false;
	}
	if (have_story) {
		ui_text_e *view = (ui_text_e *)window->find_view_by_id(20);
		if (view) {
			sprintf(str, "<COLOR VALUE=%08X><FONT FACE=help.font>%s</FONT>", 0xff5eb6e0, story);
			view->text = str;
			view->on_view_changed(1);
		}
	}
}

int ui_hdl_part_end_e::update_results_count(int episode, int part, def_obj_t *def, int step, int ticks)
{
	int i;
	int order[3] = { RESULT_KILLS, RESULT_SECRETS, RESULT_NUKES };
	int possible = 0;
	int got = 0;
	const char *names[3] = { "@@i_kills@@", "@@i_secrets@@", "@@i_nukes@@" };
	char line[256];
	result_count_t counts[64];
	char text[1024];
	char key[256];
	char str[1024];
	int left;

	counts[RESULT_KILLS].shown = 0;
	counts[RESULT_KILLS].found = stats.kills;
	counts[RESULT_KILLS].total = (float)def->get_int("killcount", part);
	sprintf(key, "extrakills%02d", part);
	counts[RESULT_KILLS].total += def->get_int(key, game_module->get_state()->difficulty);
	counts[RESULT_SECRETS].shown = 0;
	counts[RESULT_SECRETS].found = stats.secrets;
	counts[RESULT_SECRETS].total = (float)def->get_int("secretcount", part);
	counts[RESULT_NUKES].shown = 0;
	counts[RESULT_NUKES].found = stats.nukes;
	counts[RESULT_NUKES].total = (float)def->get_int("nukecount", part);
	counts[RESULT_KILLS].total = __max(counts[RESULT_KILLS].total, counts[RESULT_KILLS].found);
	counts[RESULT_SECRETS].total = __max(counts[RESULT_SECRETS].total, counts[RESULT_SECRETS].found);
	counts[RESULT_NUKES].total = __max(counts[RESULT_NUKES].total, counts[RESULT_NUKES].found);
	if (step == -1) {
		for (i = 0; i < 3; i++) {
			counts[order[i]].shown = counts[order[i]].found;
		}
		left = 0;
	} else {
		for (i = step - 1; i >= 0; i--) {
			counts[order[i]].shown = counts[order[i]].found;
		}
		counts[order[step]].shown = __min((float)ticks, counts[order[step]].found);
		left = (int)(counts[order[step]].found - counts[order[step]].shown);
	}
	ui_text_e *title = (ui_text_e *)window->find_view_by_id(30);
	if (title) {
		text[0] = 0;
		sprintf(line, "<COLOR VALUE=%08X>", 0xffffcc99);
		strcat(text, line);
		strcat(text, def->get_value("title", -1));
		strcat(text, "<BR>");
		sprintf(str, "<FONT FACE=help.font>%s</FONT>", text);
		title->text = str;
		title->on_view_changed(1);
	}
	ui_text_e *results = (ui_text_e *)window->find_view_by_id(40);
	if (results) {
		text[0] = 0;
		sprintf(line, "<COLOR VALUE=%08X>", 0xffffcc99);
		strcat(text, line);
		sprintf(line, "@@i_part@@ %d @@i_complete@@", part + 1);
		strcat(text, line);
		strcat(text, "<BR>");
		sprintf(line, "<COLOR VALUE=%08X>", 0xff5eb6e0);
		strcat(text, line);
		int seconds = (int)stats.time;
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		sprintf(line, "@@i_time@@: <RIGHT>%02d:%02d:%02d</RIGHT>", hours, minutes, seconds);
		strcat(text, line);
		strcat(text, "<BR>");
		for (i = 0; i < 3; i++) {
			if (i > step && step != -1) {
				sprintf(line, "%s : <RIGHT>- / %d</RIGHT>", names[i], (int)counts[order[i]].total);
			} else {
				sprintf(line, "%s : <RIGHT>%d / %d</RIGHT>", names[i], (int)counts[order[i]].shown, (int)counts[order[i]].total);
			}
			strcat(text, line);
			strcat(text, "<BR>");
		}
		sprintf(str, "<FONT FACE=help.font>%s</FONT>", text);
		results->text = str;
		results->on_view_changed(1);
	}
	if (left == 0) {
		if (step == -1) {
			step = 2;
		}
		bool everything = false;
		if (step == 2) {
			for (i = 0; i < 3; i++) {
				possible += (int)counts[order[i]].total;
				got += (int)__min(counts[order[i]].shown, counts[order[i]].total);
			}
			if (possible - got <= 0 && sounds[PE_EVERYTHING]) {
				snd_play(sounds[PE_EVERYTHING]);
				everything = true;
			}
		}
		if (!everything) {
			if (counts[order[step]].total - counts[order[step]].found <= 0.0f && sounds[PE_GOT_ALL]) {
				snd_play(sounds[PE_GOT_ALL]);
			} else if (sounds[PE_NOT_ALL]) {
				snd_play(sounds[PE_NOT_ALL]);
			}
		}
	} else if (sounds[PE_COUNT]) {
		snd_play(sounds[PE_COUNT]);
	}
	return left;
}

void ui_hdl_part_end_e::on_window_show()
{
	ui_handler_default_e::on_window_show();
	memset(buttons, 0, sizeof(buttons));
	episode = 0;
	part = 0;
	step = 0;
	ticks = 0;
	state = 1;
	episode_def = 0;
	next_time = 0;
	ui_view_e *view = window->find_view_by_id(2);
	if (view) {
		view->set_visible(false);
	}
	view = window->find_view_by_id(3);
	if (view) {
		view->set_visible(false);
	}
}

void ui_hdl_part_end_e::start_results_count()
{
	ui_view_e *view = window->find_view_by_id(3);
	if (view) {
		view->set_visible(true);
	}
	view = window->find_view_by_id(2);
	if (view) {
		view->set_visible(false);
	}
	last_part = false;
	state = 2;
	if (end_part) {
		episode = game_module->get_world_episode(end_part->server, &part, 0);
	}
	def_pool_t *pool = game_module->get_def_pool(DEF_EPISODES);
	if (pool) {
		episode_def = pool->find("episode", episode);
		if (episode_def) {
			last_part = false;
			if (part + 1 >= episode_def->get_int("partcount", -1) && !game_module->has_episode_key(episode + 1)) {
				last_part = true;
			}
			step = 0;
			ticks = 0;
		}
	}
}

void ui_hdl_part_end_e::award_completion_bonuses()
{
	char text[1024] = { 0 };
	char line[256] = { 0 };
	bool awarded = false;
	float total, possible;

	if (game_module->get_state()->has_mighty_boot == 0.0f && !game_module->get_state()->difficulty) {
		total = game_module->get_state()->get_total(RESULT_NUKES, game_module->get_state()->difficulty, &possible);
		if (game_module->get_state()->is_finished(0) && total >= possible) {
			sprintf(line, "<FONT FACE=help.font>%s</FONT><br>", "@@b_mighty_boot@@");
			strcat(text, line);
			game_module->get_state()->has_mighty_boot = 1.0f;
			awarded = true;
		}
	}
	if (game_module->get_state()->has_mighty_duke == 0.0f && game_module->get_state()->difficulty == 1) {
		total = game_module->get_state()->get_total(RESULT_NUKES, game_module->get_state()->difficulty, &possible);
		if (game_module->get_state()->is_finished(1) && total >= possible) {
			sprintf(line, "<FONT FACE=help.font>%s</FONT><br>", "@@b_might_duke@@");
			strcat(text, line);
			game_module->get_state()->has_mighty_duke = 1.0f;
			awarded = true;
		}
	}
	if (game_module->get_state()->x3000_unlocked == 0.0f && game_module->get_state()->difficulty == 2) {
		total = game_module->get_state()->get_total(RESULT_NUKES, game_module->get_state()->difficulty, &possible);
		if (game_module->get_state()->is_finished(2) && total >= possible) {
			sprintf(line, "<FONT FACE=help.font>%s</FONT><br>", "@@b_x3000@@");
			strcat(text, line);
			game_module->get_state()->x3000_unlocked = 1.0f;
			awarded = true;
		}
	}
	ui_text_e *view = (ui_text_e *)window->find_view_by_id(50);
	if (view) {
		view->text = text;
		view->on_view_changed(1);
	}
	if (awarded) {
		game_module->game->save_progress(0);
	}
}

void ui_hdl_part_end_e::show_part_story()
{
	ui_view_e *view = window->find_view_by_id(2);
	if (view) {
		view->set_visible(true);
	}
	view = window->find_view_by_id(3);
	if (view) {
		view->set_visible(false);
	}
	state = 4;
}

void ui_hdl_part_end_e::handler()
{
	if (game_module->game && !game_module->game->maps_asleep && window && window->is_visible()) {
		for (int i = 0; i < 16; i++) {
			if (buttons[i] && !game_module->get_joystick_button(i)) {
				buttons[i] = game_module->get_joystick_button(i);
				advance_part_end();
				break;
			}
			buttons[i] = game_module->get_joystick_button(i);
		}
		if (state == 1) {
			delay -= (float)server->loc_tdelta;
			if (delay <= 0.0f) {
				start_results_count();
			}
		}
		if (state == 2) {
			if (get_time() >= next_time || step == -1) {
				if (episode_def) {
					ticks++;
					if (!update_results_count(episode, part, episode_def, step, ticks)) {
						next_time = (float)server->loc_time + 0.7f;
						if (step != -1 && step + 1 < 3) {
							step++;
							ticks = 0;
						} else {
							end_time = (float)server->loc_time;
							award_completion_bonuses();
							state = 3;
						}
					} else {
						next_time = (float)server->loc_time + 0.05f;
					}
				}
			}
		}
		ui_handler_default_e::handler();
	}
}

bool ui_hdl_part_end_e::handle_view_message(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::handle_view_message(view, message, data, extra);
	if (view == window && (message == 11 || message == 51)) {
		advance_part_end();
		return false;
	} else {
		return false;
	}
}

void ui_hdl_part_end_e::advance_part_end()
{
	if (state == 2) {
		step = -1;
	} else if (state == 3 && have_story && (float)server->loc_time - end_time > 1.5f) {
		if (click_sound) {
			snd_play(click_sound);
		}
		show_part_story();
	} else if (state >= 3 && (float)server->loc_time - end_time > 1.5f) {
		if (click_sound) {
			snd_play(click_sound);
		}
		state = 0;
		ui_whide(window);
		if (end_part) {
			end_part->activate.send(sid, uid, 0);
			end_part = 0;
		}
	}
}

void ui_hdl_part_end_e::cancel_part_end(end_part_e *sender)
{
	if (end_part == sender) {
		state = 0;
		ui_whide(window);
		end_part = 0;
	}
}
