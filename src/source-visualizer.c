// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ofx.h"
#include "spectrum.h"
#include <util/platform.h>
#include <util/threading.h>

#define LAYERS 4
#define MAX_LEVELS 512
#define TRACK "track:" /* audio setting: "", "track:1".."track:6", or the UUID of a source */

/* Values are saved in scene files: append new ones, never reorder. */
enum { STYLE_BARS, STYLE_CURVE, STYLE_WAVE, STYLES };
enum { SHAPE_STRAIGHT, SHAPE_CIRCLE, SHAPES };
enum { DIR_UP, DIR_DOWN, DIR_BOTH, DIRS, DIR_SIGNED = DIRS };
enum { GRADIENT_NONE, GRADIENT_HEIGHT, GRADIENT_ALONG, GRADIENT_TIP, GRADIENT_LEVEL, GRADIENTS };

#define BARS (1 << STYLE_BARS)
#define CURVE (1 << STYLE_CURVE)
#define WAVE (1 << STYLE_WAVE)
#define SPECTRUM (BARS | CURVE)
#define ALL (BARS | CURVE | WAVE)
#define STRAIGHT (1 << SHAPE_STRAIGHT)
#define CIRCLE (1 << SHAPE_CIRCLE)
#define ANY (STRAIGHT | CIRCLE)

/* Every setting of a layer; keys get the layer's prefix ("l1_"). styles / shapes: which ones show it. */
enum {
	P_GAIN,
	P_RANGE,
	P_LOW,
	P_HIGH,
	P_COUNT,
	P_SMOOTH,
	P_LENGTH,
	P_HEIGHT,
	P_BASE,
	P_CENTER,
	P_RADIUS,
	P_GAP,
	P_THICKNESS,
	P_START, /* from here on: only with a gradient */
	P_MIDDLE,
	P_END,
	SLIDERS
};
static const struct slider {
	const char *key, *label, *suffix;
	double min, max, step, def;
	int styles, shapes;
} sliders[SLIDERS] = {
	[P_GAIN] = {"gain", "Visualizer.Gain", " dB", -30, 60, 0.1, 10, ALL, ANY},
	[P_RANGE] = {"range", "Visualizer.Range", " dB", 10, 120, 0.1, 60, SPECTRUM, ANY},
	[P_LOW] = {"low", "Visualizer.Low", " Hz", 20, 20000, 1, 40, SPECTRUM, ANY},
	[P_HIGH] = {"high", "Visualizer.High", " Hz", 20, 20000, 1, 16000, SPECTRUM, ANY},
	[P_COUNT] = {"count", "Visualizer.Count", "", 4, 256, 1, 64, SPECTRUM, ANY},
	[P_SMOOTH] = {"smooth", "Visualizer.Smoothness", " %", 0, 100, 0.1, 50, ALL, ANY},
	[P_LENGTH] = {"length", "Visualizer.Length", " ms", 5, 60, 0.1, 30, WAVE, ANY},
	[P_HEIGHT] = {"height", "Visualizer.Height", " %", 1, 100, 0.1, 100, ALL, ANY},
	[P_BASE] = {"base", "Visualizer.Position", " %", 0, 100, 0.1, 0, SPECTRUM, STRAIGHT},
	[P_CENTER] = {"center", "Visualizer.Position", " %", 0, 100, 0.1, 50, WAVE, STRAIGHT},
	[P_RADIUS] = {"radius", "Visualizer.Radius", " %", 1, 100, 0.1, 50, ALL, CIRCLE},
	[P_GAP] = {"gap", "Visualizer.Gap", " %", 0, 95, 0.1, 30, BARS, ANY},
	[P_THICKNESS] = {"thickness", "Visualizer.Thickness", " px", 1, 32, 0.1, 3, CURVE | WAVE, ANY},
	[P_START] = {"grad_start", "Visualizer.GradientStart", " %", 0, 100, 0.1, 0, ALL, ANY},
	[P_MIDDLE] = {"grad_middle", "Visualizer.GradientMiddle", " %", 1, 99, 0.1, 50, ALL, ANY},
	[P_END] = {"grad_end", "Visualizer.GradientEnd", " %", 0, 100, 0.1, 60, ALL, ANY},
};

