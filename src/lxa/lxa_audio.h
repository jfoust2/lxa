/* lxa_audio.h - sound output, see lxa_audio.c */
#ifndef LXA_AUDIO_H
#define LXA_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

void lxa_audio_update(void);
void lxa_audio_play(uint32_t ch, uint32_t data, uint32_t length, uint32_t cycles, uint32_t period, uint32_t volume);
void lxa_audio_stop(uint32_t ch);
void lxa_audio_pervol(uint32_t ch, uint32_t period, uint32_t volume);
void lxa_audio_register(uint16_t reg, uint16_t value);
void lxa_audio_dma(uint32_t ch, bool on);
void lxa_audio_shutdown(void);

#endif
