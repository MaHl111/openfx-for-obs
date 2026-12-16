// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"

#include <math.h>

/* Layer Effects: drop shadow / outer glow, gradient overlay, inner shadow and outline from one distance
 * field of the source's shape (jump flooding, see sdf.effect). Every layer reads the original source, so
 * layers never shadow each other. */

enum { OUTLINE_OUTSIDE, OUTLINE_CENTER, OUTLINE_INSIDE };
/* Saved in settings and read by sdf.effect's gradient_t: append only. Across is for the outline only. */
enum { GRAD_ACROSS, GRAD_LINEAR, GRAD_REFLECTED, GRAD_RADIAL, GRAD_ANGLE, GRAD_DIAMOND };
static const char *grad_labels[] = {"LayerEffects.Gradient.Across",    "LayerEffects.Gradient.Linear",
				    "LayerEffects.Gradient.Reflected", "LayerEffects.Gradient.Radial",
				    "LayerEffects.Gradient.Angle",     "LayerEffects.Gradient.Diamond"};

struct gradient {
	int type;
	float angle; /* radians, 0 = left to right, counter-clockwise */
};

struct shadow_layer {
	bool on;
	uint32_t color;
	float opacity, soft, offset_x, offset_y, spread;
};

struct sdf {
	obs_source_t *self;
	gs_effect_t *effect;
	gs_texrender_t *src_tr, *flood_tr[2];
	bool knockout;
	struct shadow_layer outer, inner;
	bool outline_on, outline_gradient;
	int outline_position;
	uint32_t outline_color, outline_color2;
	float outline_opacity, outline_width, outline_soft;
	struct gradient outline_grad;
	bool overlay_on;
	uint32_t overlay_color, overlay_color2;
	float overlay_opacity;
	struct gradient overlay_grad;
};

static const char *sdf_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("LayerEffects");
}

static void key(char *buf, size_t n, const char *prefix, const char *name)
{
	snprintf(buf, n, "%s_%s", prefix, name);
}

/* Clamped: softness, offsets and widths set the padding, so huge values would mean huge textures. */
static void read_shadow(struct shadow_layer *l, obs_data_t *s, const char *prefix)
{
	char k[64];
	key(k, sizeof(k), prefix, "on");
	l->on = obs_data_get_bool(s, k);
	key(k, sizeof(k), prefix, "color");
	l->color = (uint32_t)obs_data_get_int(s, k);
	key(k, sizeof(k), prefix, "opacity");
	l->opacity = ofx_get_float(s, k, 0.0, 100.0) / 100.0f;
	key(k, sizeof(k), prefix, "softness");
	l->soft = ofx_get_float(s, k, 0.0, 128.0);
	key(k, sizeof(k), prefix, "offset_x");
	l->offset_x = ofx_get_float(s, k, -500.0, 500.0);
	key(k, sizeof(k), prefix, "offset_y");
	l->offset_y = ofx_get_float(s, k, -500.0, 500.0);
	key(k, sizeof(k), prefix, "spread");
	l->spread = ofx_get_float(s, k, 0.0, 100.0) / 100.0f;
}

static void read_gradient(struct gradient *g, obs_data_t *s, const char *prefix, int first)
{
	char k[64];
	key(k, sizeof(k), prefix, "gradient_type");
	long long type = obs_data_get_int(s, k);
	g->type = type >= first && type <= GRAD_DIAMOND ? (int)type : first;
	key(k, sizeof(k), prefix, "gradient_angle");
	g->angle = RAD(ofx_get_float(s, k, -180.0, 180.0));
}

static void sdf_update(void *data, obs_data_t *s)
{
	struct sdf *f = data;
	f->knockout = obs_data_get_bool(s, "knockout");
	read_shadow(&f->outer, s, "outer");
	read_shadow(&f->inner, s, "inner");
	f->outline_on = obs_data_get_bool(s, "outline_on");
	long long pos = obs_data_get_int(s, "outline_position");
	f->outline_position = pos >= OUTLINE_OUTSIDE && pos <= OUTLINE_INSIDE ? (int)pos : OUTLINE_OUTSIDE;
	f->outline_width = ofx_get_float(s, "outline_width", 0.0, 128.0);
	f->outline_soft = ofx_get_float(s, "outline_softness", 0.0, 32.0);
	f->outline_opacity = ofx_get_float(s, "outline_opacity", 0.0, 100.0) / 100.0f;
	f->outline_color = (uint32_t)obs_data_get_int(s, "outline_color");
	f->outline_gradient = obs_data_get_bool(s, "outline_gradient");
	f->outline_color2 = (uint32_t)obs_data_get_int(s, "outline_color2");
	read_gradient(&f->outline_grad, s, "outline", GRAD_ACROSS);
	f->overlay_on = obs_data_get_bool(s, "overlay_on");
	f->overlay_color = (uint32_t)obs_data_get_int(s, "overlay_color");
	f->overlay_color2 = (uint32_t)obs_data_get_int(s, "overlay_color2");
	f->overlay_opacity = ofx_get_float(s, "overlay_opacity", 0.0, 100.0) / 100.0f;
	read_gradient(&f->overlay_grad, s, "overlay", GRAD_LINEAR);
}

