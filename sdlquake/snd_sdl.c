
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SDL_audio.h"
#include "SDL_byteorder.h"
#include "quakedef.h"

/*
 * PiXP (2026-12-16): the sound of this port as SDL Quake 1.0.9 had it gave the mixer the buffer of one
 * callback of SDL (512 frames) for its whole "DMA buffer", and painted into it from the callback and from
 * the game's thread alike: the game mixes a tenth of a second ahead, more than that buffer holds, into
 * memory SDL had already queued or was playing. What came out was the sound in pieces, out of order.
 * Now as the sound of Quake on a sound card is meant: the mixer has a ring of its own (a power of two,
 * as snd_mix.c masks its positions), the game's thread paints into it ahead of the place being played
 * (S_Update), and the callback of SDL only copies the next frames out of it and moves that place on.
 */

#define RING_SAMPLES 32768              /* samples of the ring, all channels: 16384 stereo frames */

static dma_t the_shm;
static int snd_inited;
static unsigned char *ring;             /* the mixer's buffer */
static int ring_bytes;                  /* its size */
static volatile int ring_pos;           /* where it is played, in bytes */
static int silence;                     /* the byte of a silent sample */
int snd_sdl_ahead;                      /* sample pairs SDL may take at once: the game paints that much further ahead */

extern int desired_speed;
extern int desired_bits;

static void paint_audio(void *unused, Uint8 *stream, int len)
{
	int pos, first;

	if ( !shm || !ring ) {
		memset(stream, 0, len);
		return;
	}

	pos = ring_pos;
	while ( len > 0 ) {
		first = ring_bytes - pos;
		if ( first > len )
			first = len;
		memcpy(stream, ring + pos, first);
		/* what was played is cleared: should the game fall behind, silence follows, not the sound of
		   a lap of the ring ago (heard as the ends of sounds repeating, and new ones a lap late) */
		memset(ring + pos, silence, first);
		stream += first;
		len -= first;
		pos += first;
		if ( pos >= ring_bytes )
			pos = 0;
	}
	ring_pos = pos;
}

qboolean SNDDMA_Init(void)
{
	SDL_AudioSpec desired, obtained;

	snd_inited = 0;

	/* Set up the desired format */
	desired.freq = desired_speed;
	switch (desired_bits) {
		case 8:
			desired.format = AUDIO_U8;
			break;
		case 16:
			if ( SDL_BYTEORDER == SDL_BIG_ENDIAN )
				desired.format = AUDIO_S16MSB;
			else
				desired.format = AUDIO_S16LSB;
			break;
		default:
        		Con_Printf("Unknown number of audio bits: %d\n",
								desired_bits);
			return 0;
	}
	desired.channels = 2;
	desired.samples = 512;
	desired.callback = paint_audio;

	/* Open the audio device: SDL converts when the device has another format */
	if ( SDL_OpenAudio(&desired, NULL) < 0 ) {
        	Con_Printf("Couldn't open SDL audio: %s\n", SDL_GetError());
		return 0;
	}
	memcpy(&obtained, &desired, sizeof(desired));

	/* The mixer's ring, silent */
	ring_bytes = RING_SAMPLES * ((obtained.format & 0xFF) / 8);
	ring = (unsigned char *)malloc(ring_bytes);
	if ( !ring ) {
		SDL_CloseAudio();
		return 0;
	}
	silence = (obtained.format == AUDIO_U8) ? 0x80 : 0;
	memset(ring, silence, ring_bytes);
	/* SDL asks for a buffer at a time and keeps two with the device */
	snd_sdl_ahead = 3 * desired.samples;
	ring_pos = 0;

	/* Fill the audio DMA information block */
	shm = &the_shm;
	shm->splitbuffer = 0;
	shm->samplebits = (obtained.format & 0xFF);
	shm->speed = obtained.freq;
	shm->channels = obtained.channels;
	shm->samples = RING_SAMPLES;
	shm->samplepos = 0;
	shm->submission_chunk = 1;
	shm->buffer = ring;

	snd_inited = 1;
	SDL_PauseAudio(0);
	return 1;
}

/* Nothing to send on: the callback of SDL takes the sound out of the ring. (S_Update_ calls this;
   without it the program linked with the name unresolved and ended there, 2026-12-22.) */
void SNDDMA_Submit(void)
{
}

int SNDDMA_GetDMAPos(void)
{
	/* in samples (all channels), as S_Update takes it */
	shm->samplepos = ring_pos / (shm->samplebits / 8);
	return shm->samplepos;
}

void SNDDMA_Shutdown(void)
{
	if (snd_inited)
	{
		SDL_CloseAudio();
		snd_inited = 0;
		shm = NULL;
		free(ring);
		ring = NULL;
	}
}

