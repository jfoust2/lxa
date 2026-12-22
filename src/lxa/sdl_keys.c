/*
 * sdl_keys.c - SDL keyboard events to Amiga raw key codes and qualifiers.
 * Kept apart from display.c so the tables can be unit-tested
 * (tests/unit/test_sdl_keys.c).
 */
#include "sdl_keys.h"

#ifdef SDL2_FOUND
#include <SDL.h>

/*
 * Convert SDL keycode to Amiga rawkey code
 * This is a simplified mapping for common keys
 */
int sdl_key_to_rawkey(int key)
{
    /* Amiga rawkey codes (from devices/rawkeycodes.h) */
    switch (key)
    {
        /* Letters */
        case SDLK_a: return 0x20;
        case SDLK_b: return 0x35;
        case SDLK_c: return 0x33;
        case SDLK_d: return 0x22;
        case SDLK_e: return 0x12;
        case SDLK_f: return 0x23;
        case SDLK_g: return 0x24;
        case SDLK_h: return 0x25;
        case SDLK_i: return 0x17;
        case SDLK_j: return 0x26;
        case SDLK_k: return 0x27;
        case SDLK_l: return 0x28;
        case SDLK_m: return 0x37;
        case SDLK_n: return 0x36;
        case SDLK_o: return 0x18;
        case SDLK_p: return 0x19;
        case SDLK_q: return 0x10;
        case SDLK_r: return 0x13;
        case SDLK_s: return 0x21;
        case SDLK_t: return 0x14;
        case SDLK_u: return 0x16;
        case SDLK_v: return 0x34;
        case SDLK_w: return 0x11;
        case SDLK_x: return 0x32;
        case SDLK_y: return 0x15;
        case SDLK_z: return 0x31;
        
        /* Numbers */
        case SDLK_0: return 0x0A;
        case SDLK_1: return 0x01;
        case SDLK_2: return 0x02;
        case SDLK_3: return 0x03;
        case SDLK_4: return 0x04;
        case SDLK_5: return 0x05;
        case SDLK_6: return 0x06;
        case SDLK_7: return 0x07;
        case SDLK_8: return 0x08;
        case SDLK_9: return 0x09;
        
        /* Function keys */
        case SDLK_F1: return 0x50;
        case SDLK_F2: return 0x51;
        case SDLK_F3: return 0x52;
        case SDLK_F4: return 0x53;
        case SDLK_F5: return 0x54;
        case SDLK_F6: return 0x55;
        case SDLK_F7: return 0x56;
        case SDLK_F8: return 0x57;
        case SDLK_F9: return 0x58;
        case SDLK_F10: return 0x59;
        
        /* Special keys */
        case SDLK_SPACE: return 0x40;
        case SDLK_BACKSPACE: return 0x41;
        case SDLK_TAB: return 0x42;
        case SDLK_RETURN: return 0x44;
        case SDLK_ESCAPE: return 0x45;
        case SDLK_DELETE: return 0x46;
        
        /* Cursor keys */
        case SDLK_UP: return 0x4C;
        case SDLK_DOWN: return 0x4D;
        case SDLK_RIGHT: return 0x4E;
        case SDLK_LEFT: return 0x4F;
        
        /* Modifiers */
        case SDLK_LSHIFT: return 0x60;
        case SDLK_RSHIFT: return 0x61;
        case SDLK_CAPSLOCK: return 0x62;
        case SDLK_LCTRL: return 0x63;
        case SDLK_LALT: return 0x64;
        case SDLK_RALT: return 0x65;
        case SDLK_LGUI: return 0x66;  /* Left Amiga */
        case SDLK_RGUI: return 0x67;  /* Right Amiga */
        
        default: return 0xFF;  /* Unknown key */
    }
}

/*
 * Keys sdl_key_to_rawkey() does not know, by position: the numeric keypad
 * (VideoScape 3D's manual camera control) and the punctuation keys of a
 * US keyboard.  *keypad is set for keypad keys (IEQUALIFIER_NUMERICPAD).
 */
