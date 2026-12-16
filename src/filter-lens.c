// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"

#include <math.h>

/* Values are saved in scene files: append new types, never reorder. */
enum lens_type { LENS_FISHEYE, LENS_DISTORTION, LENS_CRT, LENS_PINHOLE, LENS_ALL = -1 };

/* Group 0 is the top level. The others are Retro Screen (CRT) only; checkable ones switch their part off. */
enum { G_TOP, G_SCREEN, G_SCANLINES, G_MASK, G_GLOW, G_ANIM, GROUPS };
static const struct lens_group {
	const char *key, *label;
	bool checkable, on;
} groups[GROUPS] = {
	[G_SCREEN] = {"group_screen", "Lens.Screen", false, true},
	[G_SCANLINES] = {"scanlines_on", "Lens.Scanlines", true, true},
	[G_MASK] = {"mask_on", "Lens.Mask", true, true},
	[G_GLOW] = {"glow_on", "Lens.Glow", true, true},
	[G_ANIM] = {"animation_on", "Lens.Animation", true, false},
};

/* Every slider. The key is also the shader uniform; scale converts to shader units; off is the neutral value
 * (in slider units) used when the slider's type isn't selected or its group is switched off. */
enum {
	P_FOV,
	P_AMOUNT,
	P_SOFTNESS,
	P_FALLOFF,
	P_ZOOM,
	P_ABERRATION,
	P_VIGNETTE,
	P_CURVATURE,
	P_CORNER,
	P_BRIGHTNESS,
	P_SCANLINES,
	P_LINE_SIZE,
	P_MASK,
	P_MASK_SIZE,
	P_GLOW,
	P_GLOW_RADIUS,
	P_FLICKER,
	P_GRAIN,
	P_ROLL,
	PARAMS
};
static const struct lens_param {
	const char *key, *label, *suffix;
	double min, max, step, def, scale, off;
	int type, group;
} params[PARAMS] = {
	[P_FOV] = {"fov", "Lens.FOV", "°", 1, 170, 0.1, 150, M_PI / 360.0, 0, LENS_FISHEYE, G_TOP},
	[P_AMOUNT] = {"amount", "Lens.Amount", " %", -100, 100, 0.1, 30, 0.01, 0, LENS_DISTORTION, G_TOP},
	[P_SOFTNESS] = {"softness", "Lens.Softness", " px", 0, 32, 0.1, 2, 1, 0, LENS_PINHOLE, G_TOP},
	[P_FALLOFF] = {"falloff", "Lens.Falloff", "°", 1, 170, 0.1, 110, M_PI / 360.0, 0, LENS_PINHOLE, G_TOP},
	[P_ZOOM] = {"zoom", "Lens.Zoom", " %", 25, 400, 0.1, 100, 0.01, 100, LENS_ALL, G_TOP},
	[P_ABERRATION] = {"aberration", "Lens.Aberration", " px", 0, 20, 0.1, 1, 1, 0, LENS_ALL, G_TOP},
	[P_VIGNETTE] = {"vignette", "Lens.Vignette", " %", 0, 100, 0.1, 30, 0.01, 0, LENS_ALL, G_TOP},
	[P_CURVATURE] = {"curvature", "Lens.Curvature", " %", 0, 100, 0.1, 20, 0.01, 0, LENS_CRT, G_SCREEN},
	[P_CORNER] = {"corner", "Lens.Corner", " %", 0, 100, 0.1, 8, 0.01, 0, LENS_CRT, G_SCREEN},
	[P_BRIGHTNESS] = {"brightness", "Lens.Brightness", " %", 50, 300, 0.1, 130, 0.01, 100, LENS_CRT, G_SCREEN},
	[P_SCANLINES] = {"scanlines", "Lens.Strength", " %", 0, 100, 0.1, 50, 0.01, 0, LENS_CRT, G_SCANLINES},
	[P_LINE_SIZE] = {"line_size", "Lens.Size", " px", 1, 16, 0.1, 3, 1, 3, LENS_CRT, G_SCANLINES},
	[P_MASK] = {"mask", "Lens.Strength", " %", 0, 100, 0.1, 30, 0.01, 0, LENS_CRT, G_MASK},
	[P_MASK_SIZE] = {"mask_size", "Lens.Size", " px", 1, 8, 0.1, 1, 1, 1, LENS_CRT, G_MASK},
	[P_GLOW] = {"glow", "Lens.Strength", " %", 0, 200, 0.1, 30, 0.01, 0, LENS_CRT, G_GLOW},
	[P_GLOW_RADIUS] = {"glow_radius", "Lens.Radius", " px", 1, 64, 0.1, 8, 1, 8, LENS_CRT, G_GLOW},
	[P_FLICKER] = {"flicker", "Lens.Flicker", " %", 0, 100, 0.1, 20, 0.01, 0, LENS_CRT, G_ANIM},
	[P_GRAIN] = {"grain", "Lens.Grain", " %", 0, 100, 0.1, 15, 0.01, 0, LENS_CRT, G_ANIM},
	[P_ROLL] = {"roll", "Lens.Roll", " %", 0, 100, 0.1, 30, 0.01, 0, LENS_CRT, G_ANIM},
};