static void *sdf_create(obs_data_t *settings, obs_source_t *source)
{
	struct sdf *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/sdf.effect");
	f->src_tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	/* Seed offsets are whole pixels, exact in half floats: half the memory of RGBA32F. */
	f->flood_tr[0] = gs_texrender_create(GS_RGBA16F, GS_ZS_NONE);
	f->flood_tr[1] = gs_texrender_create(GS_RGBA16F, GS_ZS_NONE);
	obs_leave_graphics();
	sdf_update(f, settings);
	return f;
}

static void sdf_destroy(void *data)
{
	struct sdf *f = data;
	obs_enter_graphics();
	gs_effect_destroy(f->effect);
	gs_texrender_destroy(f->src_tr);
	gs_texrender_destroy(f->flood_tr[0]);
	gs_texrender_destroy(f->flood_tr[1]);
	obs_leave_graphics();
	bfree(f);
}

static void shadow_defaults(obs_data_t *s, const char *prefix, bool on, double offset)
{
	char k[64];
	key(k, sizeof(k), prefix, "on");
	obs_data_set_default_bool(s, k, on);
	key(k, sizeof(k), prefix, "color");
	obs_data_set_default_int(s, k, 0xC0000000); /* ABGR: 75% black */
	key(k, sizeof(k), prefix, "opacity");
	obs_data_set_default_double(s, k, 100.0);
	key(k, sizeof(k), prefix, "softness");
	obs_data_set_default_double(s, k, 10.0);
	key(k, sizeof(k), prefix, "offset_x");
	obs_data_set_default_double(s, k, offset);
	key(k, sizeof(k), prefix, "offset_y");
	obs_data_set_default_double(s, k, offset);
}

static void sdf_defaults(obs_data_t *s)
{
	shadow_defaults(s, "outer", true, 8.0);
	shadow_defaults(s, "inner", false, 4.0);
	obs_data_set_default_double(s, "outline_width", 4.0);
	obs_data_set_default_double(s, "outline_opacity", 100.0);
	obs_data_set_default_int(s, "outline_color", 0xFFFFFFFF);
	obs_data_set_default_int(s, "outline_color2", 0xFF000000);
	obs_data_set_default_int(s, "outline_gradient_type", GRAD_ACROSS);
	obs_data_set_default_double(s, "outline_gradient_angle", 90.0);
	obs_data_set_default_int(s, "overlay_color", 0xFFFFFFFF);
	obs_data_set_default_int(s, "overlay_color2", 0x00FFFFFF); /* white fading to nothing (alpha 0) */
	obs_data_set_default_double(s, "overlay_opacity", 100.0);
	obs_data_set_default_int(s, "overlay_gradient_type", GRAD_LINEAR);
	obs_data_set_default_double(s, "overlay_gradient_angle", 90.0);
}

static void slider(obs_properties_t *g, const char *prefix, const char *name, const char *label, double min, double max,
		   const char *suffix)
{
	char k[64];
	key(k, sizeof(k), prefix, name);
	obs_property_float_set_suffix(obs_properties_add_float_slider(g, k, obs_module_text(label), min, max, 0.1),
				      suffix);
}

static void add_shadow(obs_properties_t *p, const char *prefix, const char *label)
{
	obs_properties_t *g = obs_properties_create();
	char k[64];
	key(k, sizeof(k), prefix, "color");
	obs_properties_add_color_alpha(g, k, obs_module_text("LayerEffects.Color"));
	slider(g, prefix, "opacity", "LayerEffects.Opacity", 0, 100, " %");
	slider(g, prefix, "softness", "LayerEffects.Softness", 0, 128, " px");
	slider(g, prefix, "offset_x", "LayerEffects.OffsetX", -500, 500, " px");
	slider(g, prefix, "offset_y", "LayerEffects.OffsetY", -500, 500, " px");
	slider(g, prefix, "spread", "LayerEffects.Spread", 0, 100, " %");
	key(k, sizeof(k), prefix, "on");
	obs_properties_add_group(p, k, obs_module_text(label), OBS_GROUP_CHECKABLE, g);
}