int sdl_scancode_to_rawkey(int sc, bool *keypad)
{
    *keypad = true;
    switch (sc)
    {
        case SDL_SCANCODE_KP_0:        return 0x0F;
        case SDL_SCANCODE_KP_1:        return 0x1D;
        case SDL_SCANCODE_KP_2:        return 0x1E;
        case SDL_SCANCODE_KP_3:        return 0x1F;
        case SDL_SCANCODE_KP_4:        return 0x2D;
        case SDL_SCANCODE_KP_5:        return 0x2E;
        case SDL_SCANCODE_KP_6:        return 0x2F;
        case SDL_SCANCODE_KP_7:        return 0x3D;
        case SDL_SCANCODE_KP_8:        return 0x3E;
        case SDL_SCANCODE_KP_9:        return 0x3F;
        case SDL_SCANCODE_KP_PERIOD:   return 0x3C;
        case SDL_SCANCODE_KP_ENTER:    return 0x43;
        case SDL_SCANCODE_KP_MINUS:    return 0x4A;
        case SDL_SCANCODE_KP_DIVIDE:   return 0x5C;
        case SDL_SCANCODE_KP_MULTIPLY: return 0x5D;
        case SDL_SCANCODE_KP_PLUS:     return 0x5E;
        default: break;
    }
    *keypad = false;
    switch (sc)
    {
        case SDL_SCANCODE_GRAVE:          return 0x00;
        case SDL_SCANCODE_MINUS:          return 0x0B;
        case SDL_SCANCODE_EQUALS:         return 0x0C;
        case SDL_SCANCODE_BACKSLASH:      return 0x0D;
        case SDL_SCANCODE_LEFTBRACKET:    return 0x1A;
        case SDL_SCANCODE_RIGHTBRACKET:   return 0x1B;
        case SDL_SCANCODE_SEMICOLON:      return 0x29;
        case SDL_SCANCODE_APOSTROPHE:     return 0x2A;
        case SDL_SCANCODE_NONUSHASH:      return 0x2B;
        case SDL_SCANCODE_NONUSBACKSLASH: return 0x30;
        case SDL_SCANCODE_COMMA:          return 0x38;
        case SDL_SCANCODE_PERIOD:         return 0x39;
        case SDL_SCANCODE_SLASH:          return 0x3A;
        case SDL_SCANCODE_HELP:           return 0x5F;
        default:                          return 0xFF;
    }
}

/*
 * Convert SDL key modifiers to Amiga qualifier bits
 */
int sdl_mod_to_qualifier(int mod)
{
    int qual = 0;
    
    /* IEQUALIFIER bits from devices/inputevent.h */
    if (mod & KMOD_LSHIFT) qual |= 0x0001;  /* IEQUALIFIER_LSHIFT */
    if (mod & KMOD_RSHIFT) qual |= 0x0002;  /* IEQUALIFIER_RSHIFT */
    if (mod & KMOD_CAPS)   qual |= 0x0004;  /* IEQUALIFIER_CAPSLOCK */
    if (mod & KMOD_CTRL)   qual |= 0x0008;  /* IEQUALIFIER_CONTROL */
    if (mod & KMOD_LALT)   qual |= 0x0010;  /* IEQUALIFIER_LALT */
    if (mod & KMOD_RALT)   qual |= 0x0020;  /* IEQUALIFIER_RALT */
    if (mod & KMOD_LGUI)   qual |= 0x0040;  /* IEQUALIFIER_LCOMMAND */
    if (mod & KMOD_RGUI)   qual |= 0x0080;  /* IEQUALIFIER_RCOMMAND */
    
    return qual;
}