struct config {
	char audio[64];
	int style, shape, direction, gradient;
	bool on, symmetric, fill, middle;
	float v[SLIDERS];
	uint32_t color, color_mid, color2;
};

struct layer {
	struct config next; /* written by update, under visualizer.lock */
	struct config cfg;  /* the graphics thread's copy */

	/* Where the audio comes from; only touched by the graphics thread and destroy. */
	char bound[64];
	obs_weak_source_t *source;
	int track; /* 0 = none, else 1..6 */
	float retry;

	/* The last SPECTRUM_SIZE mono samples, written by OBS' audio threads. */
	pthread_mutex_t lock;
	float ring[SPECTRUM_SIZE];
	size_t pos, channels;
	uint64_t last;

	float smoothed[MAX_LEVELS], levels[MAX_LEVELS];
	int count;
	gs_texture_t *tex;
};

struct visualizer {
	obs_source_t *self;
	gs_effect_t *effect;
	gs_texrender_t *tr;
	pthread_mutex_t lock;
	uint32_t w, h;
	struct layer layers[LAYERS];
	struct spectrum spectrum;
	float samples[SPECTRUM_SIZE];
};

static const char *layer_key(char *buf, size_t size, int layer, const char *key)
{
	snprintf(buf, size, "l%d_%s", layer + 1, key);
	return buf;
}
#define KEY(layer, key) layer_key((char[32]){0}, 32, layer, key)

static const char *vis_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("Visualizer");
}

/* --- Audio in --- */

static void push_audio(struct layer *l, const struct audio_data *a, bool muted)
{
	pthread_mutex_lock(&l->lock);
	for (uint32_t i = 0; i < a->frames; i++) {
		float sum = 0.0f;
		for (size_t c = 0; c < l->channels && !muted; c++)
			if (a->data[c])
				sum += ((const float *)a->data[c])[i];
		/* One NaN would stay in the smoothed levels forever. */
		l->ring[l->pos] = isfinite(sum) ? sum / (float)l->channels : 0.0f;
		l->pos = (l->pos + 1) % SPECTRUM_SIZE;
	}
	l->last = os_gettime_ns();
	pthread_mutex_unlock(&l->lock);
}

static void source_audio(void *data, obs_source_t *source, const struct audio_data *a, bool muted)
{
	UNUSED_PARAMETER(source);
	push_audio(data, a, muted);
}

static void track_audio(void *data, size_t mix, struct audio_data *a)
{
	UNUSED_PARAMETER(mix);
	push_audio(data, a, false);
}

static void layer_unbind(struct layer *l)
{
	if (l->track)
		obs_remove_raw_audio_callback((size_t)l->track - 1, track_audio, l);
	obs_source_t *source = l->source ? obs_weak_source_get_source(l->source) : NULL;
	if (source) {
		obs_source_remove_audio_capture_callback(source, source_audio, l);
		obs_source_release(source);
	}
	obs_weak_source_release(l->source);
	l->source = NULL;
	l->track = 0;
}

/* Follow the audio setting. The chosen source may not exist yet while a scene loads, or be deleted and come back
 * with undo, so keep looking for it once a second. */
static void layer_bind(struct layer *l, float seconds)
{
	const char *want = l->cfg.on ? l->cfg.audio : "";
	if (strcmp(l->bound, want) != 0 || (l->source && obs_weak_source_expired(l->source))) {
		layer_unbind(l);
		snprintf(l->bound, sizeof(l->bound), "%s", want);
		l->retry = 0.0f;
	}
	if (!*l->bound || l->track || l->source)
		return;
	l->retry -= seconds;
	if (l->retry > 0.0f)
		return;
	l->retry = 1.0f;

	l->channels = audio_output_get_channels(obs_get_audio());
	if (!l->channels)
		return;
	if (strncmp(l->bound, TRACK, strlen(TRACK)) == 0) {
		int track = atoi(l->bound + strlen(TRACK));
		if (track < 1 || track > MAX_AUDIO_MIXES)
			return;
		l->track = track;
		obs_add_raw_audio_callback((size_t)track - 1, NULL, track_audio, l);
		return;
	}
	obs_source_t *source = obs_get_source_by_uuid(l->bound);
	if (!source)
		return;
	l->source = obs_source_get_weak_source(source);
	obs_source_add_audio_capture_callback(source, source_audio, l);
	obs_source_release(source);
}

