// The way from the engine to the renderer; a part of render.cpp.
// The engine decides what is drawn, and writes it down in a batch: which meshes, their textures (loaded by then) and the lamps that reach them. What follows from that,
// the light of the lamps, moving coordinates, the state and the vertices for OpenGL, is worked out from the batch alone (play), so a thread beside that of the engine
// can do it (aside.cpp) while the engine goes on with the 2D layer and the game of the next frame. Between the two:
// - The renderer (`reg', the state of OpenGL, the queue of calls) belongs to one of them. What the engine does with it itself begins with join() or own().
// - Before the engine chooses what is seen of the next frame, everything is drawn (scene). So nothing that is made while it chooses has to be copied: points of moving
//   models, colors of meshes, the buffer of the effects. In a batch are copies of what the game itself changes: lamps, the camera, the matrices.
// - Memory of the cache is not given back or moved before everything is drawn (prism3d/memory.cpp in overlay.json).
// Without such a thread a batch is played at once: there is only one way. DUKEMP_PLAIN=1 goes that of the original, r_device_t::render_bucket.

enum { STEP_VIEW, STEP_PLACE, STEP_LEVEL, STEP_PACKETS, STEP_SHOW };
struct step_t {
	step_t *next;
	int kind;
};

struct view_t : public step_t {
	matrix_t camera;
	rect_t workspace;
	float near_plane, far_plane, fov;
	bool changed;                   // since the last one
	port_fog_t fog;
};

struct place_step_t : public step_t { rect_t rect; };

struct run_t : public step_t {      // the meshes of a bucket
	matrix_t matrix, inverse;
	projection_mode_t mode;
	bool pretransformed;
	unsigned int matrix_stamp;
	shader_t *shader;
	cshader_t *cshader;
};

struct level_mesh_t {
	level_mesh_t *next;
	const mesh_t *mesh;
	c_item_t *light_map;
	float time;
	port_lamps_t *lamps;
};
struct level_run_t : public run_t {
	level_pass_t passes[4];
	level_mesh_t *first;
};

struct streams_t {                  // what the driver of a packet answered
	const vec3_t *points[2], *normals[2];
	const unsigned long *colors[2];
	const float *coords[4];
	const unsigned short *index;
	unsigned int v_count, i_count;
	vec3_t center;
	float radius;
};
struct packet_mesh_t {
	packet_mesh_t *next;
	bool decode, same;              // the state is new; the vertices are those of the mesh before
	bool has_index;
	float time;                     // of the state
	c_item_t *light_map;
	port_lamps_t *lamps;
	streams_t streams;
	r_proto_t proto;
	rpacket_t packet;
};
struct packets_run_t : public run_t { packet_mesh_t *first; };

struct show_step_t : public step_t {
	int width, height;              // of the window
	float gamma;
	unsigned long clear_mask, clear_color;
	const port_control_t *controls;  // 0: there are none
	void (*show)(int);
	int value;
};

struct chunk_t {
	enum { SIZE = 64 << 10 };
	chunk_t *next;
	size_t size, used;
	char *data() { return (char *)this + ((sizeof(chunk_t) + 15) & ~(size_t)15); }
};

struct lamp_copy_t {
	const light_e *lamp;
	light_e *copy;
	lamp_copy_t *next;
};

struct batch_t {
	step_t *first, **end;
	chunk_t *chunks, *chunk;        // memory, kept for the next one
	lamp_copy_t *lamps;
	unsigned int number, work;      // work: number of the job for the other thread
	bool given;                     // and it may not be done yet
	bool world;                     // there is something of three dimensions in it

	void begin(unsigned int n)
	{
		first = 0;
		end = &first;
		chunk = chunks;
		if (chunk)
			chunk->used = 0;
		lamps = 0;
		number = n;
		given = world = false;
	}
	void *take(size_t size)
	{
		size = (size + 15) & ~(size_t)15;
		while (!chunk || chunk->used + size > chunk->size) {
			chunk_t *next = chunk ? chunk->next : chunks;
			if (!next) {
				size_t room = size > (size_t)chunk_t::SIZE ? size : (size_t)chunk_t::SIZE;
				next = (chunk_t *)malloc(room + 64);
				next->next = 0;
				next->size = room;
				if (chunk)
					chunk->next = next;
				else
					chunks = next;
			}
			next->used = 0;
			chunk = next;
		}
		void *p = chunk->data() + chunk->used;
		chunk->used += size;
		return p;
	}
	template<class T> T *take_one() { return (T *)take(sizeof(T)); }
	template<class T> T *step(int kind)
	{
		T *s = (T *)take(sizeof(T));
		s->kind = kind;
		s->next = 0;
		*end = s;
		end = &s->next;
		return s;
	}
};