/*
 * Keypad stand-in for keyboards without a numeric keypad (MacBook,
 * laptops): with Control and Alt/Option held, these keys are the Amiga
 * keypad.  Returns 0xFF for keys that have no keypad role.
 *
 *     [ ( ]  [ ) ]  [ / ]  [ \ ]          ( )  /  *
 *     7 8 9  [ - ]                         7 8 9  -
 *     4 5 6  [ = + ]                       4 5 6  +
 *     1 2 3  Return                        1 2 3  Enter
 *     0      [ . ]                         0      .
 */
static int sdl_keypad_standin(int sc)
{
    switch (sc)
    {
        case SDL_SCANCODE_0:            return 0x0F;
        case SDL_SCANCODE_1:            return 0x1D;
        case SDL_SCANCODE_2:            return 0x1E;
        case SDL_SCANCODE_3:            return 0x1F;
        case SDL_SCANCODE_4:            return 0x2D;
        case SDL_SCANCODE_5:            return 0x2E;
        case SDL_SCANCODE_6:            return 0x2F;
        case SDL_SCANCODE_7:            return 0x3D;
        case SDL_SCANCODE_8:            return 0x3E;
        case SDL_SCANCODE_9:            return 0x3F;
        case SDL_SCANCODE_PERIOD:       return 0x3C;
        case SDL_SCANCODE_RETURN:       return 0x43;
        case SDL_SCANCODE_MINUS:        return 0x4A;
        case SDL_SCANCODE_EQUALS:       return 0x5E;
        case SDL_SCANCODE_LEFTBRACKET:  return 0x5A;
        case SDL_SCANCODE_RIGHTBRACKET: return 0x5B;
        case SDL_SCANCODE_SLASH:        return 0x5C;
        case SDL_SCANCODE_BACKSLASH:    return 0x5D;
        default:                        return 0xFF;
    }
}

/* the raw key + 1 each held key was sent as (0: not held), and whether
 * as a keypad key, so its release matches even when the modifiers were
 * let go first (index: SDL scancode) */
static unsigned short g_sent_as[SDL_NUM_SCANCODES];
static bool g_sent_keypad[SDL_NUM_SCANCODES];

int sdl_key_event_to_rawkey(int scancode, int keycode, int mod, bool down,
                            int *qualifier)
{
    bool keypad;
    int by_pos = sdl_scancode_to_rawkey(scancode, &keypad);
    int qual = sdl_mod_to_qualifier(mod);
    int rawkey;
    bool in_range = scancode > 0 && scancode < SDL_NUM_SCANCODES;

    if (!down && in_range && g_sent_as[scancode])
    {
        rawkey = g_sent_as[scancode] - 1;
        keypad = g_sent_keypad[scancode];
        g_sent_as[scancode] = 0;
        if (keypad)
            qual &= ~(0x0008 | 0x0010 | 0x0020);
        if (qualifier)
            *qualifier = qual | (keypad ? 0x0100 : 0);
        return rawkey;
    }

    if ((mod & KMOD_CTRL) && (mod & KMOD_ALT) &&
        (rawkey = sdl_keypad_standin(scancode)) != 0xFF)
    {
        /* keypad stand-in: the Amiga sees a keypad key, not Ctrl+Alt */
        keypad = true;
        qual &= ~(0x0008 | 0x0010 | 0x0020);  /* CONTROL, LALT, RALT */
    }
    else
    {
        /* the keypad by position, whatever Num Lock makes of it */
        rawkey = keypad ? by_pos : sdl_key_to_rawkey(keycode);
        if (rawkey == 0xFF)
            rawkey = by_pos;
    }

    if (down && in_range && rawkey != 0xFF)
    {
        g_sent_as[scancode] = (unsigned short)(rawkey + 1);
        g_sent_keypad[scancode] = keypad;
    }
    if (qualifier)
        *qualifier = qual | (keypad ? 0x0100 : 0);   /* IEQUALIFIER_NUMERICPAD */
    return rawkey;
}
#endif /* SDL2_FOUND */