/* --- Levels --- */

static float clampf(float v, float lo, float hi)
{
	return v < lo ? lo : v > hi ? hi : v;
}

/* A full turn from the lowest to the highest frequency (or start to end of the wave), so the ends meet. */
static bool is_loop(const struct config *c)
{
	return c->shape == SHAPE_CIRCLE && !(c->symmetric && c->style != STYLE_WAVE);
}

/* Points for a line along len pixels: 4 pixels or more each, the shader relies on that. */
static int line_points(const struct visualizer *f, const struct config *c)
{
	float len = (float)f->w;
	if (c->shape == SHAPE_CIRCLE)
		len = SPECTRUM_PI * (float)(f->w < f->h ? f->w : f->h) * c->v[P_RADIUS] / 100.0f;
	if (c->symmetric && c->style != STYLE_WAVE)
		len *= 0.5f;
	return (int)clampf(len / 4.0f, 2.0f, MAX_LEVELS);
}

/* Smoothness as a time in seconds: up to half a second. */
static float smooth_time(const struct config *c)
{
	return 0.5f * (c->v[P_SMOOTH] / 100.0f) * (c->v[P_SMOOTH] / 100.0f);
}

/* How far to move towards a new value this frame. */
static float blend(float seconds, float time)
{
	return time > 0.0f ? 1.0f - expf(-seconds / time) : 1.0f;
}

static void wave_levels(struct visualizer *f, struct layer *l, float rate, float seconds)
{
	const struct config *c = &l->cfg;
	size_t span = (size_t)clampf(c->v[P_LENGTH] / 1000.0f * rate, 2.0f, SPECTRUM_SIZE * 0.75f);
	size_t blur = (size_t)(smooth_time(c) * 0.002f * rate); /* up to 1 ms to each side */
	float gain = powf(10.0f, c->v[P_GAIN] / 20.0f);
	l->count = line_points(f, c);
	wave_run(f->samples, span, blur, blend(seconds, smooth_time(c) * 0.4f), l->smoothed, l->count);
	for (int i = 0; i < l->count; i++)
		l->levels[i] = clampf(l->smoothed[i] * gain, -1.0f, 1.0f);
}

static void spectrum_levels(struct visualizer *f, struct layer *l, float rate, float seconds)
{
	const struct config *c = &l->cfg;
	int count = (int)c->v[P_COUNT];
	float low = fminf(c->v[P_LOW], c->v[P_HIGH]);
	float ratio = fmaxf(fmaxf(c->v[P_LOW], c->v[P_HIGH]) / low, 1.01f);
	float fall = smooth_time(c); /* rising is five times faster */

	spectrum_run(&f->spectrum, f->samples);
	for (int i = 0; i < count; i++) {
		float amp = spectrum_band(&f->spectrum, rate, low * powf(ratio, (float)i / (float)count),
					  low * powf(ratio, (float)(i + 1) / (float)count));
		float db = 20.0f * log10f(fmaxf(amp, 1e-9f)) + c->v[P_GAIN];
		float target = clampf(1.0f + db / c->v[P_RANGE], 0.0f, 1.0f);
		float time = target > l->smoothed[i] ? fall * 0.2f : fall;
		l->smoothed[i] += (target - l->smoothed[i]) * blend(seconds, time);
	}

	if (c->style == STYLE_BARS) {
		l->count = count;
		memcpy(l->levels, l->smoothed, sizeof(float) * (size_t)count);
		return;
	}
	/* Curve: a Catmull-Rom spline through the levels. */
	l->count = line_points(f, c);
	for (int i = 0; i < l->count; i++) {
		float x = (float)i / (float)(l->count - 1) * (float)(count - 1);
		int k = (int)x < count - 2 ? (int)x : count - 2;
		float t = x - (float)k;
		float p0 = l->smoothed[k > 0 ? k - 1 : 0], p1 = l->smoothed[k], p2 = l->smoothed[k + 1];
		float p3 = l->smoothed[k + 2 < count ? k + 2 : count - 1];
		float v =
			p1 + 0.5f * t *
				     (p2 - p0 +
				      t * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + t * (3.0f * (p1 - p2) + p3 - p0)));
		l->levels[i] = clampf(v, 0.0f, 1.0f);
	}
}