static const unsigned short *stream_index(const rpacket_t *p, const r_proto_t *) { return ((streams_t *)p->user[0])->index; }
static const vec3_t *stream_points(const rpacket_t *p, const r_proto_t *, unsigned int k) { return ((streams_t *)p->user[0])->points[k]; }
static const vec3_t *stream_normals(const rpacket_t *p, const r_proto_t *, unsigned int k) { return ((streams_t *)p->user[0])->normals[k]; }
static const unsigned long *stream_colors(const rpacket_t *p, const r_proto_t *, unsigned int k) { return ((streams_t *)p->user[0])->colors[k]; }
static const float *stream_coords(const rpacket_t *p, const r_proto_t *, unsigned int k) { return ((streams_t *)p->user[0])->coords[k]; }
static const vec3_t *stream_bound(const rpacket_t *p, const r_proto_t *, float *radius)
{
	*radius = ((streams_t *)p->user[0])->radius;
	return &((streams_t *)p->user[0])->center;
}
static const unsigned int stream_v_count(const rpacket_t *p) { return ((streams_t *)p->user[0])->v_count; }
static const unsigned int stream_i_count(const rpacket_t *p) { return ((streams_t *)p->user[0])->i_count; }
static r_packet_driver_t stream_driver = {
	"batch", stream_index, stream_points, stream_normals, stream_colors, 0, stream_coords, 0, 0, 0, stream_bound, 0, 0, 0, 0, 0, stream_v_count, stream_i_count, 0, 0
};

static bool wants_lamps(const sinst_t &code)
{
	if (!code.data)
		return false;
	switch (code.opcode & 0xffff) {
	case OP_COLORGEN_MCENTER: case OP_COLORGEN_MCENTERI: case OP_COLORMOD_MCENTER: case OP_COLORMOD_MCENTERI: case OP_COLORADD_MCENTER: case OP_COLORADD_MCENTERI:
	case OP_COLORGEN_AVERTEX: case OP_COLORGEN_EVERTEX: case OP_COLORMOD_AVERTEX: case OP_COLORMOD_EVERTEX: case OP_COLORADD_AVERTEX: case OP_COLORADD_EVERTEX:
		return true;
	}
	return false;
}

// ---- The engine's side

void render_device_t::play_batch(void *b) { device->play((batch_t *)b); }

batch_t *render_device_t::batch()
{
	if (!open) {
		open = &batches[made % BATCHES];
		if (open->given) {
			port_work_wait(open->work);
			open->given = false;
		}
		open->begin(++made);
	}
	return open;
}

void render_device_t::submit()
{
	batch_t *b = open;

	if (!b)
		return;
	open = 0;
	b->work = port_work(play_batch, b, "render");
	b->given = true;
	port_batch_number = made + 1;
}

// Until all that was handed over is drawn: then the renderer is the engine's
void render_device_t::join()
{
	for (int k = 0; k < BATCHES; k++)
		if (batches[k].given) {
			port_work_wait(batches[k].work);
			batches[k].given = false;
		}
	port_batch_drawn = open ? made - 1 : made;
	log_told();
}

void render_device_t::log_told()
{
	if (told_size)
		message("%s", told);
	told_size = 0;
}

void render_device_t::own()
{
	join();
	if (batch_t *b = open) {
		open = 0;
		port_trace_t trace("render");
		play(b);
		port_batch_drawn = made;
		port_batch_number = made + 1;
		log_told();
	}
}

// The way of the original goes on where the batches stopped.
void render_device_t::own_as_before()
{
	own();
	projection_changed |= view_changed;
	view_changed = false;
}

// Is something written down that is not drawn yet?
bool render_device_t::left()
{
	bool some = open != 0;

	for (int k = 0; k < BATCHES; k++)
		if (batches[k].given && !port_work_over(batches[k].work))
			some = true;
	return some;
}

