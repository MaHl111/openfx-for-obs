// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"
#include <math.h>

enum blur_type { BLUR_GAUSSIAN, BLUR_BOX, BLUR_DIRECTIONAL, BLUR_ZOOM, BLUR_PIXELATE, BLUR_TRIANGLES };

struct blur {
	obs_source_t *self;
	gs_effect_t *effect;
	gs_texrender_t *tr;
	enum blur_type type;
	float radius, angle, strength, center_x, center_y, cell_w, cell_h;
};

static const char *blur_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Blur");
}

static void blur_update(void *data, obs_data_t *s)
{
	struct blur *f = data;
	long long type = obs_data_get_int(s, "type");
	/* Unknown (e.g. from a newer version) or bad types render as Gaussian instead of indexing past techs[]. */
	f->type = type >= BLUR_GAUSSIAN && type <= BLUR_TRIANGLES ? (enum blur_type)type : BLUR_GAUSSIAN;
	f->radius = ofx_get_float(s, "radius", 0.0, 128.0);
	f->angle = RAD((float)obs_data_get_double(s, "angle"));
	f->strength = ofx_get_float(s, "strength", 0.0, 100.0) / 100.0f;
	f->center_x = (float)obs_data_get_double(s, "center_x") / 100.0f;
	f->center_y = (float)obs_data_get_double(s, "center_y") / 100.0f;
	f->cell_w = ofx_get_float(s, "cell_w", 1.0, 256.0);
	/* Locked: height follows width, and is stored so unlocking starts from the same size. */
	if (obs_data_get_bool(s, "cell_lock"))
		obs_data_set_double(s, "cell_h", obs_data_get_double(s, "cell_w"));
	f->cell_h = ofx_get_float(s, "cell_h", 1.0, 256.0);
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
	obs_data_set_default_int(s, "type", BLUR_GAUSSIAN);
	obs_data_set_default_double(s, "radius", 8.0);
	obs_data_set_default_double(s, "strength", 25.0);
	obs_data_set_default_double(s, "center_x", 50.0);
	obs_data_set_default_double(s, "center_y", 50.0);
	obs_data_set_default_double(s, "cell_w", 16.0);
	obs_data_set_default_double(s, "cell_h", 16.0);
	obs_data_set_default_bool(s, "cell_lock", true);
}

/* Show only the sliders the selected blur type uses. */
static bool blur_type_changed(obs_properties_t *props, obs_property_t *p, obs_data_t *s)
{
	UNUSED_PARAMETER(p);
	enum blur_type type = (enum blur_type)obs_data_get_int(s, "type");
	obs_property_t *radius = obs_properties_get(props, "radius");
	bool mosaic = type == BLUR_PIXELATE || type == BLUR_TRIANGLES;
	obs_property_set_visible(radius, type != BLUR_ZOOM && !mosaic);
	obs_property_set_description(radius, obs_module_text(type == BLUR_DIRECTIONAL ? "Blur.Length" : "Blur.Radius"));
	obs_property_set_visible(obs_properties_get(props, "angle"), type == BLUR_DIRECTIONAL);
	obs_property_set_visible(obs_properties_get(props, "strength"), type == BLUR_ZOOM);
	obs_property_set_visible(obs_properties_get(props, "center_x"), type == BLUR_ZOOM);
	obs_property_set_visible(obs_properties_get(props, "center_y"), type == BLUR_ZOOM);
	bool lock = obs_data_get_bool(s, "cell_lock");
	obs_property_t *cell_w = obs_properties_get(props, "cell_w");
	obs_property_set_visible(obs_properties_get(props, "cell_lock"), mosaic);
	obs_property_set_visible(cell_w, mosaic);
	obs_property_set_description(cell_w, obs_module_text(lock ? "Blur.CellSize" : "Blur.CellWidth"));
	obs_property_set_visible(obs_properties_get(props, "cell_h"), mosaic && !lock);
	return true;
}