static void vis_tick(void *data, float seconds)
{
	struct visualizer *f = data;
	bool showing = obs_source_showing(f->self);
	float rate = (float)audio_output_get_sample_rate(obs_get_audio());

	pthread_mutex_lock(&f->lock);
	for (int i = 0; i < LAYERS; i++)
		f->layers[i].cfg = f->layers[i].next;
	pthread_mutex_unlock(&f->lock);

	for (int i = 0; i < LAYERS; i++) {
		struct layer *l = &f->layers[i];
		layer_bind(l, seconds);
		if (!showing || !l->cfg.on || rate <= 0.0f)
			continue;
		pthread_mutex_lock(&l->lock);
		/* A paused or stopped source sends nothing: fall to silence instead of freezing. */
		if (os_gettime_ns() - l->last > 200000000ULL)
			memset(l->ring, 0, sizeof(l->ring));
		for (size_t k = 0; k < SPECTRUM_SIZE; k++)
			f->samples[k] = l->ring[(l->pos + k) % SPECTRUM_SIZE];
		pthread_mutex_unlock(&l->lock);
		if (l->cfg.style == STYLE_WAVE)
			wave_levels(f, l, rate, seconds);
		else
			spectrum_levels(f, l, rate, seconds);
		if (is_loop(&l->cfg))
			close_loop(l->levels, l->count, l->cfg.style == STYLE_WAVE);
	}
}

/* --- Settings --- */

static int get_choice(obs_data_t *s, const char *key, int count)
{
	long long v = obs_data_get_int(s, key);
	return v >= 0 && v < count ? (int)v : 0;
}

static void vis_update(void *data, obs_data_t *s)
{
	struct visualizer *f = data;
	pthread_mutex_lock(&f->lock);
	f->w = (uint32_t)ofx_get_float(s, "width", 16.0, 7680.0);
	f->h = (uint32_t)ofx_get_float(s, "height", 16.0, 4320.0);
	for (int i = 0; i < LAYERS; i++) {
		struct config *c = &f->layers[i].next;
		c->on = obs_data_get_bool(s, KEY(i, "on"));
		snprintf(c->audio, sizeof(c->audio), "%s", obs_data_get_string(s, KEY(i, "audio")));
		c->style = get_choice(s, KEY(i, "style"), STYLES);
		c->shape = get_choice(s, KEY(i, "shape"), SHAPES);
		c->direction = get_choice(s, KEY(i, "direction"), DIRS);
		c->gradient = get_choice(s, KEY(i, "gradient"), GRADIENTS);
		c->symmetric = obs_data_get_bool(s, KEY(i, "symmetric"));
		c->fill = obs_data_get_bool(s, KEY(i, "fill"));
		c->color = (uint32_t)obs_data_get_int(s, KEY(i, "color"));
		c->middle = obs_data_get_bool(s, KEY(i, "middle"));
		c->color_mid = (uint32_t)obs_data_get_int(s, KEY(i, "color_mid"));
		c->color2 = (uint32_t)obs_data_get_int(s, KEY(i, "color2"));
		for (int p = 0; p < SLIDERS; p++)
			c->v[p] = ofx_get_float(s, KEY(i, sliders[p].key), sliders[p].min, sliders[p].max);
	}
	pthread_mutex_unlock(&f->lock);
}

static void vis_defaults(obs_data_t *s)
{
	static const uint32_t colors[LAYERS] = {0xFFFFFFFF, 0xFFFFB000, 0xFF50C8FF, 0xFFB450FF}; /* ABGR */
	obs_data_set_default_int(s, "width", 1280);
	obs_data_set_default_int(s, "height", 360);
	for (int i = 0; i < LAYERS; i++) {
		obs_data_set_default_bool(s, KEY(i, "on"), i == 0);
		obs_data_set_default_string(s, KEY(i, "audio"), TRACK "1");
		obs_data_set_default_int(s, KEY(i, "color"), colors[i]);
		obs_data_set_default_int(s, KEY(i, "color_mid"), 0xFF50DCFF);
		obs_data_set_default_int(s, KEY(i, "color2"), 0xFFFF5078);
		for (int p = 0; p < SLIDERS; p++)
			obs_data_set_default_double(s, KEY(i, sliders[p].key), sliders[p].def);
	}
}