// Before the engine chooses what is seen, and after it. A scene can have another one in it: the sky, the picture of a camera.
void render_device_t::scene(bool begins)
{
	if (!begins)
		scenes--;
	else if (!scenes++)
		own();
}

void render_device_t::flush_begin()
{
	if (port_plain)
		return;
	asked_projection = PM_NONE;
	view_t *v = batch()->step<view_t>(STEP_VIEW);
	v->camera = *rend_camera_matrix();
	rend_get_workspace(&v->workspace);
	rend_projection_get(&v->near_plane, &v->far_plane, &v->fov);
	fog_mode_t mode;
	unsigned long color;
	rend_get_fog_area(&mode, &v->fog.density, &color);
	v->fog.color = color;
	v->fog.mode = mode;
	v->changed = projection_changed != 0;
	projection_changed = false;
}

void render_device_t::viewport(rect_t *rect)
{
	const r_mode_t *mode = current_renderer->current_mode;
	bool resized = frame.width != mode->x_res || frame.height != mode->y_res;

	if (!port_plain && !resized) {
		batch()->step<place_step_t>(STEP_PLACE)->rect = *rect;
		return;
	}
	own();
	if (resized)
		open_frame(mode->x_res, mode->y_res);
	take_place(rect);
}

// The world goes to the other thread now, what little there is of 2D with the end of the picture.
void render_device_t::flush_end()
{
	if (port_plain)
		return;
	if (scenes || !port_work || !port_gl_hold())
		own();
	else if (open && open->world)
		submit();
}

// The textures for the state of a mesh: are all loaded, have some changed, or are some new or no longer in memory?
enum loaded_t { ALL_LOADED, CHANGED, TO_READ };
static loaded_t are_loaded(const cshader_t *cshader, const shader_t *shader, const r_proto_t *proto)
{
	loaded_t all = ALL_LOADED;

	for (unsigned int i = 0; i < cshader->pass_count; i++) {
		const cspass_t &pass = cshader->pass[i];
		for (unsigned int k = 0; k < pass.layer_count; k++) {
			const cspass_t::s_t &s = pass.s[SS_TEXTURE + k];
			for (unsigned int j = 0; j < s.size; j++) {
				const sinst_t &code = s.code[j];
				const c_item_t *item = 0;
				if ((code.opcode & 0xffff) == OP_TEXTURE)
					item = shader->pass_table[code.arg[0].i].layers[code.arg[1].i].get_resource(proto->time);
				else if ((code.opcode & 0xffff) == OP_LIGHTMAP)
					item = proto->lmap_item;
				if (item && (!item->hw_data || !(item->flags & (CI_HW | CI_MEM)) && !item->im_data))
					return TO_READ;
				if (item && !(item->flags & CI_HW))
					all = CHANGED;
			}
		}
	}
	return all;
}

// The way of the original: hw_load wants to know the state that a texture is for. To make room for what is read the cache may throw something out, and has everything
// drawn before (port_drawn). That would change `reg' in the middle of this, so it is done first.
void render_device_t::load_for(r_proto_t *proto, cshader_t *cshader, shader_t *shader)
{
	if (are_loaded(cshader, shader, proto) == TO_READ)
		own();
	else
		join();
	reg.proto = proto;
	reg.cshader = cshader;
	reg.shader = shader;
	for (unsigned int i = 0; i < cshader->pass_count; i++) {
		decode_state(i);
		for (unsigned int k = 0; k < UNITS; k++) {
			const r_state_t::t_state_s &t = reg.state[i].t_state[k];
			if (t.enabled && !(t.obj.map[0]->flags & 4))
				reg.current.t_state[k].obj.handle = 0;
		}
		update_state(&reg.state[i], 1);
	}
}

// Each lamp is copied once for a batch. Its place in the world is known: it was asked for when the lamp was chosen.
light_e *render_device_t::still(light_e *lamp)
{
	for (lamp_copy_t *c = open->lamps; c; c = c->next)
		if (c->lamp == lamp)
			return c->copy;
	const char *name = lamp->get_classname();
	size_t size = !strcmp(name, "warn_light") ? sizeof(warn_light_e) : !strcmp(name, "spot_light") ? sizeof(spot_light_e) : sizeof(light_e);
	lamp_copy_t *c = open->take_one<lamp_copy_t>();
	c->lamp = lamp;
	c->copy = (light_e *)open->take(size);
	memcpy((void *)c->copy, (const void *)lamp, size);
	c->next = open->lamps;
	open->lamps = c;
	return c->copy;
}

