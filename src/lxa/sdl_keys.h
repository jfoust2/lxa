/*
 * sdl_keys.h - SDL keyboard events to Amiga raw key codes (needs SDL2).
 */
#ifndef LXA_SDL_KEYS_H
#define LXA_SDL_KEYS_H

#include <stdbool.h>

/* SDL_Keycode -> raw key code, 0xFF when unknown */
int sdl_key_to_rawkey(int keycode);
/* SDL_Scancode -> raw key code by position, 0xFF when unknown;
 * *keypad is set for numeric keypad keys */
int sdl_scancode_to_rawkey(int scancode, bool *keypad);
/* SDL_Keymod -> IEQUALIFIER bits */
int sdl_mod_to_qualifier(int mod);
/* a key event: raw key code (0xFF unknown, no up prefix); *qualifier gets
 * the keyboard qualifiers, IEQUALIFIER_NUMERICPAD for keypad keys.
 * Control+Alt (Control+Option) with 0-9 - = . Return / \ [ ] stands in
 * for the numeric keypad; a release is sent as the key its press was. */
int sdl_key_event_to_rawkey(int scancode, int keycode, int mod, bool down,
                            int *qualifier);

#endif