/* Show one layer at a time, and of that only what its style and shape use. */
static bool vis_changed(obs_properties_t *props, obs_property_t *unused, obs_data_t *s)
{
	UNUSED_PARAMETER(unused);
	int edit = get_choice(s, "edit_layer", LAYERS);
	for (int i = 0; i < LAYERS; i++) {
		int style = 1 << get_choice(s, KEY(i, "style"), STYLES);
		int shape = 1 << get_choice(s, KEY(i, "shape"), SHAPES);
#define SHOW(key, visible) obs_property_set_visible(obs_properties_get(props, KEY(i, key)), visible)
		SHOW("on", i == edit);
		for (int p = 0; p < P_START; p++)
			SHOW(sliders[p].key, (sliders[p].styles & style) && (sliders[p].shapes & shape));
		SHOW("direction", style & SPECTRUM);
		SHOW("symmetric", style & SPECTRUM);
		SHOW("fill", style & (CURVE | WAVE));
		bool gradient = get_choice(s, KEY(i, "gradient"), GRADIENTS) != GRADIENT_NONE;
		bool middle = gradient && obs_data_get_bool(s, KEY(i, "middle"));
		SHOW("middle", gradient);
		SHOW("color_mid", middle);
		SHOW("color2", gradient);
		SHOW(sliders[P_START].key, gradient);
		SHOW(sliders[P_MIDDLE].key, middle);
		SHOW(sliders[P_END].key, gradient);
#undef SHOW
	}
	return true;
}

static void add_list(obs_properties_t *p, int layer, const char *key, const char *label, const char *const *items,
		     int count, bool changes_ui)
{
	obs_property_t *list = obs_properties_add_list(p, KEY(layer, key), obs_module_text(label), OBS_COMBO_TYPE_LIST,
						       OBS_COMBO_FORMAT_INT);
	for (int i = 0; i < count; i++)
		obs_property_list_add_int(list, obs_module_text(items[i]), i);
	if (changes_ui)
		obs_property_set_modified_callback(list, vis_changed);
}

static bool add_audio_source(void *list, obs_source_t *source)
{
	if (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO)
		obs_property_list_add_string(list, obs_source_get_name(source), obs_source_get_uuid(source));
	return true;
}

/* OBS replaces a saved value that isn't in the list with the first entry, so list a deleted source too. */
static void keep_missing_source(obs_property_t *list, struct visualizer *f, int layer)
{
	obs_data_t *s = obs_source_get_settings(f->self);
	const char *saved = obs_data_get_string(s, KEY(layer, "audio"));
	size_t i = 0, count = obs_property_list_item_count(list);
	while (i < count && strcmp(obs_property_list_item_string(list, i), saved) != 0)
		i++;
	if (i == count)
		obs_property_list_add_string(list, obs_module_text("Visualizer.AudioMissing"), saved);
	obs_data_release(s);
}

static void add_slider(obs_properties_t *p, int layer, int which)
{
	const struct slider *sl = &sliders[which];
	obs_property_float_set_suffix(obs_properties_add_float_slider(p, KEY(layer, sl->key),
								      obs_module_text(sl->label), sl->min, sl->max,
								      sl->step),
				      sl->suffix);
}

