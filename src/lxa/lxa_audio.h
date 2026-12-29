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
void lxa_audio_reload(uint32_t ch, uint64_t ns);
void lxa_audio_dma_off(uint32_t ch);
void lxa_audio_shutdown(void);

/* lxa_custom.c: Paula's clock and the CPU's interrupt line */
void paula_audio_update(void);
void paula_audio_reset(void);
uint32_t paula_audio_slice(uint32_t cycles);
void lxa_irq_vblank(bool on);
bool lxa_irq_chips(void);
void lxa_irq_changed(void);

/* lxa_cia.c */
void cia_reset(void);
uint16_t cia_update(void);
uint64_t cia_next(uint16_t intena);

#endif