struct lens {
	obs_source_t *self;
	gs_effect_t *effect, *blur;
	gs_texrender_t *src_tr, *blur_tr, *glow_tr; /* only while glow or softness is on, see lens_render */
	gs_texture_t *dummy;
	float values[PARAMS];
	float mask_type, elapsed;
};

static const char *lens_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Lens");
}

static void lens_update(void *data, obs_data_t *s)
{
	struct lens *f = data;
	long long type = obs_data_get_int(s, "type");
	if (type < LENS_FISHEYE || type > LENS_PINHOLE)
		type = LENS_FISHEYE;
	for (size_t i = 0; i < PARAMS; i++) {
		const struct lens_param *p = &params[i];
		const struct lens_group *g = &groups[p->group];
		bool active = (p->type == LENS_ALL || p->type == type) &&
			      (!g->checkable || obs_data_get_bool(s, g->key));
		f->values[i] = (active ? ofx_get_float(s, p->key, p->min, p->max) : (float)p->off) * (float)p->scale;
	}
	long long mask_type = obs_data_get_int(s, "mask_type");
	f->mask_type = mask_type >= 0 && mask_type <= 2 ? (float)mask_type : 0.0f;
}

static void *lens_create(obs_data_t *settings, obs_source_t *source)
{
	struct lens *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/lens.effect");
	f->blur = ofx_load_effect("effects/blur.effect");
	const uint8_t black[4] = {0};
	const uint8_t *planes[] = {black};
	f->dummy = gs_texture_create(1, 1, GS_RGBA, 1, planes, 0);
	obs_leave_graphics();
	lens_update(f, settings);
	return f;
}

static void lens_destroy(void *data)
{
	struct lens *f = data;
	obs_enter_graphics();
	gs_effect_destroy(f->effect);
	gs_effect_destroy(f->blur);
	gs_texrender_destroy(f->src_tr);
	gs_texrender_destroy(f->blur_tr);
	gs_texrender_destroy(f->glow_tr);
	gs_texture_destroy(f->dummy);
	obs_leave_graphics();
	bfree(f);
}

static void lens_defaults(obs_data_t *s)
{
	obs_data_set_default_int(s, "type", LENS_FISHEYE);
	obs_data_set_default_int(s, "mask_type", 0);
	for (size_t i = 0; i < PARAMS; i++)
		obs_data_set_default_double(s, params[i].key, params[i].def);
	for (size_t g = 1; g < GROUPS; g++)
		if (groups[g].checkable)
			obs_data_set_default_bool(s, groups[g].key, groups[g].on);
}

static bool lens_type_changed(obs_properties_t *props, obs_property_t *unused, obs_data_t *s)
{
	UNUSED_PARAMETER(unused);
	long long type = obs_data_get_int(s, "type");
	for (size_t i = 0; i < PARAMS; i++)
		if (params[i].group == G_TOP)
			obs_property_set_visible(obs_properties_get(props, params[i].key),
						 params[i].type == LENS_ALL || params[i].type == type);
	for (size_t g = 1; g < GROUPS; g++)
		obs_property_set_visible(obs_properties_get(props, groups[g].key), type == LENS_CRT);
	return true;
}

