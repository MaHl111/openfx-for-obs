// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"

/* Each wheel has a Master slider (the original key, so old settings load unchanged) and per-channel
 * sliders. Master and channel add for lift/offset and multiply for gamma/gain. */
enum { LIFT, GAMMA, GAIN, OFFSET, WHEELS };
static const struct wheel {
	const char *key, *label, *suffix;
	double min, max, step, def, scale;
	bool multiply;
} wheels[WHEELS] = {
	{"lift", "ColorGrade.Lift", " %", -100, 100, 0.1, 0, 0.01, false},
	{"gamma", "ColorGrade.Gamma", "", 0.1, 4, 0.01, 1, 1, true},
	{"gain", "ColorGrade.Gain", " %", 0, 400, 0.1, 100, 0.01, true},
	{"offset", "ColorGrade.Offset", " %", -100, 100, 0.1, 0, 0.01, false},
};
static const char *channel_suffix[3] = {"_r", "_g", "_b"};
static const char *channel_label[3] = {"ColorGrade.Red", "ColorGrade.Green", "ColorGrade.Blue"};

struct grade {
	obs_source_t *self;
	gs_effect_t *effect;
	struct vec3 values[WHEELS];
	float contrast, saturation;
	uint32_t tint;
};

static const char *grade_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("ColorGrade");
}

static void grade_update(void *data, obs_data_t *s)
{
	struct grade *f = data;
	for (size_t i = 0; i < WHEELS; i++) {
		const struct wheel *w = &wheels[i];
		float master = ofx_get_float(s, w->key, w->min, w->max) * (float)w->scale;
		float v[3];
		for (size_t c = 0; c < 3; c++) {
			char key[32];
			snprintf(key, sizeof(key), "%s%s", w->key, channel_suffix[c]);
			float ch = ofx_get_float(s, key, w->min, w->max) * (float)w->scale;
			v[c] = w->multiply ? master * ch : master + ch;
		}
		vec3_set(&f->values[i], v[0], v[1], v[2]);
	}
	f->contrast = ofx_get_float(s, "contrast", 0.0, 400.0) / 100.0f;
	f->saturation = ofx_get_float(s, "saturation", 0.0, 400.0) / 100.0f;
	f->tint = (uint32_t)obs_data_get_int(s, "tint");
}

static void *grade_create(obs_data_t *settings, obs_source_t *source)
{
	struct grade *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/color-grade.effect");
	obs_leave_graphics();
	grade_update(f, settings);
	return f;
}

static void grade_destroy(void *data)
{
	struct grade *f = data;
	obs_enter_graphics();
	gs_effect_destroy(f->effect);
	obs_leave_graphics();
	bfree(f);
}

static void grade_defaults(obs_data_t *s)
{
	for (size_t i = 0; i < WHEELS; i++) {
		obs_data_set_default_double(s, wheels[i].key, wheels[i].def);
		for (size_t c = 0; c < 3; c++) {
			char key[32];
			snprintf(key, sizeof(key), "%s%s", wheels[i].key, channel_suffix[c]);
			obs_data_set_default_double(s, key, wheels[i].def);
		}
	}
	obs_data_set_default_double(s, "contrast", 100.0);
	obs_data_set_default_double(s, "saturation", 100.0);
	obs_data_set_default_int(s, "tint", 0xFFFFFFFF);
}

static obs_properties_t *grade_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	for (size_t i = 0; i < WHEELS; i++) {
		const struct wheel *w = &wheels[i];
		obs_properties_t *g = obs_properties_create();
		obs_property_float_set_suffix(obs_properties_add_float_slider(g, w->key,
									      obs_module_text("ColorGrade.Master"),
									      w->min, w->max, w->step),
					      w->suffix);
		for (size_t c = 0; c < 3; c++) {
			char key[32];
			snprintf(key, sizeof(key), "%s%s", w->key, channel_suffix[c]);
			obs_property_float_set_suffix(obs_properties_add_float_slider(g, key,
										      obs_module_text(channel_label[c]),
										      w->min, w->max, w->step),
						      w->suffix);
		}
		char group[32];
		snprintf(group, sizeof(group), "group_%s", w->key);
		obs_properties_add_group(p, group, obs_module_text(w->label), OBS_GROUP_NORMAL, g);
	}

	obs_properties_t *g = obs_properties_create();
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(g, "contrast", obs_module_text("ColorGrade.Contrast"), 0, 400, 0.1),
		" %");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(g, "saturation", obs_module_text("ColorGrade.Saturation"), 0, 400, 0.1),
		" %");
	obs_properties_add_color(g, "tint", obs_module_text("ColorGrade.Tint"));
	obs_properties_add_group(p, "group_color", obs_module_text("ColorGrade.Color"), OBS_GROUP_NORMAL, g);
	return p;
}

static void grade_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct grade *f = data;
	if (!f->effect) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_ALLOW_DIRECT_RENDERING))
		return;

	struct vec4 tint;
	vec4_from_rgba(&tint, f->tint); /* sRGB, matches where the shader grades */
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "is_linear"), gs_get_linear_srgb() ? 1.0f : 0.0f);
	for (size_t i = 0; i < WHEELS; i++)
		gs_effect_set_vec3(gs_effect_get_param_by_name(f->effect, wheels[i].key), &f->values[i]);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "contrast"), f->contrast);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "saturation"), f->saturation);
	gs_effect_set_vec3(gs_effect_get_param_by_name(f->effect, "tint"), (const struct vec3 *)&tint);

	obs_source_process_filter_end(f->self, f->effect, 0, 0);
}

struct obs_source_info ofx_color_grade = {
	.id = "ofx_color_grade",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = grade_name,
	.create = grade_create,
	.destroy = grade_destroy,
	.update = grade_update,
	.get_defaults = grade_defaults,
	.get_properties = grade_properties,
	.video_render = grade_render,
};