static obs_properties_t *blur_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_property_t *type = obs_properties_add_list(p, "type", obs_module_text("Blur.Type"), OBS_COMBO_TYPE_LIST,
						       OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Gaussian"), BLUR_GAUSSIAN);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Box"), BLUR_BOX);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Directional"), BLUR_DIRECTIONAL);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Zoom"), BLUR_ZOOM);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Pixelate"), BLUR_PIXELATE);
	obs_property_list_add_int(type, obs_module_text("Blur.Type.Triangles"), BLUR_TRIANGLES);
	obs_property_set_modified_callback(type, blur_type_changed);

	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "radius", obs_module_text("Blur.Radius"), 0.0, 128.0, 0.1), " px");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "angle", obs_module_text("Blur.Angle"), -180.0, 180.0, 0.1), "°");
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "strength", obs_module_text("Blur.Strength"),
								      0.0, 100.0, 0.1),
				      " %");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "center_x", obs_module_text("Blur.CenterX"), 0.0, 100.0, 0.1), " %");
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "center_y", obs_module_text("Blur.CenterY"), 0.0, 100.0, 0.1), " %");
	obs_property_set_modified_callback(obs_properties_add_bool(p, "cell_lock", obs_module_text("Blur.CellLock")),
					   blur_type_changed);
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "cell_w", obs_module_text("Blur.CellWidth"),
								      1.0, 256.0, 1.0),
				      " px");
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, "cell_h", obs_module_text("Blur.CellHeight"),
								      1.0, 256.0, 1.0),
				      " px");
	return p;
}

static void blur_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct blur *f = data;
	obs_source_t *target = obs_filter_get_target(f->self);
	uint32_t w = target ? obs_source_get_base_width(target) : 0;
	uint32_t h = target ? obs_source_get_base_height(target) : 0;
	bool active;
	if (f->type == BLUR_ZOOM)
		active = f->strength > 0.0f;
	else if (f->type == BLUR_PIXELATE || f->type == BLUR_TRIANGLES)
		active = f->cell_w > 1.0f || f->cell_h > 1.0f;
	else
		active = f->radius > 0.0f;
	if (!f->effect || !w || !h || !active) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	gs_effect_t *e = f->effect;

	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;

	if (f->type != BLUR_GAUSSIAN && f->type != BLUR_BOX) { /* single pass */
		static const char *techs[] = {[BLUR_DIRECTIONAL] = "Directional",
					      [BLUR_ZOOM] = "Zoom",
					      [BLUR_PIXELATE] = "Pixelate",
					      [BLUR_TRIANGLES] = "Triangles"};
		struct vec2 center, cell;
		vec2_set(&center, f->center_x, f->center_y);
		vec2_set(&cell, f->cell_w / (float)w, f->cell_h / (float)h);
		gs_effect_set_vec2(gs_effect_get_param_by_name(e, "cell"), &cell);
		ofx_blur_params(e, f->radius, false, true, cosf(f->angle) / (float)w, sinf(f->angle) / (float)h);
		gs_effect_set_vec2(gs_effect_get_param_by_name(e, "center"), &center);
		gs_effect_set_float(gs_effect_get_param_by_name(e, "strength"), f->strength);
		obs_source_process_filter_tech_end(f->self, e, 0, 0, techs[f->type]);
		return;
	}

	bool box = f->type == BLUR_BOX;
	if (!ofx_pass_begin(f->tr, w, h))
		return;
	ofx_blur_params(e, f->radius, false, box, 1.0f / (float)w, 0.0f);
	obs_source_process_filter_tech_end(f->self, e, w, h, "Horizontal");
	ofx_pass_end(f->tr);

	ofx_blur_params(e, f->radius, false, box, 0.0f, 1.0f / (float)h);
	ofx_draw(gs_texrender_get_texture(f->tr), e, "Vertical", w, h);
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
