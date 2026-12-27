// unit: src/p3shared/r_ops.cpp
// replaces: static bool color_vertex(ireg_t *r)
// Port: which lights reach the packet is decided here, as in light_points; what they do to the vertices can be worked out by another thread (port_vertices).

// Place for the values. The points and normals go with them, unless the other thread makes them itself (the models): who knows how long the others stay
static char *vertices_later(void (*play)(char *), unsigned int size, unsigned int count, const vec3_t **points, const vec3_t **normals)
{
	const vec3_t **all[2] = { points, normals };
	unsigned int bytes = count * sizeof(vec3_t), total = size;
	bool copy[2];
	int i;
	for (i = 0; i < 2; i++) {
		copy[i] = *all[i] && !port_vertices_pending(*all[i]);
		total += copy[i] * bytes;
	}
	char *values = port_vertices(play, total);
	if (!values)
		return NULL;
	char *data = values + size;
	for (i = 0; i < 2; i++) {
		if (copy[i]) {
			memcpy(data, *all[i], bytes);
			*all[i] = (const vec3_t *)data;
			data += bytes;
		}
	}
	return values;
}

struct vertex_light_t {
	int opcode, count, mcount, lights;
	unsigned long *dst, *src;
	const vec3_t *points, *normals;
	matrix_t matrix;
	vec3_t center;
	light_e *light[16];
};

static void color_vertex_play(char *values)
{
	vertex_light_t *v = (vertex_light_t *)values;
	bool gen = v->opcode == OP_COLORGEN_AVERTEX || v->opcode == OP_COLORGEN_EVERTEX;
	unsigned long *light = gen ? v->dst : (unsigned long *)_alloca(v->mcount * sizeof(unsigned long));
	for (int i = 0; i < v->lights; i++)
		v->light[i]->luminate(light, i ? light : NULL, v->points, v->normals, v->count, v->matrix, v->center,
			v->opcode == OP_COLORGEN_EVERTEX ? LQ_VERTEX_EXACT : LQ_VERTEX_APPROX);
	if (gen)
		return;
	if (v->opcode == OP_COLORADD_EVERTEX || v->opcode == OP_COLORADD_AVERTEX)
		rgb_stream_add_noalpha(v->dst, v->src, light, v->mcount);
	else
		rgb_stream_scale(v->dst, v->src, light, v->mcount);
}

