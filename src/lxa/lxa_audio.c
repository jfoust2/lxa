/*
 * lxa_audio.c - sound output: Paula's four voices, mixed in stereo.
 *
 * A voice plays what audio.device gives it (EMU_CALL_AUDIO_PLAY) or, for
 * programs that use the hardware, what its registers say (AUDxLC, AUDxLEN,
 * AUDxPER, AUDxVOL and DMACON).  Voices 0 and 3 are on the left, 1 and 2 on
 * the right.  The mix follows the emulated clock, so it is the same in every
 * deterministic run; it goes to the host's sound output and, with
 * LXA_AUDIO_WAV=<file>, into a WAV file (also in the silent liblxa).
 *
 * audio.device notices the end of a sound at the next vertical blank, up to
 * 20 ms late, where the hardware goes on without a gap.  Its sounds are
 * therefore played AUDIO_DELAY later than asked for, and one that comes
 * while its predecessor still plays follows it immediately.
 */
#include "lxa_internal.h"
#include "lxa_memmap.h"
#include "lxa_vclock.h"
#include "lxa_audio.h"
#include "config.h"

#ifdef SDL2_FOUND
#include <SDL.h>
#endif

#define AUDIO_RATE   44100
#define AUDIO_DELAY  (AUDIO_RATE / 40)       /* 25 ms */
#define AUDIO_CLIPS  4
#define AUDIO_NEVER  UINT64_MAX
#define PERIOD_MIN   124

typedef struct {
    uint8_t *data;
    uint32_t length;
    uint32_t cycles;        /* 0: until stopped */
    uint64_t start, end;    /* output samples */
    bool     follows;       /* starts when the clip before it is done */
    uint16_t period, volume;
} audio_clip_t;

typedef struct {
    audio_clip_t clip[AUDIO_CLIPS];
    int      clips;
    double   clip_pos;
    /* the registers and what the DMA plays */
    uint32_t lc, ptr, left;
    uint16_t len, period, volume;
    double   dma_pos;
    bool     dma;
} audio_voice_t;

static audio_voice_t g_voice[4];
static uint64_t      g_out;             /* samples mixed so far */
static uint64_t      g_start_ns;
static bool          g_started, g_active;
static FILE         *g_wav;
static uint32_t      g_wav_bytes;
#ifdef SDL2_FOUND
static SDL_AudioDeviceID g_device;
static bool          g_device_failed;
static uint64_t      g_heard;           /* the last sample that was not silence */
#endif

static double period_step(uint16_t period)
{
    double clock = g_ntsc ? 3579545.0 : 3546895.0;

    return clock / (period < PERIOD_MIN ? PERIOD_MIN : period) / AUDIO_RATE;
}

static void clip_drop(audio_voice_t *v)
{
    free(v->clip[0].data);
    v->clips--;
    memmove(&v->clip[0], &v->clip[1], (size_t)v->clips * sizeof(v->clip[0]));
    v->clip_pos = 0;
}