static obs_properties_t *lens_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *gp[GROUPS];
	for (size_t g = 0; g < GROUPS; g++)
		gp[g] = obs_properties_create();
	obs_properties_t *p = gp[G_TOP];

	obs_property_t *type = obs_properties_add_list(p, "type", obs_module_text("Lens.Type"), OBS_COMBO_TYPE_LIST,
						       OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(type, obs_module_text("Lens.Type.Fisheye"), LENS_FISHEYE);
	obs_property_list_add_int(type, obs_module_text("Lens.Type.Distortion"), LENS_DISTORTION);
	obs_property_list_add_int(type, obs_module_text("Lens.Type.CRT"), LENS_CRT);
	obs_property_list_add_int(type, obs_module_text("Lens.Type.Pinhole"), LENS_PINHOLE);
	obs_property_set_modified_callback(type, lens_type_changed);

	obs_property_t *mask = obs_properties_add_list(gp[G_MASK], "mask_type", obs_module_text("Lens.MaskType"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(mask, obs_module_text("Lens.MaskType.Grille"), 0);
	obs_property_list_add_int(mask, obs_module_text("Lens.MaskType.Slot"), 1);
	obs_property_list_add_int(mask, obs_module_text("Lens.MaskType.Dot"), 2);

	for (size_t i = 0; i < PARAMS; i++)
		obs_property_float_set_suffix(obs_properties_add_float_slider(gp[params[i].group], params[i].key,
									      obs_module_text(params[i].label),
									      params[i].min, params[i].max,
									      params[i].step),
					      params[i].suffix);
	for (size_t g = 1; g < GROUPS; g++)
		obs_properties_add_group(p, groups[g].key, obs_module_text(groups[g].label),
					 groups[g].checkable ? OBS_GROUP_CHECKABLE : OBS_GROUP_NORMAL, gp[g]);
	return p;
}

static void lens_tick(void *data, float seconds)
{
	struct lens *f = data;
	f->elapsed = fmodf(f->elapsed + seconds, 1000.0f); /* keeps float precision; a multiple of the 10 s roll */
}

static void set_texture(gs_effect_t *e, const char *name, gs_texture_t *tex)
{
	gs_eparam_t *param = gs_effect_get_param_by_name(e, name);
	if (gs_get_linear_srgb())
		gs_effect_set_texture_srgb(param, tex);
	else
		gs_effect_set_texture(param, tex);
}

static void lens_params(struct lens *f, uint32_t w, uint32_t h, gs_texture_t *blurred)
{
	gs_effect_t *e = f->effect;
	struct vec2 size;
	vec2_set(&size, (float)w, (float)h);
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, "size"), &size);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "elapsed"), f->elapsed);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "mask_type"), f->mask_type);
	for (size_t i = 0; i < PARAMS; i++)
		if (i != P_GLOW_RADIUS) /* used by the blur passes, not a lens.effect uniform */
			gs_effect_set_float(gs_effect_get_param_by_name(e, params[i].key), f->values[i]);
	set_texture(e, "blur_tex", blurred);
}

static gs_texrender_t *texrender(gs_texrender_t **tr)
{
	if (!*tr)
		*tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	return *tr;
}

static void lens_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct lens *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0;
	uint32_t h = target ? obs_source_get_base_height(target) : 0;
	if (!f->effect || !f->dummy || !w || !h) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	/* No direct rendering: distortion samples away from the pixel being drawn. */
	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;

	/* Glow (CRT) or softness (pinhole), never both: different types. */
	float radius = f->values[P_GLOW] > 0.0f ? f->values[P_GLOW_RADIUS] : f->values[P_SOFTNESS];
	if (radius <= 0.0f || !f->blur) {
		/* Draw straight from libobs' copy of the source; free our textures, they're only needed for blur. */
		gs_texrender_destroy(f->src_tr);
		gs_texrender_destroy(f->blur_tr);
		gs_texrender_destroy(f->glow_tr);
		f->src_tr = f->blur_tr = f->glow_tr = NULL;
		lens_params(f, w, h, f->dummy); /* the shader ignores blur_tex then, but it must be bound */
		obs_source_process_filter_end(f->self, f->effect, w, h);
		return;
	}

	/* Blur needs the source as a texture of our own: copy it, blur it, then draw the lens from the copy. */
	if (!ofx_pass_begin(texrender(&f->src_tr), w, h))
		return;
	obs_source_process_filter_end(f->self, obs_get_base_effect(OBS_EFFECT_DEFAULT), w, h);
	ofx_pass_end(f->src_tr);
	gs_texture_t *src = gs_texrender_get_texture(f->src_tr);

	if (!ofx_pass_begin(texrender(&f->blur_tr), w, h))
		return;
	ofx_blur_params(f->blur, radius, false, false, 1.0f / (float)w, 0.0f);
	ofx_draw(src, f->blur, "Horizontal", w, h);
	ofx_pass_end(f->blur_tr);
	if (!ofx_pass_begin(texrender(&f->glow_tr), w, h))
		return;
	ofx_blur_params(f->blur, radius, false, false, 0.0f, 1.0f / (float)h);
	ofx_draw(gs_texrender_get_texture(f->blur_tr), f->blur, "Vertical", w, h);
	ofx_pass_end(f->glow_tr);

	lens_params(f, w, h, gs_texrender_get_texture(f->glow_tr));
	ofx_draw(src, f->effect, "Draw", w, h);
}

struct obs_source_info ofx_lens = {
	.id = "ofx_lens",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = lens_name,
	.create = lens_create,
	.destroy = lens_destroy,
	.update = lens_update,
	.get_defaults = lens_defaults,
	.get_properties = lens_properties,
	.video_tick = lens_tick,
	.video_render = lens_render,
};