static bool color_vertex(ireg_t *r)
{
	r_stream_t *s = r->d_stream;
	vertex_light_t v;
	r->dyn_only = r->inst->arg[0].i != 0;
	s->hw = true;
	v.opcode = r->inst->opcode & 0xffff;
	v.count = s->count;
	v.mcount = s->mcount;
	v.dst = (unsigned long *)s->dst;
	v.src = (unsigned long *)s->src;
	v.points = (vec3_t *)r->v_stream->src;
	v.normals = (vec3_t *)r->n_stream->src;
	v.lights = 0;

	int limit = r->proto->ls_limit ? r->proto->ls_limit : 4;
	float radius;
	const vec3_t *center = r->vpacket->driver->bound(r->vpacket, r->proto, &radius);
	vec3_t position;
	v.center = *center;
	if (!(r->proto->flags & 1)) {
		v.matrix = *r->i_modelview;
		mult_point_matrixf(&position, center, r->modelview, 1, sizeof(vec3_t), sizeof(vec3_t));
	} else {
		position = *center;
		v.matrix = *rend_camera_matrix();
	}
	enum { MOST = sizeof(v.light) / sizeof(v.light[0]) };
	light_e **lights;
	int i, n;
	if (r->proto->flags & 0x20) {
		const vptrlist_t *list = r->vpacket->driver->custom_lights(r->vpacket, r->proto);
		for (const vptrlist_t::node_t *node = list->get_first(); node && v.lights < MOST; node = list->get_next(node)) {
			v.light[v.lights] = (light_e *)vptrlist_t::get_ptr(node);
			v.light[v.lights++]->get_world_pos();  // brings it up to date, as rend_get_light_set does with the others
		}
	} else if (!r->dyn_only) {
		n = rend_get_light_set(position, radius, &lights, limit, false);
		for (i = 0; i < n && v.lights < MOST; i++)
			v.light[v.lights++] = lights[i];
	}
	n = rend_get_light_set(position, radius, &lights, limit, true);
	for (i = 0; i < n && v.lights < MOST; i++)
		v.light[v.lights++] = lights[i];

	if (!v.lights) {
		switch (v.opcode) {
		case OP_COLORGEN_AVERTEX:
		case OP_COLORGEN_EVERTEX:
			v_memset32(v.dst, 0xff000000, v.count);
			return true;
		}
		if (port_vertices_pending(v.src))
			port_vertices_wait();
		if (v.opcode == OP_COLORADD_EVERTEX || v.opcode == OP_COLORADD_AVERTEX)
			mm_memcpy(v.dst, v.src, v.mcount * sizeof(unsigned long));
		else
			rgb_stream_scale_const(v.dst, v.src, 0xff000000, v.mcount);
		return true;
	}
	bool here = v.src == &s->color || v.dst == &s->color;  // those of the stream do not stay
	char *values = here ? NULL : vertices_later(color_vertex_play, sizeof(v), v.count, &v.points, &v.normals);
	if (values) {
		memcpy(values, &v, sizeof(v));
		port_vertices_writes(v.dst, v.mcount * sizeof(unsigned long));
	} else {
		if (here)
			port_vertices_wait();
		color_vertex_play((char *)&v);
	}
	return true;
}
// unit: src/p3shared/r_ops.cpp
// replaces: static bool uv_environment(ireg_t *r)
// Port: the same sums, perhaps in another thread (port_vertices).
struct vertex_environment_t {
	float *dst;
	const vec3_t *points, *normals;
	unsigned int count;
	matrix_t matrix;
};

static void uv_environment_play(char *values)
{
	vertex_environment_t *e = (vertex_environment_t *)values;
	float *dst = e->dst;
	unsigned int count = e->count;
	vec3_t *v = (vec3_t *)_alloca(count * sizeof(vec3_t));
	vec3_t *n = (vec3_t *)_alloca(count * sizeof(vec3_t));
	mult_point_matrixf(v, e->points, &e->matrix, count, sizeof(vec3_t), sizeof(vec3_t));
	mult_vector_matrixf(n, e->normals, &e->matrix, count, sizeof(vec3_t), sizeof(vec3_t));
	for (unsigned int i = count; i; i--) {
		vec3_normalize_fast(v, *v);
		float d = (*v ^ *n) * 2.0f;
		const vec3_t &b = *n;
		const vec3_t &a = *v++;
		n++;
		vec3_t t;
		t[0] = a[0] - b[0] * d;
		t[1] = a[1] - b[1] * d;
		t[2] = a[2] - b[2] * d + 1.0f;
		float length = sqrt_rgh(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]) * 2.0f;
		if (length == 0.0f) {
			dst[0] = 0.5f;
			dst[1] = 0.5f;
		} else {
			length = 1.0f / length;
			dst[0] = t[0] * length + 0.5f;
			dst[1] = t[1] * length + 0.5f;
		}
		dst += 2;
	}
}

static bool uv_environment(ireg_t *r)
{
	vertex_environment_t e;
	r->c_stream[r->layer]->hw = true;
	e.dst = (float *)r->c_stream[r->layer]->dst;
	e.points = (const vec3_t *)r->v_stream->src;
	e.normals = (const vec3_t *)r->n_stream->src;
	e.count = r->vpacket->driver->v_count(r->vpacket);
	mult_matrix_matrix_no(&e.matrix, *r->modelview, *rend_camera_matrix());
	mult_matrix_matrix_lo(&e.matrix, e.matrix, flip_z);
	char *values = vertices_later(uv_environment_play, sizeof(e), e.count, &e.points, &e.normals);
	if (values) {
		memcpy(values, &e, sizeof(e));
		port_vertices_writes(e.dst, e.count * 8);
	} else
		uv_environment_play((char *)&e);
	return true;
}