/* the next sample of a voice times its volume */
static int voice_sample(audio_voice_t *v)
{
    int out = 0;

    while (v->clips && g_out >= v->clip[0].end)
        clip_drop(v);
    if (v->clips && g_out >= v->clip[0].start) {
        audio_clip_t *c = &v->clip[0];

        out = (int8_t)c->data[(uint32_t)v->clip_pos] * c->volume;
        v->clip_pos += period_step(c->period);
        while (v->clips && v->clip_pos >= v->clip[0].length) {
            double rest = v->clip_pos - v->clip[0].length;

            c = &v->clip[0];
            if (c->cycles != 1) {
                if (c->cycles)
                    c->cycles--;
                v->clip_pos = rest;
                continue;
            }
            clip_drop(v);
            if (!v->clips || !v->clip[0].follows)
                break;
            v->clip[0].start = g_out;
            v->clip_pos = rest;
        }
    }

    if (v->dma) {
        /* the restart of the buffer comes from Paula's clock (lxa_audio_reload) */
        uint32_t pos = v->dma_pos < v->left ? (uint32_t)v->dma_pos : v->left - 1;

        out += (int8_t)m68k_read_memory_8(v->ptr + pos) * v->volume;
        v->dma_pos += period_step(v->period);
    }
    return out;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static void wav_header(void)
{
    uint8_t h[44] = "RIFF....WAVEfmt \x10\0\0\0\1\0\2\0........\4\0\x10\0data";

    put32(h + 4, g_wav_bytes + 36);
    put32(h + 24, AUDIO_RATE);
    put32(h + 28, AUDIO_RATE * 4);
    put32(h + 40, g_wav_bytes);
    fseek(g_wav, 0, SEEK_SET);
    fwrite(h, 1, sizeof(h), g_wav);
    fseek(g_wav, 0, SEEK_END);
    fflush(g_wav);
}

static void block_out(const int16_t *mix, uint32_t n, bool sound)
{
    if (g_wav) {
        uint8_t b[4 * 512];

        for (uint32_t i = 0; i < n * 2; i++) {
            b[i * 2] = (uint8_t)mix[i];
            b[i * 2 + 1] = (uint8_t)((uint16_t)mix[i] >> 8);
        }
        fwrite(b, 4, n, g_wav);
        g_wav_bytes += n * 4;
    }
#ifdef SDL2_FOUND
    if (sound)
        g_heard = g_out;
    if (!config_get_audio_enabled() || g_device_failed || g_out - g_heard > AUDIO_RATE / 2)
        return;
    if (!g_device) {
        SDL_AudioSpec want;

        if (!sound)
            return;
        memset(&want, 0, sizeof(want));
        want.freq = AUDIO_RATE;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 1024;
        if (!(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) < 0)
            g_device_failed = true;
        else if (!(g_device = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0)))
            g_device_failed = true;
        if (g_device_failed) {
            DPRINTF(LOG_WARNING, "lxa: no sound output: %s\n", SDL_GetError());
            return;
        }
        SDL_PauseAudioDevice(g_device, 0);
    }
    /* 40 ms in hand against an uneven run; when the emulated time runs
     * ahead of the host's (more than 300 ms), leave some out */
    uint32_t queued = SDL_GetQueuedAudioSize(g_device) / 4;
    if (!queued) {
        static const int16_t silence[AUDIO_RATE / 25 * 2];
        SDL_QueueAudio(g_device, silence, sizeof(silence));
    }
    if (queued < AUDIO_RATE * 3 / 10)
        SDL_QueueAudio(g_device, mix, n * 4);
#else
    (void)sound;
#endif
}

/* mix up to this time */
static void mix_to(uint64_t ns)
{
    uint64_t now;

    if (!g_started) {
        const char *path = getenv("LXA_AUDIO_WAV");

        g_started = true;
        g_start_ns = ns;
        if (path && *path && (g_wav = fopen(path, "wb")))
            wav_header();
        g_active = g_wav != NULL;
#ifdef SDL2_FOUND
        g_active = g_active || config_get_audio_enabled();
#endif
    }
    if (ns <= g_start_ns)
        return;
    now = ((ns - g_start_ns) * AUDIO_RATE + 999999999u) / 1000000000u;
    if (now <= g_out)
        return;

    /* nobody listens, or the host slept: only the time goes on */
    if (!g_active || (!g_wav && now - g_out > AUDIO_RATE * 2)) {
        for (int i = 0; i < 4; i++)
            while (g_voice[i].clips)
                clip_drop(&g_voice[i]);
        g_out = now;
        return;
    }
    while (g_out < now) {
        int16_t mix[512 * 2];
        uint32_t n = 0;
        bool sound = false;

        for (; n < 512 && g_out < now; n++, g_out++) {
            int l = voice_sample(&g_voice[0]) + voice_sample(&g_voice[3]);
            int r = voice_sample(&g_voice[1]) + voice_sample(&g_voice[2]);

            l *= 2;             /* two voices of 127 * 64 fill 16 bits */
            r *= 2;
            sound = sound || l || r;
            mix[n * 2] = (int16_t)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
            mix[n * 2 + 1] = (int16_t)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
        }
        block_out(mix, n, sound);
    }
}

/* mix up to the present */
void lxa_audio_update(void)
{
    uint64_t before = g_out;

    paula_audio_update();
    mix_to(vclock_now_us() * 1000u);
    if (g_wav && g_out - before > AUDIO_RATE / 100)
        wav_header();
}

