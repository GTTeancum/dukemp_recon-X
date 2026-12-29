

// Names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/ai_server.h"
#include "game/gen/actor_ai_e.h"
#include "game/gen/game_module_t.h"

actor_ai_e::actor_ai_e()
{
	can_be_seen = 1;
	type_user |= 1;
}

actor_ai_e::~actor_ai_e()
{
	actor_ai_e::cancel_ai_requests();
}
void actor_ai_e::set_ai_request_limit(unsigned char type, unsigned int limit)
{
	ai_server_t *ai = game_module->get_ai_server(server);
	if (ai)
		ai->set_limit(type, limit);
}

void actor_ai_e::schedule_ai_request(double time, unsigned char type)
{
	ai_server_t *ai = game_module->get_ai_server(server);
	if (ai)
		ai->add_request(this, time, type);
}


void actor_ai_e::cancel_ai_requests()
{
	ai_server_t *ai = game_module->get_ai_server(server);
	if (ai)
		ai->remove_requests(this);
}
