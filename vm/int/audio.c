#include "vm.h"
#include "../locks.c"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#define SDL_MAIN_HANDLED
#include <SDL.h>

#define AUDIO_RATE 48000
#define AUDIO_CHANNELS 2
#define AUDIO_MSBYTES (AUDIO_RATE / 1000 * AUDIO_CHANNELS * 4)
/* queueing blocks while this much is already waiting */
#define AUDIO_AHEAD (100 * AUDIO_MSBYTES)

/* modes, in register 2 */
#define AUDIO_PLAY 0
#define AUDIO_QUEUE 1
#define AUDIO_DRAIN 2

/* guards the device and queue; never held while sleeping */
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

/* wait until no more than max bytes are queued. returns with alock held,
 * or unlocked and 0 if the device stopped */
static int audio_wait (Uint32 max) {
	pthread_mutex_lock(&alock);
	while (SDL_GetQueuedAudioSize(dev) > max) {
		if (SDL_GetAudioDeviceStatus(dev) != SDL_AUDIO_PLAYING) {
			SDL_ClearQueuedAudio(dev);
			pthread_mutex_unlock(&alock);
			return 0;
		}
		pthread_mutex_unlock(&alock);
		SDL_Delay(1);
		pthread_mutex_lock(&alock);
	}
	return 1;
}

static int audio_queue (const uint32_t *samples, Uint32 bytes) {
	int ok;

	pthread_mutex_lock(&alock);
	ok = audio_open();
	pthread_mutex_unlock(&alock);
	if (!ok || !audio_wait(AUDIO_AHEAD)) return 0;

	ok = SDL_QueueAudio(dev, samples, bytes) == 0;
	if (ok) SDL_PauseAudioDevice(dev, 0);
	pthread_mutex_unlock(&alock);
	return ok;
}

/* wait until everything queued has played; ms is how much was waiting */
static int audio_drain (word *ms) {
	Uint32 queued = 0;
	int open, ms_device = 0;

	pthread_mutex_lock(&alock);
	open = dev != 0;
	if (open) {
		queued = SDL_GetQueuedAudioSize(dev);
		ms_device = devms;
	}
	pthread_mutex_unlock(&alock);

	*ms = queued / AUDIO_MSBYTES;
	if (!open) return 1;		/* nothing was ever queued */
	if (!audio_wait(0)) return 0;
	pthread_mutex_unlock(&alock);
	SDL_Delay(ms_device);		/* let the device play its last buffer */
	return 1;
}

void int_audio (struct vm *vm) {
	word base = rload(vm, 0);
	word len = rload(vm, 1);
	word mode = rload(vm, 2);
	uint32_t *samples;
	int ok;

	if (mode == AUDIO_DRAIN) {
		word ms;

		ok = audio_drain(&ms);
		rstore(vm, 0, !ok);
		rstore(vm, 1, ms);
		return;
	}

	/* whole stereo frames only, and the byte count must fit SDL's u32 */
	if ((mode != AUDIO_PLAY && mode != AUDIO_QUEUE) || len % AUDIO_CHANNELS || len > UINT32_MAX / 4) {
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
	frlockmem(vm);		/* other threads run while we wait */

	ok = samples && audio_queue(samples, len * 4);
	free(samples);
	if (ok && mode == AUDIO_PLAY) {
		word ms;

		ok = audio_drain(&ms);
	}
	rstore(vm, 0, !ok);
}