/* audio.device: play `length` samples `cycles` times */
void lxa_audio_play(uint32_t ch, uint32_t data, uint32_t length, uint32_t cycles, uint32_t period, uint32_t volume)
{
    audio_voice_t *v = &g_voice[ch & 3];
    audio_clip_t *c;

    lxa_audio_update();
    if (!g_active || !length || length > 0x20000 || v->clips == AUDIO_CLIPS)
        return;
    c = &v->clip[v->clips];
    c->data = malloc(length);
    if (!c->data)
        return;
    for (uint32_t i = 0; i < length; i++)
        c->data[i] = (uint8_t)m68k_read_memory_8(data + i);
    c->length = length;
    c->cycles = cycles;
    c->period = (uint16_t)period;
    c->volume = (uint16_t)(volume > 64 ? 64 : volume);
    c->start = g_out + AUDIO_DELAY;
    c->end = AUDIO_NEVER;
    c->follows = v->clips && v->clip[v->clips - 1].end == AUDIO_NEVER && v->clip[v->clips - 1].cycles;
    v->clips++;
}

/* audio.device: the sound of a voice was aborted or its channel freed */
void lxa_audio_stop(uint32_t ch)
{
    audio_voice_t *v = &g_voice[ch & 3];

    lxa_audio_update();
    for (int i = 0; i < v->clips; i++)
        if (v->clip[i].end == AUDIO_NEVER)
            v->clip[i].end = g_out + AUDIO_DELAY;
}

/* audio.device: ADCMD_PERVOL */
void lxa_audio_pervol(uint32_t ch, uint32_t period, uint32_t volume)
{
    audio_voice_t *v = &g_voice[ch & 3];

    lxa_audio_update();
    if (v->clips) {
        v->clip[v->clips - 1].period = (uint16_t)period;
        v->clip[v->clips - 1].volume = (uint16_t)(volume > 64 ? 64 : volume);
    }
}

/* a write to AUDxLCH ($DFF0A0) ... AUD3DAT ($DFF0DA) */
void lxa_audio_register(uint16_t reg, uint16_t value)
{
    audio_voice_t *v = &g_voice[((reg - 0x0a0) >> 4) & 3];

    lxa_audio_update();
    switch (reg & 0x0e) {
        case 0x0: v->lc = (v->lc & 0x0000ffff) | ((uint32_t)value << 16); break;
        case 0x2: v->lc = (v->lc & 0xffff0000) | (value & 0xfffe); break;
        case 0x4: v->len = value; break;
        case 0x6: v->period = value; break;
        case 0x8: v->volume = (value & 0x40) ? 64 : (value & 0x3f); break;
        default: break;
    }
}

/* Paula starts the buffer of a voice at this time */
void lxa_audio_reload(uint32_t ch, uint64_t ns)
{
    audio_voice_t *v = &g_voice[ch & 3];

    mix_to(ns);
    v->dma = true;
    v->ptr = v->lc;
    v->left = (v->len ? v->len : 65536u) * 2u;
    /* the next output sample is a little later */
    v->dma_pos = 0;
    if (ns >= g_start_ns)
        v->dma_pos = ((double)g_out / AUDIO_RATE - (double)(ns - g_start_ns) / 1e9) * AUDIO_RATE * period_step(v->period);
    if (v->dma_pos < 0)
        v->dma_pos = 0;
}

void lxa_audio_dma_off(uint32_t ch)
{
    lxa_audio_update();
    g_voice[ch & 3].dma = false;
}

void lxa_audio_shutdown(void)
{
    if (g_started)
        lxa_audio_update();
#ifdef SDL2_FOUND
    if (g_device) {
        /* let a program's last sound finish */
        for (int i = 0; i < 40 && !vclock_deterministic() && SDL_GetQueuedAudioSize(g_device); i++)
            SDL_Delay(10);
        SDL_CloseAudioDevice(g_device);
    }
    g_device = 0;
    g_device_failed = false;
    g_heard = 0;
#endif
    if (g_wav) {
        wav_header();
        fclose(g_wav);
    }
    g_wav = NULL;
    g_wav_bytes = 0;
    for (int i = 0; i < 4; i++)
        while (g_voice[i].clips)
            clip_drop(&g_voice[i]);
    memset(g_voice, 0, sizeof(g_voice));
    g_out = 0;
    g_started = g_active = false;
}
