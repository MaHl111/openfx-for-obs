// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"

#include <math.h>

/* Drop shadow / glow from the source's alpha. Glow = zero offset + bright color + spread.
 * shortcut: blurred alpha instead of a true signed distance field (StreamFX SDF); upgrade to
 * jump-flood SDF if hard-edged outlines or very large spreads are needed. */
struct shadow {
	obs_source_t *self;
	gs_effect_t *effect;
	gs_texrender_t *src_tr, *blur_tr;
	bool inner;
	uint32_t color;
	float radius, offset_x, offset_y, spread;
};

static const char *shadow_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Shadow");
}

static void shadow_update(void *data, obs_data_t *s)
{
	struct shadow *f = data;
	f->inner = obs_data_get_int(s, "mode") == 1;
	f->color = (uint32_t)obs_data_get_int(s, "color");
	/* Clamped: radius and offsets set the output size, so huge values would mean huge textures. */
	f->radius = ofx_get_float(s, "radius", 0.0, 128.0);
	f->offset_x = ofx_get_float(s, "offset_x", -500.0, 500.0);
	f->offset_y = ofx_get_float(s, "offset_y", -500.0, 500.0);
	f->spread = ofx_get_float(s, "spread", 0.0, 1000.0) / 100.0f;
}

/* An outer shadow reaches past the source by the blur radius plus the offset, so the output grows by that
 * on each side and the source moves in by left/top. An inner shadow stays inside the source. */
static void shadow_padding(const struct shadow *f, uint32_t *left, uint32_t *top, uint32_t *right, uint32_t *bottom)
{
	float r = f->inner ? 0.0f : f->radius;
	float ox = f->inner ? 0.0f : f->offset_x, oy = f->inner ? 0.0f : f->offset_y;
	*left = (uint32_t)ceilf(r + fmaxf(-ox, 0.0f));
	*right = (uint32_t)ceilf(r + fmaxf(ox, 0.0f));
	*top = (uint32_t)ceilf(r + fmaxf(-oy, 0.0f));
	*bottom = (uint32_t)ceilf(r + fmaxf(oy, 0.0f));
}

static uint32_t shadow_width(void *data)
{
	struct shadow *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0, l, t, r, b;
	shadow_padding(f, &l, &t, &r, &b);
	return w ? w + l + r : 0;
}

static uint32_t shadow_height(void *data)
{
	struct shadow *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t h = target ? obs_source_get_base_height(target) : 0, l, t, r, b;
	shadow_padding(f, &l, &t, &r, &b);
	return h ? h + t + b : 0;
}

static void *shadow_create(obs_data_t *settings, obs_source_t *source)
{
	struct shadow *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/blur.effect");
	f->src_tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	f->blur_tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	shadow_update(f, settings);
	return f;
}

static void shadow_destroy(void *data)
{
	struct shadow *f = data;
	obs_enter_graphics();
	gs_effect_destroy(f->effect);
	gs_texrender_destroy(f->src_tr);
	gs_texrender_destroy(f->blur_tr);
	obs_leave_graphics();
	bfree(f);
}

static void shadow_defaults(obs_data_t *s)
{
	obs_data_set_default_int(s, "mode", 0);
	obs_data_set_default_int(s, "color", 0xC0000000); /* ABGR: 75% black */
	obs_data_set_default_double(s, "radius", 10.0);
	obs_data_set_default_double(s, "offset_x", 8.0);
	obs_data_set_default_double(s, "offset_y", 8.0);
}

static obs_properties_t *shadow_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_property_t *mode = obs_properties_add_list(p, "mode", obs_module_text("Shadow.Mode"), OBS_COMBO_TYPE_LIST,
						       OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(mode, obs_module_text("Shadow.Mode.Outer"), 0);
	obs_property_list_add_int(mode, obs_module_text("Shadow.Mode.Inner"), 1);
	obs_properties_add_color_alpha(p, "color", obs_module_text("Shadow.Color"));
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "radius", obs_module_text("Shadow.Radius"), 0.0, 128.0, 0.1), " px");
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "offset_x", obs_module_text("Shadow.OffsetX"),
								      -500, 500, 0.1),
				      " px");
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "offset_y", obs_module_text("Shadow.OffsetY"),
								      -500, 500, 0.1),
				      " px");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "spread", obs_module_text("Shadow.Spread"), 0, 1000, 0.1), " %");
	return p;
}

static void shadow_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct shadow *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0;
	uint32_t h = target ? obs_source_get_base_height(target) : 0;
	if (!f->effect || !w || !h) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	gs_effect_t *def = obs_get_base_effect(OBS_EFFECT_DEFAULT);
	gs_effect_t *e = f->effect;
	uint32_t l, t, r, b;
	shadow_padding(f, &l, &t, &r, &b);
	const uint32_t sw = w, sh = h; /* source size; from here on w x h is the padded output */
	w += l + r;
	h += t + b;

	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;
	if (!ofx_pass_begin(f->src_tr, w, h))
		return;
	gs_matrix_push();
	gs_matrix_translate3f((float)l, (float)t, 0.0f);
	obs_source_process_filter_end(f->self, def, sw, sh);
	gs_matrix_pop();
	ofx_pass_end(f->src_tr);
	gs_texture_t *src = gs_texrender_get_texture(f->src_tr);

	if (!ofx_pass_begin(f->blur_tr, w, h))
		return;
	ofx_blur_params(e, f->radius, true, false, 1.0f / (float)w, 0.0f);
	ofx_draw(src, e, "Horizontal", w, h);
	ofx_pass_end(f->blur_tr);

	struct vec4 color;
	if (gs_get_linear_srgb())
		vec4_from_rgba_srgb(&color, f->color);
	else
		vec4_from_rgba(&color, f->color);
	struct vec2 v;
	ofx_blur_params(e, f->radius, true, false, 0.0f, 1.0f / (float)h);
	vec2_set(&v, f->offset_x / (float)w, f->offset_y / (float)h);
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, "shadow_offset"), &v);
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, "shadow_color"), &color);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "spread"), f->spread);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "inner"), f->inner ? 1.0f : 0.0f);
	gs_eparam_t *source = gs_effect_get_param_by_name(e, "source");
	if (gs_get_linear_srgb())
		gs_effect_set_texture_srgb(source, src);
	else
		gs_effect_set_texture(source, src);
	ofx_draw(gs_texrender_get_texture(f->blur_tr), e, "Shadow", w, h);
}

struct obs_source_info ofx_shadow = {
	.id = "ofx_shadow",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = shadow_name,
	.create = shadow_create,
	.destroy = shadow_destroy,
	.update = shadow_update,
	.get_defaults = shadow_defaults,
	.get_properties = shadow_properties,
	.get_width = shadow_width,
	.get_height = shadow_height,
	.video_render = shadow_render,
};