static obs_properties_t *vis_properties(void *data)
{
	static const char *const styles[] = {"Visualizer.Style.Bars", "Visualizer.Style.Curve",
					     "Visualizer.Style.Wave"};
	static const char *const shapes[] = {"Visualizer.Shape.Straight", "Visualizer.Shape.Circle"};
	static const char *const directions[] = {"Visualizer.Direction.Up", "Visualizer.Direction.Down",
						 "Visualizer.Direction.Both"};
	static const char *const gradients[] = {"Visualizer.Gradient.None", "Visualizer.Gradient.Height",
						"Visualizer.Gradient.Along", "Visualizer.Gradient.Tip",
						"Visualizer.Gradient.Level"};
	obs_properties_t *p = obs_properties_create();
	obs_property_int_set_suffix(
		obs_properties_add_int(p, "width", obs_module_text("Visualizer.CanvasWidth"), 16, 7680, 1), " px");
	obs_property_int_set_suffix(
		obs_properties_add_int(p, "height", obs_module_text("Visualizer.CanvasHeight"), 16, 4320, 1), " px");
	obs_property_t *edit = obs_properties_add_list(p, "edit_layer", obs_module_text("Visualizer.EditLayer"),
						       OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_INT);
	obs_property_set_modified_callback(edit, vis_changed);

	for (int i = 0; i < LAYERS; i++) {
		char name[128];
		snprintf(name, sizeof(name), "%s %d", obs_module_text("Visualizer.Layer"), i + 1);
		obs_property_list_add_int(edit, name, i);

		obs_properties_t *g = obs_properties_create();
		obs_property_t *audio = obs_properties_add_list(g, KEY(i, "audio"), obs_module_text("Visualizer.Audio"),
								OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
		for (int t = 1; t <= MAX_AUDIO_MIXES; t++) {
			char label[128], value[16];
			snprintf(label, sizeof(label), "%s %d", obs_module_text("Visualizer.Track"), t);
			snprintf(value, sizeof(value), TRACK "%d", t);
			obs_property_list_add_string(audio, label, value);
		}
		obs_enum_sources(add_audio_source, audio);
		if (data)
			keep_missing_source(audio, data, i);

		add_list(g, i, "style", "Visualizer.Style", styles, STYLES, true);
		add_list(g, i, "shape", "Visualizer.Shape", shapes, SHAPES, true);
		add_list(g, i, "direction", "Visualizer.Direction", directions, DIRS, false);
		for (int sl = 0; sl < P_START; sl++)
			add_slider(g, i, sl);
		obs_properties_add_bool(g, KEY(i, "symmetric"), obs_module_text("Visualizer.Symmetric"));
		obs_properties_add_bool(g, KEY(i, "fill"), obs_module_text("Visualizer.Fill"));
		add_list(g, i, "gradient", "Visualizer.Gradient", gradients, GRADIENTS, true);
		obs_properties_add_color_alpha(g, KEY(i, "color"), obs_module_text("Visualizer.Color"));
		obs_property_set_modified_callback(obs_properties_add_bool(g, KEY(i, "middle"),
									   obs_module_text("Visualizer.UseMiddle")),
						   vis_changed);
		obs_properties_add_color_alpha(g, KEY(i, "color_mid"), obs_module_text("Visualizer.ColorMiddle"));
		obs_properties_add_color_alpha(g, KEY(i, "color2"), obs_module_text("Visualizer.Color2"));
		for (int sl = P_START; sl < SLIDERS; sl++)
			add_slider(g, i, sl);
		obs_properties_add_group(p, KEY(i, "on"), name, OBS_GROUP_CHECKABLE, g);
	}
	return p;
}

/* --- Source --- */

static void *vis_create(obs_data_t *settings, obs_source_t *source)
{
	struct visualizer *f = bzalloc(sizeof(*f));
	f->self = source;
	pthread_mutex_init(&f->lock, NULL);
	for (int i = 0; i < LAYERS; i++)
		pthread_mutex_init(&f->layers[i].lock, NULL);
	spectrum_init(&f->spectrum);
	obs_enter_graphics();
	f->effect = ofx_load_effect("effects/visualizer.effect");
	f->tr = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
	obs_leave_graphics();
	vis_update(f, settings);
	return f;
}

static void vis_destroy(void *data)
{
	struct visualizer *f = data;
	for (int i = 0; i < LAYERS; i++)
		layer_unbind(&f->layers[i]); /* waits for a running audio callback */
	obs_enter_graphics();
	for (int i = 0; i < LAYERS; i++)
		gs_texture_destroy(f->layers[i].tex);
	gs_effect_destroy(f->effect);
	gs_texrender_destroy(f->tr);
	obs_leave_graphics();
	for (int i = 0; i < LAYERS; i++)
		pthread_mutex_destroy(&f->layers[i].lock);
	pthread_mutex_destroy(&f->lock);
	bfree(f);
}

static uint32_t vis_width(void *data)
{
	return ((struct visualizer *)data)->w;
}

static uint32_t vis_height(void *data)
{
	return ((struct visualizer *)data)->h;
}

static void set_float(gs_effect_t *e, const char *name, float v)
{
	gs_effect_set_float(gs_effect_get_param_by_name(e, name), v);
}

static void layer_draw(struct visualizer *f, struct layer *l, uint32_t w, uint32_t h)
{
	const struct config *c = &l->cfg;
	bool wave = c->style == STYLE_WAVE;
	if (!l->tex)
		l->tex = gs_texture_create(MAX_LEVELS, 1, GS_R32F, 1, NULL, GS_DYNAMIC);
	if (!l->tex || l->count < 2)
		return;
	gs_texture_set_image(l->tex, (const uint8_t *)l->levels, sizeof(l->levels), false);

	float base, height;
	if (c->shape == SHAPE_CIRCLE) {
		float half = (float)(w < h ? w : h) * 0.5f;
		base = half * c->v[P_RADIUS] / 100.0f;
		/* 100 % reaches the edge of the source, or the center when only pointing inward. */
		height = c->direction == DIR_DOWN && !wave ? base : half - base;
	} else {
		base = (float)h * (1.0f - c->v[wave ? P_CENTER : P_BASE] / 100.0f);
		height = wave ? (float)h * 0.5f : (float)h;
	}
	height *= c->v[P_HEIGHT] / 100.0f;

	gs_effect_t *e = f->effect;
	struct vec2 size;
	vec2_set(&size, (float)w, (float)h);
	gs_effect_set_texture(gs_effect_get_param_by_name(e, "levels"), l->tex);
	gs_effect_set_vec2(gs_effect_get_param_by_name(e, "size"), &size);
	set_float(e, "level_width", MAX_LEVELS);
	set_float(e, "count", (float)l->count);
	set_float(e, "bars", c->style == STYLE_BARS ? 1.0f : 0.0f);
	set_float(e, "circle", c->shape == SHAPE_CIRCLE ? 1.0f : 0.0f);
	set_float(e, "base", base);
	set_float(e, "height", height);
	set_float(e, "direction", (float)(wave ? DIR_SIGNED : c->direction));
	set_float(e, "symmetric", c->symmetric && !wave ? 1.0f : 0.0f);
	set_float(e, "loop_closed", is_loop(c) ? 1.0f : 0.0f);
	set_float(e, "gap", c->v[P_GAP] / 100.0f);
	set_float(e, "thickness", c->v[P_THICKNESS]);
	set_float(e, "fill", c->fill ? 1.0f : 0.0f);
	set_float(e, "gradient", (float)c->gradient);
	ofx_set_color(e, "color", c->color, 1.0f);
	ofx_set_color(e, "color_mid", c->color_mid, 1.0f);
	ofx_set_color(e, "color2", c->color2, 1.0f);
	set_float(e, "grad_start", c->v[P_START] / 100.0f);
	set_float(e, "grad_end", c->v[P_END] / 100.0f);
	set_float(e, "grad_middle", c->middle ? c->v[P_MIDDLE] / 100.0f : 0.0f);
	while (gs_effect_loop(e, "Layer"))
		gs_draw_sprite(NULL, 0, w, h);
}

static void vis_render(void *data, gs_effect_t *unused)
{
	UNUSED_PARAMETER(unused);
	struct visualizer *f = data;
	uint32_t w = f->w, h = f->h;
	/* Stack the layers in a texture of our own: OBS may draw us with blending off (when we have filters). */
	if (!f->effect || !ofx_pass_begin(f->tr, w, h))
		return;
	const bool prev = gs_framebuffer_srgb_enabled();
	gs_enable_framebuffer_srgb(gs_get_linear_srgb());
	gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
	for (int i = 0; i < LAYERS; i++)
		if (f->layers[i].cfg.on)
			layer_draw(f, &f->layers[i], w, h);
	gs_enable_framebuffer_srgb(prev);
	ofx_pass_end(f->tr);
	ofx_draw(gs_texrender_get_texture(f->tr), f->effect, "Draw", w, h);
}

struct obs_source_info ofx_visualizer = {
	.id = "ofx_visualizer",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB,
	.icon_type = OBS_ICON_TYPE_AUDIO_OUTPUT,
	.get_name = vis_name,
	.create = vis_create,
	.destroy = vis_destroy,
	.update = vis_update,
	.get_defaults = vis_defaults,
	.get_properties = vis_properties,
	.get_width = vis_width,
	.get_height = vis_height,
	.video_tick = vis_tick,
	.video_render = vis_render,
};