// The lamps that light_points would find for each instruction that asks for them, in the same order
port_lamps_t *render_device_t::choose_lamps(const cshader_t *cshader, const r_proto_t *proto, const rpacket_t *packet, const matrix_t *matrix)
{
	port_lamps_t *first = 0, **end = &first;

	for (unsigned int i = 0; i < cshader->pass_count; i++) {
		const cspass_t::s_t &s = cshader->pass[i].s[SS_COLOR];
		for (unsigned int j = 0; j < s.size; j++) {
			if (!wants_lamps(s.code[j]))
				continue;
			enum { MOST = 64 };
			light_e *found[MOST];
			int count = port_find_lamps(proto, packet, matrix, s.code[j].arg[0].i != 0, found, MOST);
			port_lamps_t *l = (port_lamps_t *)open->take(sizeof(port_lamps_t) + count * sizeof(light_e *));
			l->next = 0;
			l->inst = &s.code[j];
			l->count = count;
			l->lamp = (light_e **)(l + 1);
			for (int k = 0; k < count; k++)
				l->lamp[k] = still(found[k]);
			*end = l;
			end = &l->next;
		}
	}
	return first;
}

// A light map that changes: if a mesh that is written down has it already, that one is drawn first.
bool render_device_t::is_used(const c_item_t *light_map)
{
	return light_map && light_map->hw_data && open && ((texture_t *)light_map->hw_data)->used == open->number;
}

void render_device_t::use(c_item_t *light_map)
{
	if (light_map && light_map->hw_data)
		((texture_t *)light_map->hw_data)->used = open->number;
}

static void begin_run(run_t *run, const r_bucket_t *bucket, shader_t *shader, cshader_t *cshader)
{
	run->matrix = bucket->matrix;
	run->inverse = bucket->inverse;
	run->mode = bucket->mode;
	run->pretransformed = bucket->pretransformed != 0;
	run->matrix_stamp = bucket->matrix_stamp;
	run->shader = shader;
	run->cshader = cshader;
}