static bool uses_angle(obs_data_t *s, const char *type_key)
{
	long long type = obs_data_get_int(s, type_key);
	return type == GRAD_LINEAR || type == GRAD_REFLECTED || type == GRAD_ANGLE;
}

static bool gradient_changed(obs_properties_t *props, obs_property_t *unused, obs_data_t *s)
{
	UNUSED_PARAMETER(unused);
	bool on = obs_data_get_bool(s, "outline_gradient");
	obs_property_set_visible(obs_properties_get(props, "outline_color2"), on);
	obs_property_set_visible(obs_properties_get(props, "outline_gradient_type"), on);
	obs_property_set_visible(obs_properties_get(props, "outline_gradient_angle"),
				 on && uses_angle(s, "outline_gradient_type"));
	obs_property_set_visible(obs_properties_get(props, "overlay_gradient_angle"),
				 uses_angle(s, "overlay_gradient_type"));
	return true;
}

static void add_gradient(obs_properties_t *g, const char *prefix, int first)
{
	char k[64];
	key(k, sizeof(k), prefix, "gradient_type");
	obs_property_t *type = obs_properties_add_list(g, k, obs_module_text("LayerEffects.GradientType"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	for (int i = first; i <= GRAD_DIAMOND; i++)
		obs_property_list_add_int(type, obs_module_text(grad_labels[i]), i);
	obs_property_set_modified_callback(type, gradient_changed);
	slider(g, prefix, "gradient_angle", "LayerEffects.Angle", -180, 180, "°");
}

static obs_properties_t *sdf_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_properties_add_bool(p, "knockout", obs_module_text("LayerEffects.Knockout"));

	obs_properties_t *g = obs_properties_create();
	obs_property_t *pos = obs_properties_add_list(g, "outline_position", obs_module_text("LayerEffects.Position"),
						      OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(pos, obs_module_text("LayerEffects.Position.Outside"), OUTLINE_OUTSIDE);
	obs_property_list_add_int(pos, obs_module_text("LayerEffects.Position.Center"), OUTLINE_CENTER);
	obs_property_list_add_int(pos, obs_module_text("LayerEffects.Position.Inside"), OUTLINE_INSIDE);
	slider(g, "outline", "width", "LayerEffects.Width", 0, 128, " px");
	slider(g, "outline", "softness", "LayerEffects.Softness", 0, 32, " px");
	obs_properties_add_color_alpha(g, "outline_color", obs_module_text("LayerEffects.Color"));
	obs_property_set_modified_callback(obs_properties_add_bool(g, "outline_gradient",
								   obs_module_text("LayerEffects.Gradient")),
					   gradient_changed);
	obs_properties_add_color_alpha(g, "outline_color2", obs_module_text("LayerEffects.Color2"));
	add_gradient(g, "outline", GRAD_ACROSS);
	slider(g, "outline", "opacity", "LayerEffects.Opacity", 0, 100, " %");
	obs_properties_add_group(p, "outline_on", obs_module_text("LayerEffects.Outline"), OBS_GROUP_CHECKABLE, g);

	add_shadow(p, "inner", "LayerEffects.InnerShadow");

	g = obs_properties_create();
	add_gradient(g, "overlay", GRAD_LINEAR);
	obs_properties_add_color_alpha(g, "overlay_color", obs_module_text("LayerEffects.StartColor"));
	obs_properties_add_color_alpha(g, "overlay_color2", obs_module_text("LayerEffects.EndColor"));
	slider(g, "overlay", "opacity", "LayerEffects.Opacity", 0, 100, " %");
	obs_properties_add_group(p, "overlay_on", obs_module_text("LayerEffects.Overlay"), OBS_GROUP_CHECKABLE, g);

	add_shadow(p, "outer", "LayerEffects.OuterShadow");
	return p;
}

/* The outline's band in signed distance (negative = inside the shape). */
static void outline_band(const struct sdf *f, float *lo, float *hi)
{
	float w = f->outline_width;
	*lo = f->outline_position == OUTLINE_OUTSIDE ? 0.0f : f->outline_position == OUTLINE_CENTER ? -w * 0.5f : -w;
	*hi = *lo + w;
}

static bool outline_visible(const struct sdf *f)
{
	return f->outline_on && f->outline_width > 0.0f && f->outline_opacity > 0.0f;
}

/* How far outer layers reach past the source on each side, and how far the distance field must look. */
static void sdf_padding(const struct sdf *f, uint32_t pad[4], float *range)
{
	float l = 0.0f, t = 0.0f, r = 0.0f, b = 0.0f, need = 1.0f;
	if (f->outer.on) {
		float reach = f->outer.soft + 1.0f;
		l = reach + fmaxf(-f->outer.offset_x, 0.0f);
		r = reach + fmaxf(f->outer.offset_x, 0.0f);
		t = reach + fmaxf(-f->outer.offset_y, 0.0f);
		b = reach + fmaxf(f->outer.offset_y, 0.0f);
		need = fmaxf(need, reach);
	}
	if (f->inner.on)
		need = fmaxf(need, f->inner.soft + 1.0f);
	if (outline_visible(f)) {
		float lo, hi;
		outline_band(f, &lo, &hi);
		float reach = hi + f->outline_soft * 0.5f + 1.0f;
		l = fmaxf(l, reach);
		r = fmaxf(r, reach);
		t = fmaxf(t, reach);
		b = fmaxf(b, reach);
		need = fmaxf(need, fmaxf(reach, -lo + f->outline_soft * 0.5f + 1.0f));
	}
	pad[0] = (uint32_t)ceilf(l);
	pad[1] = (uint32_t)ceilf(t);
	pad[2] = (uint32_t)ceilf(r);
	pad[3] = (uint32_t)ceilf(b);
	*range = need;
}

static uint32_t sdf_width(void *data)
{
	struct sdf *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0, pad[4];
	float range;
	sdf_padding(f, pad, &range);
	return w ? w + pad[0] + pad[2] : 0;
}

static uint32_t sdf_height(void *data)
{
	struct sdf *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t h = target ? obs_source_get_base_height(target) : 0, pad[4];
	float range;
	sdf_padding(f, pad, &range);
	return h ? h + pad[1] + pad[3] : 0;
}

/* A distance field pass: plain values, so no sRGB conversion on read or write. */
static bool flood_pass(struct sdf *f, gs_texrender_t *tr, const char *tech, gs_texture_t *in, const char *in_param,
		       uint32_t w, uint32_t h, float step)
{
	if (!ofx_pass_begin(tr, w, h))
		return false;
	const bool prev = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(false);
	struct vec2 size;
	vec2_set(&size, (float)w, (float)h);
	gs_effect_set_texture(gs_effect_get_param_by_name(f->effect, in_param), in);
	gs_effect_set_vec2(gs_effect_get_param_by_name(f->effect, "size"), &size);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "step_px"), step);
	while (gs_effect_loop(f->effect, tech))
		gs_draw_sprite(in, 0, w, h);
	gs_enable_framebuffer_srgb(prev);
	ofx_pass_end(tr);
	return true;
}

