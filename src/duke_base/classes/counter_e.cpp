// Names: see the header.
#include "game/gen/counter_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const int def_count_from = 0;
static const int def_count_to = 0;
static const float def_frequency = 0.0f;
static const bool def_repeat = false;
static const bool def_bounce = false;
static const bool def_start_active = false;

evalue_def_t counter_e::evd_count_from = { &entity_t::evd_run_visible, "count_from", 0, &def_count_from, ET_INT, 0x0, sizeof(int), -1, offsetof(counter_e, count_from), -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_count_to = { &counter_e::evd_count_from, "count_to", 0, &def_count_to, ET_INT, 0x0, sizeof(int), -1, offsetof(counter_e, count_to), -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_start_active = { &counter_e::evd_count_to, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_frequency = { &counter_e::evd_start_active, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, offsetof(counter_e, frequency), -1, -1, 0, ME_REAL, 0 };
evalue_def_t counter_e::evd_repeat = { &counter_e::evd_frequency, "repeat", 0, &def_repeat, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, repeat), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_bounce = { &counter_e::evd_repeat, "bounce", 0, &def_bounce, ET_BOOL, 0x0, 1, -1, offsetof(counter_e, bounce), -1, -1, 0, ME_BOOL, 0 };

counter_e::counter_e()
{
	regp(&output, "output");
	output.assign(PA_output);
	regp(&start, "start");
	regp(&stop, "stop");
	regp(&reset, "reset");
	count_value = 0;
	restart_pending = 1;
	count_elapsed = 0;
	count_from = 0;
	count_to = 0;
	frequency = def_frequency;
	is_counting_forward = 1;
	repeat = false;
	bounce = false;
	start_active = false;
	is_counting = 0;
}

counter_e::~counter_e()
{
}

void counter_e::system()
{
	entity_t::system();
}

evalue_def_t *counter_e::get_evalue_root()
{
	return &evd_bounce;
}

const char *counter_e::get_classname()
{
	return "counter";
}

void counter_e::init()
{
	entity_t::init();
	start.receive(sid, uid, start_active);
}

void counter_e::handler()
{
	entity_t::handler();
	if (frequency == 0.0f)
		return;
	if (start.changed) {
		if (start.value)
			is_counting = 1;
		start.reset();
	}
	if (stop.changed) {
		if (stop.value)
			is_counting = 0;
		stop.reset();
	}
	if (reset.changed) {
		if (reset.value) {
			restart_pending = 1;
			is_counting_forward = 1;
		}
		reset.reset();
	}
	if (!is_counting)
		return;
	count_elapsed += (float)server->loc_tdelta;
	float step = 1.0f / frequency;
	if (count_elapsed >= step) {
		int n = 0;
		while (count_elapsed >= step) {
			count_elapsed -= step;
			n++;
		}
		if (restart_pending == 1) {
			restart_pending = 0;
			count_value = count_from;
			output.send(sid, uid, count_value);
			return;
		} else if (is_counting_forward) {
			if (count_to > count_from) {
				count_value += n;
				if (count_value > count_to) {
					if (repeat) {
						if (bounce) {
							count_value = count_to * 2 - count_value;
							is_counting_forward = 0;
						} else
							restart_pending = 1;
					} else {
						count_value = count_to;
						is_counting = 0;
						is_counting_forward = 1;
						restart_pending = 1;
					}
				}
			} else {
				count_value -= n;
				if (count_value < count_to) {
					if (repeat) {
						if (bounce) {
							count_value = count_to * 2 - count_value;
							is_counting_forward = 0;
						} else
							restart_pending = 1;
					} else {
						count_value = count_to;
						is_counting = 0;
						is_counting_forward = 1;
						restart_pending = 1;
					}
				}
			}
		} else if (count_to > count_from) {
			count_value -= n;
			if (count_value < count_from) {
				if (repeat) {
					if (bounce) {
						count_value = count_from * 2 - count_value;
						is_counting_forward = 1;
					} else
						restart_pending = 1;
				} else {
					count_value = count_to;
					is_counting = 0;
					is_counting_forward = 1;
					restart_pending = 1;
				}
			}
		} else {
			count_value += n;
			if (count_value > count_from) {
				if (repeat) {
					if (bounce) {
						count_value = count_from * 2 - count_value;
						is_counting_forward = 1;
					} else
						restart_pending = 1;
				} else {
					count_value = count_to;
					is_counting = 0;
					is_counting_forward = 1;
					restart_pending = 1;
				}
			}
		}
		output.send(sid, uid, count_value);
	}
}

void counter_e::store_user_state(void *file)
{
	char value = start.value;
	vfs_write(file, &value, 1);
	value = stop.value;
	vfs_write(file, &value, 1);
	value = reset.value;
	vfs_write(file, &value, 1);
	vfs_write(file, &output.value, 4);
	vfs_write(file, &count_value, 4);
	vfs_write(file, &restart_pending, 4);
	vfs_write(file, &count_elapsed, 4);
	vfs_write(file, &is_counting, 4);
	vfs_write(file, &is_counting_forward, 4);
}

void counter_e::restore_user_state(void *file)
{
	char value;
	vfs_read(file, &value, 1);
	start.value = value;
	vfs_read(file, &value, 1);
	stop.value = value;
	vfs_read(file, &value, 1);
	reset.value = value;
	vfs_read(file, &output.value, 4);
	vfs_read(file, &count_value, 4);
	vfs_read(file, &restart_pending, 4);
	vfs_read(file, &count_elapsed, 4);
	vfs_read(file, &is_counting, 4);
	vfs_read(file, &is_counting_forward, 4);
}