// The meshes of a level: see level_pass
bool render_device_t::record_level(r_bucket_t *bucket, shader_t *shader, cshader_t *cshader)
{
	level_pass_t passes[4];
	unsigned int count = cshader->pass_count, i;
	vptrlist_t *queue = &bucket->queue;
	vptrlist_t::node_t *node;
	bool lamps = false;

	if (!count || count > 4)
		return false;
	for (i = 0; i < count; i++) {
		if (!level_pass(cshader->pass[i], &passes[i]))
			return false;
		lamps |= passes[i].lamps;
	}
	static const r_packet_driver_t *of_levels;  // map_packet_driver of duke_base
	for (node = queue->get_first(); node; node = queue->get_next(node)) {
		r_proto_t *proto = (r_proto_t *)vptrlist_t::get_ptr(node);
		const rpacket_t *packet = proto->packet[0];
		if (packet->driver != of_levels) {
			if (strcmp(packet->driver->name, "map_e"))
				return false;
			of_levels = packet->driver;
		}
		if (packet->desc->tbl[1].ptr[0]->flags & 1)  // water: its points move
			return false;
		if (proto->get_next() || proto->packet_count != 1 || proto->type != G_TRIANGLE_LIST || proto->count || proto->flags)
			return false;
		for (i = 0; i < count; i++) {
			if (passes[i].light_map >= 0 && !proto->lmap_item || (passes[i].has >> A_COLOR & 1) && !packet->desc->tbl[3].count)
				return false;
			for (int k = 0; k < passes[i].layers; k++)
				if (passes[i].coords[k] >= packet->desc->tbl[4].count)
					return false;
		}
	}

	level_mesh_t **end = 0;
	const batch_t *in = 0;  // the batch that `end' belongs to: what loads something may have it drawn (own)
	c_item_t *level = 0;
	mesh_table_t *table = 0;
	reg.bucket = bucket;
	reg.modelview = &bucket->matrix;
	reg.i_modelview = &bucket->inverse;
	reg.shader = shader;
	reg.cshader = cshader;
	bool ready = false;  // the textures of the shader are loaded for its time; each mesh has only a light map of its own
	float ready_time = 0.0f;
	for (node = queue->get_first(); node; node = queue->get_next(node)) {
		r_proto_t *proto = (r_proto_t *)vptrlist_t::get_ptr(node);
		rpacket_t *packet = proto->packet[0];
		if (packet->get_item() != level) {
			if (level)
				ci_unfix(level);
			level = packet->get_item();
			table = (mesh_table_t *)ci_get_mem_fix(level);
		}
		const mesh_t *mesh = table->meshes[(size_t)packet->user[0]];
		if (mesh->vertex_count) {
			const c_item_t *light_map = proto->lmap_item;
			reg.proto = proto;
			reg.vpacket = reg.ipacket = packet;
			if (!same_light(mesh)) {
				if (is_used(light_map)) {
					own();  // and what was drawn has left its own values in `reg'
					reg.bucket = bucket;
					reg.modelview = &bucket->matrix;
					reg.i_modelview = &bucket->inverse;
					reg.shader = shader;
					reg.cshader = cshader;
					reg.proto = proto;
					reg.vpacket = reg.ipacket = packet;
				}
				update_light();
				ready = false;
			}
			if (!ready || ready_time != proto->time || light_map && (!(light_map->flags & 4) || !light_map->hw_data)) {
				if (are_loaded(cshader, shader, proto) != ALL_LOADED)
					load_for(proto, cshader, shader);
				ready = true;
				ready_time = proto->time;
			}
			if (!in || open != in) {
				level_run_t *run = batch()->step<level_run_t>(STEP_LEVEL);
				in = open;
				begin_run(run, bucket, shader, cshader);
				memcpy(run->passes, passes, sizeof(passes));
				run->first = 0;
				end = &run->first;
			}
			level_mesh_t *m = open->take_one<level_mesh_t>();
			m->next = 0;
			m->mesh = mesh;
			m->light_map = proto->lmap_item;
			m->time = proto->time;
			m->lamps = lamps ? choose_lamps(cshader, proto, packet, &bucket->matrix) : 0;
			use(proto->lmap_item);
			*end = m;
			end = &m->next;
		}
		rend_free_proto(proto);
	}
	if (level)
		ci_unfix(level);
	return true;
}

// A copy of a packet: the engine soon uses the packet for something else
static void make_own(rpacket_t *copy, streams_t *streams)
{
	copy->set_item(0);
	copy->driver = &stream_driver;
	copy->user[0] = streams;
}