static void set_color(gs_effect_t *e, const char *name, uint32_t rgba, float opacity)
{
	struct vec4 c;
	if (gs_get_linear_srgb())
		vec4_from_rgba_srgb(&c, rgba);
	else
		vec4_from_rgba(&c, rgba);
	c.w *= opacity;
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, name), &c);
}

/* Gradient direction as a unit vector in pixel space (y down), so the angle reads counter-clockwise on screen. */
static void set_gradient(gs_effect_t *e, const char *prefix, const struct gradient *g)
{
	char k[64];
	struct vec2 dir;
	vec2_set(&dir, cosf(g->angle), -sinf(g->angle));
	key(k, sizeof(k), prefix, "gtype");
	gs_effect_set_float(gs_effect_get_param_by_name(e, k), (float)g->type);
	key(k, sizeof(k), prefix, "gdir");
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, k), &dir);
}

static void set_shadow(gs_effect_t *e, const char *prefix, const struct shadow_layer *l)
{
	char k[64];
	struct vec2 off;
	vec2_set(&off, l->offset_x, l->offset_y);
	key(k, sizeof(k), prefix, "color");
	set_color(e, k, l->color, l->on ? l->opacity : 0.0f);
	key(k, sizeof(k), prefix, "offset");
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, k), &off);
	key(k, sizeof(k), prefix, "soft");
	gs_effect_set_float(gs_effect_get_param_by_name(e, k), l->soft);
	key(k, sizeof(k), prefix, "spread");
	gs_effect_set_float(gs_effect_get_param_by_name(e, k), l->spread);
}

