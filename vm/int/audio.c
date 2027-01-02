#include "vm.h"
#include "../locks.c"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define SDL_MAIN_HANDLED
#include <SDL.h>

#define AUDIO_RATE 48000
#define AUDIO_CHANNELS 2

/* one stream at a time: calls from other threads queue up behind this */
static pthread_mutex_t alock = PTHREAD_MUTEX_INITIALIZER;
static SDL_AudioDeviceID dev;
static int devms;		/* length of the device buffer */

/* alock must be held. a failed open is retried on the next call */
static int audio_open (void) {
	SDL_AudioSpec want = {0}, have;

	if (dev) return 1;
	SDL_SetMainReady();
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");	/* keep ctrl-c */
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) goto fail;

	want.freq = AUDIO_RATE;
	want.format = AUDIO_S32SYS;	/* guest words, as hload returns them */
	want.channels = AUDIO_CHANNELS;
	want.samples = 1024;
	/* no allowed changes: SDL converts if the device differs */
	dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (!dev) {
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		goto fail;
	}
	devms = have.samples * 1000 / have.freq + 1;
	return 1;
fail:
	fprintf(stderr, "tenuis audio: %s\n", SDL_GetError());
	return 0;
}

static int audio_play (const uint32_t *samples, Uint32 bytes) {
	int ok = 0;

	pthread_mutex_lock(&alock);
	if (audio_open() && SDL_QueueAudio(dev, samples, bytes) == 0) {
		SDL_PauseAudioDevice(dev, 0);
		while (SDL_GetQueuedAudioSize(dev) > 0 &&
		       SDL_GetAudioDeviceStatus(dev) == SDL_AUDIO_PLAYING)
			SDL_Delay(1);
		ok = SDL_GetQueuedAudioSize(dev) == 0;
		if (ok) SDL_Delay(devms);	/* let the device play its last buffer */
		else SDL_ClearQueuedAudio(dev);
	}
	pthread_mutex_unlock(&alock);
	return ok;
}

void int_audio (struct vm *vm) {
	word base = rload(vm, 0);
	word len = rload(vm, 1);
	word format = rload(vm, 2);
	uint32_t *samples;
	int ok;

	/* whole stereo frames only, and the byte count must fit SDL's u32 */
	if (format != 0 || len % AUDIO_CHANNELS || len > UINT32_MAX / 4) {
		rstore(vm, 0, 1);
		return;
	}
	if (len == 0) {
		rstore(vm, 0, 0);
		return;
	}

	/* fault before allocating anything */
	rlockmem(vm);
	checkrange(vm, base, len, VMPERM_R);
	checkperm(vm, base, len, VMPERM_R);
	samples = malloc((size_t)len * 4);
	if (samples)
		for (word i = 0; i < len; i++)
			samples[i] = hload(vm, base + i);
	frlockmem(vm);		/* other threads run while we play */

	ok = samples && audio_play(samples, len * 4);
	free(samples);
	rstore(vm, 0, !ok);
}