// Everything else: models, effects, 2D, shaders with moving coordinates. The steps are those of r_device_t::render_bucket. false: a packet has more than a batch holds.
bool render_device_t::record_packets(r_bucket_t *bucket, shader_t *shader, cshader_t *cshader)
{
	vptrlist_t *queue = &bucket->queue;
	packet_mesh_t **end = 0;
	const batch_t *in = 0;

	for (vptrlist_t::node_t *node = queue->get_first(); node; node = queue->get_next(node))
		for (r_proto_t *proto = (r_proto_t *)vptrlist_t::get_ptr(node); proto; proto = proto->get_next()) {
			const pdesc_t *d = proto->packet[0]->desc;
			if (d->tbl[1].count > 2 || d->tbl[2].count > 2 || d->tbl[3].count > 2 || d->tbl[4].count > 4 || proto->packet_count > 1 && proto->packet[1]->desc->tbl[3].count > 2)
				return false;
		}
	for (vptrlist_t::node_t *node = queue->get_first(); node; node = queue->get_next(node)) {
		r_proto_t *first = (r_proto_t *)vptrlist_t::get_ptr(node);
		const rpacket_t *last = 0;
		bool decode = true;

		for (r_proto_t *proto = first; proto; proto = proto->get_next()) {
			for (unsigned int i = 0; i < proto->packet_count; i++)
				if (c_item_t *item = proto->packet[i]->get_item())
					ci_get_mem_fix(item);
			if (proto->flags & 8)
				for (unsigned int i = 0; i < proto->packet_count; i++)
					if (proto->packet[i]->flags & 2)
						proto->packet[i]->driver->fetch(proto->packet[i], proto);
			rpacket_t *packet = proto->packet[0], *index = packet->desc->tbl[0].count ? packet : proto->packet_count > 1 ? proto->packet[1] : 0;
			unsigned int count = packet->driver->v_count(packet);
			if (count && cshader->pass_count) {
				if (last != packet && proto->lmap_item && (packet->flags & 1)) {
					if (is_used(proto->lmap_item))
						own();
					join();
					reg.bucket = bucket;
					reg.modelview = &bucket->matrix;
					reg.i_modelview = &bucket->inverse;
					reg.shader = shader;
					reg.cshader = cshader;
					reg.proto = proto;
					reg.vpacket = reg.ipacket = packet;
					update();
					if (!(proto->lmap_item->flags & 4))
						load_for(proto, cshader, shader);
				}
				if (decode && are_loaded(cshader, shader, first) != ALL_LOADED)
					load_for(first, cshader, shader);
				streams_t s;
				memset((void *)&s, 0, sizeof(s));
				s.v_count = count;
				const pdesc_t *d = packet->desc;
				const r_packet_driver_t *driver = packet->driver;
				unsigned int k;
				for (k = 0; k < d->tbl[1].count; k++)
					s.points[k] = driver->v_stream(packet, proto, k);
				for (k = 0; k < d->tbl[2].count; k++)
					s.normals[k] = driver->n_stream(packet, proto, k);
				for (k = 0; k < 2; k++)
					for (unsigned int i = 0; i < proto->packet_count; i++)  // the first that has them, see color_select
						if (k < proto->packet[i]->desc->tbl[3].count) {
							s.colors[k] = proto->packet[i]->driver->d_stream(proto->packet[i], proto, k);
							break;
						}
				for (k = 0; k < d->tbl[4].count; k++)
					s.coords[k] = driver->tc_stream(packet, proto, k);
				if (index) {
					s.i_count = proto->count ? proto->count : index->driver->i_count(index);
					s.index = s.i_count ? index->driver->i_stream(index, proto) : 0;
				}
				if (driver->bound)
					s.center = *driver->bound(packet, proto, &s.radius);
				if (!in || open != in) {
					packets_run_t *run = batch()->step<packets_run_t>(STEP_PACKETS);
					in = open;
					decode = true;
					begin_run(run, bucket, shader, cshader);
					run->first = 0;
					end = &run->first;
				}
				packet_mesh_t *m = open->take_one<packet_mesh_t>();
				bool moves = packet->flags & 2 ? !port_points_stay : !strcmp(driver->name, "map_e") && (d->tbl[1].ptr[0]->flags & 1);
				if (moves)  // the next model takes their place, or the game moves them on (water_e::handler)
					for (k = 0; k < 2; k++) {
						s.points[k] = keep(s.points[k], count);
						s.normals[k] = keep(s.normals[k], count);
					}
				memcpy((void *)&m->streams, (const void *)&s, sizeof(s));
				m->next = 0;
				m->decode = decode;
				m->same = last == packet && !decode;
				m->has_index = index != 0;
				m->time = first->time;
				m->light_map = first->lmap_item;
				memcpy((void *)&m->proto, (const void *)proto, sizeof(m->proto));
				memcpy((void *)&m->packet, (const void *)packet, sizeof(m->packet));
				make_own(&m->packet, &m->streams);
				m->proto.packet[0] = &m->packet;
				if (proto->packet_count > 1) {
					m->proto.packet[1] = (rpacket_t *)open->take(sizeof(rpacket_t));
					memcpy((void *)m->proto.packet[1], (const void *)proto->packet[1], sizeof(rpacket_t));
					make_own(m->proto.packet[1], &m->streams);
				}
				m->lamps = m->same ? 0 : choose_lamps(cshader, proto, packet, &bucket->matrix);
				use(first->lmap_item);
				*end = m;
				end = &m->next;
				decode = false;
				last = packet;
			}
			if (proto->flags & 0x10)
				for (unsigned int i = 0; i < proto->packet_count; i++)
					if (proto->packet[i]->flags & 4)
						proto->packet[i]->driver->flush(proto->packet[i], proto);
			for (unsigned int i = 0; i < proto->packet_count; i++)
				if (c_item_t *item = proto->packet[i]->get_item())
					ci_unfix(item);
		}
		rend_free_proto(first);
	}
	return true;
}