static void sdf_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct sdf *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	const uint32_t sw = target ? obs_source_get_base_width(target) : 0;
	const uint32_t sh = target ? obs_source_get_base_height(target) : 0;
	const bool any = f->knockout || f->outer.on || f->inner.on || f->overlay_on || outline_visible(f);
	if (!f->effect || !sw || !sh || !any) { /* nothing to add: pass the source through (padding is 0 then) */
		obs_source_skip_video_filter(f->self);
		return;
	}
	uint32_t pad[4];
	float range;
	sdf_padding(f, pad, &range);
	const uint32_t w = sw + pad[0] + pad[2], h = sh + pad[1] + pad[3];
	gs_effect_t *e = f->effect;

	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;
	if (!ofx_pass_begin(f->src_tr, w, h))
		return;
	gs_matrix_push();
	gs_matrix_translate3f((float)pad[0], (float)pad[1], 0.0f);
	obs_source_process_filter_end(f->self, obs_get_base_effect(OBS_EFFECT_DEFAULT), sw, sh);
	gs_matrix_pop();
	ofx_pass_end(f->src_tr);
	gs_texture_t *src = gs_texrender_get_texture(f->src_tr);

	/* Jump flood: steps from the largest power of two below the range down to 1, then one more step of 1,
	 * which fixes most of the rare wrong seeds plain jump flooding leaves. */
	int cur = 0;
	if (!flood_pass(f, f->flood_tr[cur], "Seed", src, "image", w, h, 0.0f))
		return;
	float step = 1.0f;
	while (step * 2.0f < range)
		step *= 2.0f;
	for (; step >= 0.5f; step *= 0.5f) {
		gs_texture_t *in = gs_texrender_get_texture(f->flood_tr[cur]);
		cur ^= 1;
		if (!flood_pass(f, f->flood_tr[cur], "Flood", in, "sdf", w, h, fmaxf(step, 1.0f)))
			return;
	}

	struct vec2 size;
	vec2_set(&size, (float)w, (float)h);
	struct vec4 rect;
	vec4_set(&rect, (float)pad[0], (float)pad[1], (float)(pad[0] + sw), (float)(pad[1] + sh));
	float lo, hi;
	outline_band(f, &lo, &hi);
	/* Outside strokes go under the source and reach a little under its edge, so the source's own anti-aliased
	 * edge sits on the stroke instead of leaving a seam. Only a little: translucent parts of the source must not
	 * show the stroke color through. Not when the source is hidden: then the stroke must start at the edge. */
	const bool behind = f->outline_position == OUTLINE_OUTSIDE && !f->knockout;
	const float under = -(f->outline_soft * 0.5f + 2.0f);

	gs_effect_set_texture(gs_effect_get_param_by_name(e, "sdf"), gs_texrender_get_texture(f->flood_tr[cur]));
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, "size"), &size);
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, "src_rect"), &rect);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "knockout"), f->knockout ? 1.0f : 0.0f);
	set_shadow(e, "outer", &f->outer);
	set_shadow(e, "inner", &f->inner);
	const float outline_alpha = outline_visible(f) ? f->outline_opacity : 0.0f;
	set_color(e, "outline_color", f->outline_color, outline_alpha);
	set_color(e, "outline_color2", f->outline_gradient ? f->outline_color2 : f->outline_color, outline_alpha);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "outline_lo"), behind ? under : lo);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "outline_hi"), hi);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "outline_band_lo"), lo);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "outline_soft"), f->outline_soft);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "outline_behind"), behind ? 1.0f : 0.0f);
	set_gradient(e, "outline", &f->outline_grad);
	const float overlay_alpha = f->overlay_on ? f->overlay_opacity : 0.0f;
	set_color(e, "overlay_color", f->overlay_color, overlay_alpha);
	set_color(e, "overlay_color2", f->overlay_color2, overlay_alpha);
	set_gradient(e, "overlay", &f->overlay_grad);
	ofx_draw(src, e, "Composite", w, h);
}

struct obs_source_info ofx_sdf = {
	.id = "ofx_sdf",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = sdf_name,
	.create = sdf_create,
	.destroy = sdf_destroy,
	.update = sdf_update,
	.get_defaults = sdf_defaults,
	.get_properties = sdf_properties,
	.get_width = sdf_width,
	.get_height = sdf_height,
	.video_render = sdf_render,
};
