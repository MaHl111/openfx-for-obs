// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"
#include <math.h>

struct t3d {
	obs_source_t *self;
	gs_texrender_t *tr;
	bool ortho;
	float fov, canvas;
	struct vec3 pos, rot;
	float scale_x, scale_y, shear_x, shear_y;
};

static const char *t3d_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Transform3D");
}

static void t3d_update(void *data, obs_data_t *s)
{
	struct t3d *f = data;
	f->ortho = obs_data_get_int(s, "camera") == 1;
	f->fov = ofx_get_float(s, "fov", 1.0, 179.0);
	f->canvas = ofx_get_float(s, "canvas", 100.0, 400.0) / 100.0f;
	vec3_set(&f->pos, (float)obs_data_get_double(s, "pos_x") / 100.0f,
		 (float)obs_data_get_double(s, "pos_y") / 100.0f, (float)obs_data_get_double(s, "pos_z") / 100.0f);
	vec3_set(&f->rot, RAD((float)obs_data_get_double(s, "rot_x")), RAD((float)obs_data_get_double(s, "rot_y")),
		 RAD((float)obs_data_get_double(s, "rot_z")));
	f->scale_x = (float)obs_data_get_double(s, "scale_x") / 100.0f;
	f->scale_y = (float)obs_data_get_double(s, "scale_y") / 100.0f;
	f->shear_x = (float)obs_data_get_double(s, "shear_x") / 100.0f;
	f->shear_y = (float)obs_data_get_double(s, "shear_y") / 100.0f;
}

static void *t3d_create(obs_data_t *settings, obs_source_t *source)
{
	struct t3d *f = bzalloc(sizeof(*f));
	f->self = source;
	obs_enter_graphics();
	f->tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	t3d_update(f, settings);
	return f;
}

static void t3d_destroy(void *data)
{
	struct t3d *f = data;
	obs_enter_graphics();
	gs_texrender_destroy(f->tr);
	obs_leave_graphics();
	bfree(f);
}

static void t3d_defaults(obs_data_t *s)
{
	obs_data_set_default_int(s, "camera", 0);
	obs_data_set_default_double(s, "fov", 90.0);
	obs_data_set_default_double(s, "canvas", 100.0);
	obs_data_set_default_double(s, "scale_x", 100.0);
	obs_data_set_default_double(s, "scale_y", 100.0);
}

static obs_properties_t *t3d_properties(void *unused)
{
	UNUSED_PARAMETER(unused);
	obs_properties_t *p = obs_properties_create();
	obs_property_t *cam = obs_properties_add_list(p, "camera", obs_module_text("Transform3D.Camera"),
						      OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_list_add_int(cam, obs_module_text("Transform3D.Camera.Perspective"), 0);
	obs_property_list_add_int(cam, obs_module_text("Transform3D.Camera.Orthographic"), 1);
	obs_properties_add_float_slider(p, "fov", obs_module_text("Transform3D.FOV"), 1.0, 179.0, 0.1);
	obs_property_float_set_suffix(
		obs_properties_add_float_slider(p, "canvas", obs_module_text("Transform3D.Canvas"), 100.0, 400.0, 0.1),
		" %");

	static const char *keys[] = {"pos_x", "pos_y",   "pos_z",   "rot_x",   "rot_y",
				     "rot_z", "scale_x", "scale_y", "shear_x", "shear_y"};
	static const char *labels[] = {"Transform3D.PositionX", "Transform3D.PositionY", "Transform3D.PositionZ",
				       "Transform3D.RotationX", "Transform3D.RotationY", "Transform3D.RotationZ",
				       "Transform3D.ScaleX",    "Transform3D.ScaleY",    "Transform3D.ShearX",
				       "Transform3D.ShearY"};
	static const double lim[][2] = {{-500, 500}, {-500, 500}, {-500, 500}, {-180, 180}, {-180, 180},
					{-180, 180}, {-500, 500}, {-500, 500}, {-200, 200}, {-200, 200}};
	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
		obs_property_t *sl = obs_properties_add_float_slider(p, keys[i], obs_module_text(labels[i]), lim[i][0],
								     lim[i][1], 0.01);
		obs_property_float_set_suffix(sl, i >= 3 && i <= 5 ? "°" : " %");
	}
	return p;
}