const vec3_t *render_device_t::keep(const vec3_t *points, int count)
{
	if (!points)
		return 0;
	vec3_t *copy = (vec3_t *)open->take(count * sizeof(vec3_t));
	memcpy((void *)copy, (const void *)points, count * sizeof(vec3_t));
	return copy;
}

void render_device_t::render_bucket(r_bucket_t *const bucket)
{
	if (port_on_bucket)
		port_on_bucket(bucket);
	if (!port_plain && !draw_wireframe && device_valid) {
		shader_t *shader = (shader_t *)ci_get_mem_fix(bucket->shader_item);
		cshader_t *cshader = (cshader_t *)ci_get_hw(bucket->shader_item);
		batch();
		if (bucket->mode == PM_FRUSTUM) {
			join();
			open->world = true;
		}
		bool all = record_level(bucket, shader, cshader) || record_packets(bucket, shader, cshader);
		ci_unfix(bucket->shader_item);
		if (all) {
			bucket->queue.remove_all();
			return;
		}
	}
	own_as_before();
	r_device_t::render_bucket(bucket);
}

// The end of a picture by the other thread; false: something out of the ordinary has to be done with it, or there is no such thread
bool render_device_t::show_later()
{
	const r_mode_t *mode = current_renderer->current_mode;

	if (port_plain || !port_work || !port_gl_threaded() || port_on_swap || scale != v_atoi(r_scale.get_value()) || straight != can_be_straight(frame.width, frame.height) ||
		frame.width != mode->x_res || frame.height != mode->y_res)
		return false;
	port_gl_swap(gl_sync.get_value()[0] != '0', v_atof(r_maxfps.get_value()), give_show);
	return true;
}

void render_device_t::give_show(void (*show)(int), int value) { device->put_show(show, value); }

void render_device_t::put_show(void (*show)(int), int value)
{
	show_step_t *s = batch()->step<show_step_t>(STEP_SHOW);
	s->show = show;
	s->value = value;
	port_gl_hold();
	port_window_size(&s->width, &s->height);
	s->gamma = gamma();
	s->clear_mask = swap_clear_mask;
	s->clear_color = swap_clear_color;
	s->controls = 0;
	if (port_controls_shown) {
		port_control_t *c = (port_control_t *)open->take(sizeof(port_controls));
		memcpy(c, port_controls, sizeof(port_controls));
		s->controls = c;
		for (int k = 0; k < PORT_CONTROLS; k++)
			if (c[k].alpha > 0.0f && c[k].line_count) {
				float (*lines)[4] = (float (*)[4])open->take(c[k].line_count * sizeof(c[k].lines[0]));
				memcpy(lines, c[k].lines, c[k].line_count * sizeof(c[k].lines[0]));
				c[k].lines = lines;
			}
	}
	submit();
}

// ---- The renderer's side: only what is in the batch, and what nobody else has

void render_device_t::play(batch_t *b)
{
	for (step_t *s = b->first; s; s = s->next)
		switch (s->kind) {
		case STEP_VIEW: {
			const view_t *v = (view_t *)s;
			view_changed |= v->changed;
			*view_now = *v;
			break;
		}
		case STEP_PLACE:
			take_place(&((place_step_t *)s)->rect);
			break;
		case STEP_LEVEL:
			play_level((level_run_t *)s);
			break;
		case STEP_PACKETS:
			play_packets((packets_run_t *)s);
			break;
		case STEP_SHOW:
			play_show((show_step_t *)s);
			break;
		}
	port_drawing.camera = 0;
	port_drawing.fog = 0;
	port_drawing.lamps = 0;
}

// As r_device_t::verify_transform, with the view that the bucket was made for
void render_device_t::begin_play(run_t *run)
{
	port_drawing.camera = &view_now->camera;
	port_drawing.fog = &view_now->fog;
	reg.bucket = 0;
	reg.modelview = &run->matrix;
	reg.i_modelview = &run->inverse;
	reg.shader = run->shader;
	reg.cshader = run->cshader;
	stats.bc++;
	if (projection_mode != run->mode || view_changed) {
		if (run->mode == PM_FRUSTUM)
			frustum(&view_now->workspace, view_now->near_plane, view_now->far_plane, view_now->fov);
		else if (run->mode == PM_ORTHO) {
			rect_t rect;
			rect.l = rect.b = -1.0f;
			rect.r = rect.t = 1.0f;
			ortho(&rect, -1.0f, 1.0f, 0.0f);
		}
		projection_mode = run->mode;
		view_changed = false;
	}
	if (projection_mode == PM_FRUSTUM && (run->pretransformed || matrix_stamp != run->matrix_stamp)) {
		if (run->pretransformed)
			modelview_identity();
		else
			modelview_set(&run->matrix);
		matrix_stamp = run->matrix_stamp;
	}
}

