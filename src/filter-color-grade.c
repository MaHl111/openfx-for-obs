#include "ofx.h"

struct grade {
	obs_source_t *self;
	gs_effect_t *effect;
	float lift, gamma, gain, offset, contrast, saturation;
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
	f->lift = (float)obs_data_get_double(s, "lift") / 100.0f;
	f->gamma = (float)obs_data_get_double(s, "gamma");
	f->gain = (float)obs_data_get_double(s, "gain") / 100.0f;
	f->offset = (float)obs_data_get_double(s, "offset") / 100.0f;
	f->contrast = (float)obs_data_get_double(s, "contrast") / 100.0f;
	f->saturation = (float)obs_data_get_double(s, "saturation") / 100.0f;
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
	obs_data_set_default_double(s, "gamma", 1.0);
	obs_data_set_default_double(s, "gain", 100.0);
	obs_data_set_default_double(s, "contrast", 100.0);
	obs_data_set_default_double(s, "saturation", 100.0);
	obs_data_set_default_int(s, "tint", 0xFFFFFFFF);
}

static obs_properties_t *grade_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "lift", obs_module_text("ColorGrade.Lift"), -100, 100, 0.1), " %");
	obs_properties_add_float_slider(p, "gamma", obs_module_text("ColorGrade.Gamma"), 0.1, 4.0, 0.01);
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "gain", obs_module_text("ColorGrade.Gain"), 0, 400, 0.1), " %");
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "offset", obs_module_text("ColorGrade.Offset"),
								      -100, 100, 0.1),
				      " %");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "contrast", obs_module_text("ColorGrade.Contrast"), 0, 400, 0.1),
		" %");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "saturation", obs_module_text("ColorGrade.Saturation"), 0, 400, 0.1),
		" %");
	obs_properties_add_color(p, "tint", obs_module_text("ColorGrade.Tint"));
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
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "lift"), f->lift);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "gamma"), f->gamma);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "gain"), f->gain);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "offset"), f->offset);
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
