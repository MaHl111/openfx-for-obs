// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

/* Audio analysis for the visualizer. No OBS dependency, so build-aux/test-spectrum.c can test it alone. */

#include <math.h>
#include <stddef.h>

#define SPECTRUM_SIZE 4096 /* power of two; about 85 ms at 48 kHz */
#define SPECTRUM_PI 3.14159265358979f

struct spectrum {
	float window[SPECTRUM_SIZE], cosine[SPECTRUM_SIZE / 2], sine[SPECTRUM_SIZE / 2];
	float re[SPECTRUM_SIZE], im[SPECTRUM_SIZE];
};

static inline void spectrum_init(struct spectrum *s)
{
	for (size_t i = 0; i < SPECTRUM_SIZE; i++)
		s->window[i] = 0.5f - 0.5f * cosf(2.0f * SPECTRUM_PI * (float)i / SPECTRUM_SIZE);
	for (size_t i = 0; i < SPECTRUM_SIZE / 2; i++) {
		s->cosine[i] = cosf(2.0f * SPECTRUM_PI * (float)i / SPECTRUM_SIZE);
		s->sine[i] = -sinf(2.0f * SPECTRUM_PI * (float)i / SPECTRUM_SIZE);
	}
}

/* Leaves the amplitude of each frequency bin in re[0 .. SPECTRUM_SIZE / 2 - 1]; a full-scale sine reads 1. */
static inline void spectrum_run(struct spectrum *s, const float *samples)
{
	float *re = s->re, *im = s->im;
	for (size_t i = 0, j = 0; i < SPECTRUM_SIZE; i++) {
		re[j] = samples[i] * s->window[i];
		im[j] = 0.0f;
		size_t bit = SPECTRUM_SIZE >> 1; /* j counts up in bit-reversed order */
		for (; j & bit; bit >>= 1)
			j ^= bit;
		j |= bit;
	}
	for (size_t half = 1; half < SPECTRUM_SIZE; half <<= 1) {
		size_t step = SPECTRUM_SIZE / (half * 2);
		for (size_t start = 0; start < SPECTRUM_SIZE; start += half * 2) {
			for (size_t k = 0; k < half; k++) {
				size_t a = start + k, b = a + half;
				float c = s->cosine[k * step], d = s->sine[k * step];
				float x = re[b] * c - im[b] * d, y = re[b] * d + im[b] * c;
				re[b] = re[a] - x;
				im[b] = im[a] - y;
				re[a] += x;
				im[a] += y;
			}
		}
	}
	for (size_t i = 0; i < SPECTRUM_SIZE / 2; i++)
		re[i] = sqrtf(re[i] * re[i] + im[i] * im[i]) * 4.0f / SPECTRUM_SIZE; /* 4: Hann window halves it */
}

/* Loudest amplitude between two frequencies. Bands narrower than a bin are interpolated. */
static inline float spectrum_band(const struct spectrum *s, float rate, float from, float to)
{
	const float last = (float)(SPECTRUM_SIZE / 2 - 1);
	float a = fminf(from * SPECTRUM_SIZE / rate, last), b = fminf(to * SPECTRUM_SIZE / rate, last);
	float mid = (a + b) * 0.5f;
	size_t i = (size_t)mid;
	float next = i + 1 < SPECTRUM_SIZE / 2 ? s->re[i + 1] : s->re[i];
	float peak = s->re[i] + (next - s->re[i]) * (mid - (float)i);
	for (i = (size_t)ceilf(a); (float)i <= b; i++)
		peak = fmaxf(peak, s->re[i]);
	return peak;
}

/* Average of the samples behind point i of count, widened by blur samples to each side. sums: running totals. */
static inline float wave_point(const double *sums, size_t start, size_t span, size_t blur, int i, int count)
{
	size_t from = start + (size_t)i * span / (size_t)count, to = start + (size_t)(i + 1) * span / (size_t)count;
	from = from > blur ? from - blur : 0;
	to = (to > from ? to : from + 1) + blur;
	to = to < SPECTRUM_SIZE ? to : SPECTRUM_SIZE;
	return (float)((sums[to] - sums[from]) / (double)(to - from));
}

/* Moves shape (count points of the last frame) towards the newest span samples by blend (0..1). The piece of audio
 * that looks most like the last frame is used, so the wave stands still instead of jumping around. */
static inline void wave_run(const float *samples, size_t span, size_t blur, float blend, float *shape, int count)
{
	double sums[SPECTRUM_SIZE + 1];
	sums[0] = 0.0;
	for (size_t i = 0; i < SPECTRUM_SIZE; i++)
		sums[i + 1] = sums[i] + samples[i];

	const size_t newest = SPECTRUM_SIZE - span, reach = newest < 2048 ? newest : 2048;
	const int step = count > 64 ? count / 64 : 1; /* 64 points are enough to compare */
	size_t best = newest;
	float best_match = 0.0f;
	for (size_t back = 0; back <= reach; back += 2) {
		float dot = 0.0f, energy = 1e-12f;
		for (int i = 0; i < count; i += step) {
			float v = wave_point(sums, newest - back, span, blur, i, count);
			dot += v * shape[i];
			energy += v * v;
		}
		float match = dot / sqrtf(energy);
		if (match > best_match) {
			best_match = match;
			best = newest - back;
		}
	}
	for (int i = 0; i < count; i++)
		shape[i] += (wave_point(sums, best, span, blur, i, count) - shape[i]) * blend;
}

/* Around a circle the last point meets the first. Wave: ease both ends into the height halfway between them.
 * Spectrum: raise the quieter end to a mirror image of the louder one, so the seam never looks muted. */
static inline void close_loop(float *levels, int count, int wave)
{
	const float middle = (levels[0] + levels[count - 1]) * 0.5f;
	const int ease = count / 8;
	for (int i = 0; i < ease; i++) {
		float *a = &levels[i], *b = &levels[count - 1 - i];
		float k = 1.0f - (float)i / (float)ease, meet = wave ? middle : fmaxf(*a, *b);
		k = k * k * (3.0f - 2.0f * k);
		*a += (meet - *a) * k;
		*b += (meet - *b) * k;
	}
}