void render_device_t::play_level(level_run_t *run)
{
	unsigned int count = run->cshader->pass_count, i;
	float time = 0.0f;  // of a texture with several pictures
	bool ready = false;  // the state is that of the mesh before
	static char room[2][sizeof(rpacket_t) > sizeof(r_proto_t) ? sizeof(rpacket_t) : sizeof(r_proto_t)] __attribute__((aligned(16)));
	r_proto_t *proto = (r_proto_t *)room[0];
	rpacket_t *packet = (rpacket_t *)room[1];
	streams_t streams;

	begin_play(run);
	packet->driver = &stream_driver;
	packet->user[0] = &streams;
	reg.proto = proto;
	reg.vpacket = reg.ipacket = packet;
	for (const level_mesh_t *m = run->first; m; m = m->next) {
		const mesh_t *mesh = m->mesh;
		proto->lmap_item = m->light_map;
		proto->time = m->time;
		streams.center = mesh->center;
		streams.radius = mesh->radius;
		port_drawing.lamps = m->lamps;
		if (!ready || m->time != time) {
			for (i = 0; i < count; i++)
				decode_state(i);
			time = m->time;
			ready = false;
		}
		stats.mc++;
		for (i = 0; i < count; i++) {
			const level_pass_t &pass = run->passes[i];
			if (pass.light_map >= 0) {
				r_state_t::t_state_s &t = reg.state[i].t_state[pass.light_map];
				t.obj.map[0] = m->light_map;
				t.obj.handle = m->light_map->hw_data;
			}
			if (!ready || count > 1 || pass.light_map >= 0 && !take_light_map(pass.light_map, m->light_map)) {
				update_state(&reg.state[i], 9);
				ready = prepare(pass.has);
			}
			if (ready) {
				reg.inst = run->cshader->pass[i].s[SS_COLOR].code + 2;  // the one that asks for lamps, if there is one
				draw_mesh(mesh, pass);
			}
		}
	}
}

void render_device_t::play_packets(packets_run_t *run)
{
	unsigned int count = run->cshader->pass_count, i;
	static char room[sizeof(r_proto_t)] __attribute__((aligned(16)));
	r_proto_t *first = (r_proto_t *)room;

	begin_play(run);
	for (packet_mesh_t *m = run->first; m; m = m->next) {
		if (m->decode) {
			first->time = m->time;
			first->lmap_item = m->light_map;
			reg.proto = first;
			for (i = 0; i < count; i++)
				decode_state(i);
		}
		reg.proto = &m->proto;
		reg.vpacket = &m->packet;
		reg.ipacket = m->has_index ? &m->packet : 0;
		port_drawing.lamps = m->lamps;
		reg.current.s_state.vertex_ptr = reg.current.s_state.diffuse_ptr = reg.current.s_state.normal_ptr = reg.current.s_state.index_ptr = 0;
		reg.current.s_state.texcoord_ptr[0] = reg.current.s_state.texcoord_ptr[1] = 0;
		stats.mc++;
		if (!m->same)
			for (i = 0; i < count; i++) {
				reg.wstate = &reg.state[i];
				recache_v(i);
			}
		for (i = 0; i < count; i++) {
			update_state(&reg.state[i], 11);
			hw_flush();
			r_stream_free_all();
		}
		reg.imm_free_all();
	}
}

void render_device_t::play_show(show_step_t *s)
{
	finish_world();
	if (!straight) {
		gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
		gl.Viewport(0, 0, s->width, s->height);
		show(&frame, s->gamma);
	}
	if (s->controls)
		draw_controls(0, s->controls, s->height);
	port_gl_show(s->show, s->value);
	next_picture();
	wipe(s->clear_mask, s->clear_color);
	old_stats = stats;
	memset(&stats, 0, sizeof(stats));
}
