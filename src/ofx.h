// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <obs-module.h>
#include <graphics/matrix4.h>
#include <plugin-support.h>

extern struct obs_source_info ofx_transform_3d;
extern struct obs_source_info ofx_blur;
extern struct obs_source_info ofx_color_grade;
extern struct obs_source_info ofx_sdf;
extern struct obs_source_info ofx_lens;
extern struct obs_source_info ofx_visualizer;

/* Begin an offscreen pass at w x h in pixel space with blending off, so alpha is copied as-is. */
static inline bool ofx_pass_begin(gs_texrender_t *tr, uint32_t w, uint32_t h)
{
	gs_texrender_reset(tr);
	if (!gs_texrender_begin(tr, w, h))
		return false;
	struct vec4 clear;
	vec4_zero(&clear);
	gs_clear(GS_CLEAR_COLOR, &clear, 0.0f, 0);
	gs_ortho(0.0f, (float)w, 0.0f, (float)h, -100.0f, 100.0f);
	gs_blend_state_push();
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_ZERO);
	return true;
}

/* Settings can arrive from obs-websocket or scene files, bypassing the slider limits: clamp to the slider range. */
static inline float ofx_get_float(obs_data_t *s, const char *key, double lo, double hi)
{
	double v = obs_data_get_double(s, key);
	return (float)(v < lo ? lo : v > hi ? hi : v);
}

static inline void ofx_pass_end(gs_texrender_t *tr)
{
	gs_blend_state_pop();
	gs_texrender_end(tr);
}

/* libobs clears every effect param after each technique ends, so call this right before each blur pass. */
static inline void ofx_blur_params(gs_effect_t *e, float radius, bool border, bool box, float texel_x, float texel_y)
{
	struct vec2 texel;
	vec2_set(&texel, texel_x, texel_y);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "radius"), radius);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "border"), border ? 1.0f : 0.0f);
	gs_effect_set_float(gs_effect_get_param_by_name(e, "box"), box ? 1.0f : 0.0f);
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, "texel"), &texel);
}

/* Pass a color from the properties to a shader, in the color space OBS renders in. */
static inline void ofx_set_color(gs_effect_t *e, const char *name, uint32_t rgba, float opacity)
{
	struct vec4 c;
	if (gs_get_linear_srgb())
		vec4_from_rgba_srgb(&c, rgba);
	else
		vec4_from_rgba(&c, rgba);
	c.w *= opacity;
	gs_effect_set_vec4(gs_effect_get_param_by_name(e, name), &c);
}

/* Draw tex with effect/tech the way libobs' own filter path does, including linear sRGB handling. */
static inline void ofx_draw(gs_texture_t *tex, gs_effect_t *effect, const char *tech, uint32_t w, uint32_t h)
{
	gs_eparam_t *image = gs_effect_get_param_by_name(effect, "image");
	const bool linear = gs_get_linear_srgb();
	const bool prev = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(linear);
	if (linear)
		gs_effect_set_texture_srgb(image, tex);
	else
		gs_effect_set_texture(image, tex);
	while (gs_effect_loop(effect, tech))
		gs_draw_sprite(tex, 0, w, h);
	gs_enable_framebuffer_srgb(prev);
}

static inline gs_effect_t *ofx_load_effect(const char *name)
{
	char *path = obs_module_file(name);
	gs_effect_t *e = gs_effect_create_from_file(path, NULL);
	if (!e)
		obs_log(LOG_ERROR, "failed to load effect %s", path ? path : name);
	bfree(path);
	return e;
}
