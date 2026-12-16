#include "ofx.h"

struct blur {
	obs_source_t *self;
	gs_effect_t *effect;
	gs_texrender_t *tr;
	float radius;
};

static const char *blur_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Blur");
}

static void blur_update(void *data, obs_data_t *s)
{
	struct blur *f = data;
	f->radius = (float)obs_data_get_double(s, "radius");
}

static void *blur_create(obs_data_t *settings, obs_source_t *source)
{
	struct blur *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/blur.effect");
	f->tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	blur_update(f, settings);
	return f;
}

static void blur_destroy(void *data)
{
	struct blur *f = data;
	obs_enter_graphics();
	gs_effect_destroy(f->effect);
	gs_texrender_destroy(f->tr);
	obs_leave_graphics();
	bfree(f);
}

static void blur_defaults(obs_data_t *s)
{
	obs_data_set_default_double(s, "radius", 8.0);
}

static obs_properties_t *blur_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "radius", obs_module_text("Blur.Radius"), 0.0, 128.0, 0.1), " px");
	return p;
}

static void blur_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct blur *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0;
	uint32_t h = target ? obs_source_get_base_height(target) : 0;
	if (!f->effect || !w || !h || f->radius <= 0.0f) {
		obs_source_skip_video_filter(f->self);
		return;
	}

	struct vec2 texel;
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "radius"), f->radius);
	gs_effect_set_float(gs_effect_get_param_by_name(f->effect, "border"), 0.0f);

	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;
	if (!ofx_pass_begin(f->tr, w, h))
		return;
	vec2_set(&texel, 1.0f / (float)w, 0.0f);
	gs_effect_set_vec2(gs_effect_get_param_by_name(f->effect, "texel"), &texel);
	obs_source_process_filter_tech_end(f->self, f->effect, w, h, "Horizontal");
	ofx_pass_end(f->tr);

	vec2_set(&texel, 0.0f, 1.0f / (float)h);
	gs_effect_set_vec2(gs_effect_get_param_by_name(f->effect, "texel"), &texel);
	ofx_draw(gs_texrender_get_texture(f->tr), f->effect, "Vertical", w, h);
}

struct obs_source_info ofx_blur = {
	.id = "ofx_blur",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = blur_name,
	.create = blur_create,
	.destroy = blur_destroy,
	.update = blur_update,
	.get_defaults = blur_defaults,
	.get_properties = blur_properties,
	.video_render = blur_render,
};
