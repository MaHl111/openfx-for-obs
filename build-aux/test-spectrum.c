// SPDX-FileCopyrightText: 2026 OpenFX contributors
// SPDX-License-Identifier: GPL-2.0-or-later

/* Self-check: gcc -Isrc build-aux/test-spectrum.c -o test-spectrum -lm && ./test-spectrum */

#include "spectrum.h"
#include <stdio.h>
#include <string.h>

static struct spectrum s;

/* Frame-to-frame movement of a steady 110 Hz tone at 60 fps, relative to its size: 0 = stands still. */
static float wave_jitter(void)
{
	static float samples[SPECTRUM_SIZE];
	float shape[256] = {0}, last[256], moved = 0.0f, size = 0.0f;
	for (int frame = 0; frame < 120; frame++) {
		for (size_t i = 0; i < SPECTRUM_SIZE; i++)
			samples[i] =
				0.5f * sinf(2.0f * SPECTRUM_PI * 110.0f * (float)(i + (size_t)frame * 800) / 48000.0f);
		memcpy(last, shape, sizeof(last));
		wave_run(samples, 1440, 12, 0.3f, shape, 256);
		for (int i = 0; i < 256 && frame >= 60; i++) {
			moved += fabsf(shape[i] - last[i]);
			size += fabsf(shape[i]);
		}
	}
	return size > 0.0f ? moved / size : 1.0f;
}

int main(void)
{
	const float rate = 48000.0f, tones[] = {50.0f, 440.0f, 1000.0f, 15000.0f};
	static float samples[SPECTRUM_SIZE];
	int failed = 0;
	spectrum_init(&s);
	for (size_t t = 0; t < sizeof(tones) / sizeof(tones[0]); t++) {
		for (size_t i = 0; i < SPECTRUM_SIZE; i++)
			samples[i] = 0.5f * sinf(2.0f * SPECTRUM_PI * tones[t] * (float)i / rate);
		spectrum_run(&s, samples);
		float in = spectrum_band(&s, rate, tones[t] * 0.9f, tones[t] * 1.1f);
		float out = spectrum_band(&s, rate, tones[t] * 2.0f, tones[t] * 2.2f);
		int ok = in > 0.4f && in < 0.51f && out < 0.01f; /* a Hann window loses up to 1.4 dB between bins */
		printf("%s %.0f Hz: in band %.3f, an octave up %.5f\n", ok ? "ok  " : "FAIL", tones[t], in, out);
		failed |= !ok;
	}
	/* The band above the sample rate's limit must not read out of bounds. */
	failed |= !(spectrum_band(&s, rate, 30000.0f, 40000.0f) < 0.01f);
	for (int wave = 0; wave < 2; wave++) {
		float ring[64], before[64];
		int joined = 1;
		for (int i = 0; i < 64; i++)
			before[i] = ring[i] = i == 0 ? 0.3f
						     : 1.0f - (float)i / 63.0f; /* quiet first bar, loud second */
		close_loop(ring, 64, wave);
		for (int i = 0; i < 64; i++)
			joined &= wave || ring[i] >= before[i]; /* a spectrum is never lowered */
		joined &= fabsf(ring[0] - ring[63]) < 0.001f && ring[32] == before[32];
		printf("%s circle ends meet (%s)\n", joined ? "ok  " : "FAIL", wave ? "wave" : "spectrum");
		failed |= !joined;
	}
	float jitter = wave_jitter();
	printf("%s wave jitter %.4f\n", jitter < 0.02f ? "ok  " : "FAIL", jitter);
	return failed || !(jitter < 0.02f);
}