/* Output size: the source grown by Canvas Size, so a rotated or moved plane has room before it is cut off.
 * Returns the growth used: less than the setting where a side would pass Direct3D 11's texture limit. */
static float t3d_size(const struct t3d *f, uint32_t *w, uint32_t *h)
{
	obs_source_t *target = obs_filter_get_target(f->self);
	const float sw = target ? (float)obs_source_get_base_width(target) : 0.0f;
	const float sh = target ? (float)obs_source_get_base_height(target) : 0.0f;
	const float k = fminf(f->canvas, 16384.0f / fmaxf(fmaxf(sw, sh), 1.0f));
	*w = (uint32_t)roundf(sw * k);
	*h = (uint32_t)roundf(sh * k);
	return k;
}

static uint32_t t3d_width(void *data)
{
	uint32_t w, h;
	t3d_size(data, &w, &h);
	return w;
}

static uint32_t t3d_height(void *data)
{
	uint32_t w, h;
	t3d_size(data, &w, &h);
	return h;
}

static void t3d_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct t3d *f = data;
	uint32_t w, h;
	const float k = t3d_size(f, &w, &h);
	if (!w || !h) {
		obs_source_skip_video_filter(f->self);
		return;
	}
	gs_effect_t *def = obs_get_base_effect(OBS_EFFECT_DEFAULT);

	if (!obs_source_process_filter_begin(f->self, GS_RGBA, OBS_NO_DIRECT_RENDERING))
		return;
	if (!ofx_pass_begin(f->tr, w, h))
		return;

	float aspect = (float)w / (float)h;
	/* Camera distance chosen so an untransformed plane exactly fills the source's area at any FOV. A bigger
	 * canvas widens the view around it (same distance, so the same perspective) instead of moving the camera. */
	float dist = 1.0f / tanf(RAD(f->fov) * 0.5f);
	if (f->ortho)
		gs_ortho(-aspect * k, aspect * k, -k, k, -1000.0f, 1000.0f);
	else
		gs_perspective(DEG(2.0f * atanf(k / dist)), aspect, 0.01f, 1000.0f);

	/* Matrix ops compose so the last one applies to vertices first: shear, scale, rotate, then move. */
	gs_matrix_translate3f(f->pos.x * aspect, f->pos.y, f->pos.z - dist);
	gs_matrix_rotaa4f(0.0f, 0.0f, 1.0f, f->rot.z);
	gs_matrix_rotaa4f(0.0f, 1.0f, 0.0f, f->rot.y);
	gs_matrix_rotaa4f(1.0f, 0.0f, 0.0f, f->rot.x);
	gs_matrix_scale3f(aspect * f->scale_x, f->scale_y, 1.0f);
	struct matrix4 shear;
	matrix4_identity(&shear);
	shear.x.y = f->shear_y;
	shear.y.x = f->shear_x;
	gs_matrix_mul(&shear);
	gs_matrix_translate3f(-1.0f, -1.0f, 0.0f);

	enum gs_cull_mode cull = gs_get_cull_mode();
	gs_set_cull_mode(GS_NEITHER);
	obs_source_process_filter_end(f->self, def, 2, 2); /* unit quad (-1..1) after the translate above */
	gs_set_cull_mode(cull);
	ofx_pass_end(f->tr);

	ofx_draw(gs_texrender_get_texture(f->tr), def, "Draw", w, h);
}

struct obs_source_info ofx_transform_3d = {
	.id = "ofx_transform_3d",
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO,
	.get_name = t3d_name,
	.create = t3d_create,
	.destroy = t3d_destroy,
	.update = t3d_update,
	.get_defaults = t3d_defaults,
	.get_properties = t3d_properties,
	.get_width = t3d_width,
	.get_height = t3d_height,
	.video_render = t3d_render,
};
