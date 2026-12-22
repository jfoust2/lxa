#include "unity.h"

#include <SDL.h>
#include "sdl_keys.h"

void setUp(void)
{
}

void tearDown(void)
{
}

/* press and release without modifiers; returns the press's raw key */
static int key(SDL_Scancode sc, SDL_Keycode sym, int *qual)
{
    int r = sdl_key_event_to_rawkey(sc, sym, KMOD_NONE, true, qual);
    int q;
    sdl_key_event_to_rawkey(sc, sym, KMOD_NONE, false, &q);
    return r;
}

void test_letters_and_digits_keep_their_codes(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x20, key(SDL_SCANCODE_A, SDLK_a, &q));
    TEST_ASSERT_EQUAL_HEX(0, q);
    TEST_ASSERT_EQUAL_HEX(0x0A, key(SDL_SCANCODE_0, SDLK_0, &q));
    TEST_ASSERT_EQUAL_HEX(0x44, key(SDL_SCANCODE_RETURN, SDLK_RETURN, &q));
}

/* VideoScape 3D: keypad 0 aborts the animation, Enter shows the next frame */
void test_keypad_keys_map_by_position_with_numericpad_qualifier(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x0F, key(SDL_SCANCODE_KP_0, SDLK_KP_0, &q));
    TEST_ASSERT_EQUAL_HEX(0x0100, q);
    TEST_ASSERT_EQUAL_HEX(0x43, key(SDL_SCANCODE_KP_ENTER, SDLK_KP_ENTER, &q));
    TEST_ASSERT_EQUAL_HEX(0x3E, key(SDL_SCANCODE_KP_8, SDLK_KP_8, &q));
    TEST_ASSERT_EQUAL_HEX(0x1D, key(SDL_SCANCODE_KP_1, SDLK_KP_1, &q));
    TEST_ASSERT_EQUAL_HEX(0x3C, key(SDL_SCANCODE_KP_PERIOD, SDLK_KP_PERIOD, &q));
    TEST_ASSERT_EQUAL_HEX(0x4A, key(SDL_SCANCODE_KP_MINUS, SDLK_KP_MINUS, &q));
    TEST_ASSERT_EQUAL_HEX(0x0100, q);
}

/* with Num Lock off the host reports cursor keycodes for the keypad */
void test_keypad_ignores_num_lock(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x3E, key(SDL_SCANCODE_KP_8, SDLK_UP, &q));
    TEST_ASSERT_EQUAL_HEX(0x0F, key(SDL_SCANCODE_KP_0, SDLK_INSERT, &q));
    TEST_ASSERT_EQUAL_HEX(0x0100, q);
}

void test_punctuation_keys_map_by_position(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x0B, key(SDL_SCANCODE_MINUS, SDLK_MINUS, &q));
    TEST_ASSERT_EQUAL_HEX(0x38, key(SDL_SCANCODE_COMMA, SDLK_COMMA, &q));
    TEST_ASSERT_EQUAL_HEX(0x39, key(SDL_SCANCODE_PERIOD, SDLK_PERIOD, &q));
    TEST_ASSERT_EQUAL_HEX(0x3A, key(SDL_SCANCODE_SLASH, SDLK_SLASH, &q));
    TEST_ASSERT_EQUAL_HEX(0x29, key(SDL_SCANCODE_SEMICOLON, SDLK_SEMICOLON, &q));
    TEST_ASSERT_EQUAL_HEX(0x1A, key(SDL_SCANCODE_LEFTBRACKET, SDLK_LEFTBRACKET, &q));
    TEST_ASSERT_EQUAL_HEX(0x00, key(SDL_SCANCODE_GRAVE, SDLK_BACKQUOTE, &q));
    TEST_ASSERT_EQUAL_HEX(0, q);
}

/* keyboards without a keypad: Control+Alt (Control+Option) with the
 * digit row and a few punctuation keys stand in for it */
void test_control_alt_digits_are_the_keypad(void)
{
    int q;
    int mod = KMOD_LCTRL | KMOD_LALT;
    TEST_ASSERT_EQUAL_HEX(0x0F, sdl_key_event_to_rawkey(SDL_SCANCODE_0, SDLK_0, mod, true, &q));
    TEST_ASSERT_EQUAL_HEX(0x0100, q);   /* NUMERICPAD, no CONTROL or ALT */
    TEST_ASSERT_EQUAL_HEX(0x0F, sdl_key_event_to_rawkey(SDL_SCANCODE_0, SDLK_0, mod, false, &q));
    TEST_ASSERT_EQUAL_HEX(0x43, sdl_key_event_to_rawkey(SDL_SCANCODE_RETURN, SDLK_RETURN, mod, true, &q));
    sdl_key_event_to_rawkey(SDL_SCANCODE_RETURN, SDLK_RETURN, mod, false, &q);
    TEST_ASSERT_EQUAL_HEX(0x3E, sdl_key_event_to_rawkey(SDL_SCANCODE_8, SDLK_8, KMOD_RCTRL | KMOD_RALT, true, &q));
    sdl_key_event_to_rawkey(SDL_SCANCODE_8, SDLK_8, KMOD_RCTRL | KMOD_RALT, false, &q);
    TEST_ASSERT_EQUAL_HEX(0x5E, sdl_key_event_to_rawkey(SDL_SCANCODE_EQUALS, SDLK_EQUALS, mod, true, &q));
    sdl_key_event_to_rawkey(SDL_SCANCODE_EQUALS, SDLK_EQUALS, mod, false, &q);
    TEST_ASSERT_EQUAL_HEX(0x5A, sdl_key_event_to_rawkey(SDL_SCANCODE_LEFTBRACKET, SDLK_LEFTBRACKET, mod, true, &q));
    sdl_key_event_to_rawkey(SDL_SCANCODE_LEFTBRACKET, SDLK_LEFTBRACKET, mod, false, &q);
    /* letters keep Control+Alt */
    TEST_ASSERT_EQUAL_HEX(0x20, sdl_key_event_to_rawkey(SDL_SCANCODE_A, SDLK_a, mod, true, &q));
    TEST_ASSERT_EQUAL_HEX(0x0018, q);
    sdl_key_event_to_rawkey(SDL_SCANCODE_A, SDLK_a, mod, false, &q);
}

/* one modifier alone leaves the digits alone */
void test_control_or_alt_alone_keeps_the_digits(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x01, sdl_key_event_to_rawkey(SDL_SCANCODE_1, SDLK_1, KMOD_LCTRL, true, &q));
    TEST_ASSERT_EQUAL_HEX(0x0008, q);
    sdl_key_event_to_rawkey(SDL_SCANCODE_1, SDLK_1, KMOD_LCTRL, false, &q);
    TEST_ASSERT_EQUAL_HEX(0x01, sdl_key_event_to_rawkey(SDL_SCANCODE_1, SDLK_1, KMOD_LALT, true, &q));
    sdl_key_event_to_rawkey(SDL_SCANCODE_1, SDLK_1, KMOD_LALT, false, &q);
}

/* letting go of Control+Option before the digit still releases the
 * keypad key that was pressed, not the digit */
void test_release_matches_the_press(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0x0F, sdl_key_event_to_rawkey(SDL_SCANCODE_0, SDLK_0, KMOD_LCTRL | KMOD_LALT, true, &q));
    TEST_ASSERT_EQUAL_HEX(0x0F, sdl_key_event_to_rawkey(SDL_SCANCODE_0, SDLK_0, KMOD_NONE, false, &q));
    TEST_ASSERT_EQUAL_HEX(0x0100, q);
    /* the next plain press is the digit again */
    TEST_ASSERT_EQUAL_HEX(0x0A, key(SDL_SCANCODE_0, SDLK_0, &q));
    TEST_ASSERT_EQUAL_HEX(0, q);
    /* raw key 0 (the ` key) is remembered too */
    TEST_ASSERT_EQUAL_HEX(0x00, sdl_key_event_to_rawkey(SDL_SCANCODE_GRAVE, SDLK_BACKQUOTE, KMOD_NONE, true, &q));
    TEST_ASSERT_EQUAL_HEX(0x00, sdl_key_event_to_rawkey(SDL_SCANCODE_GRAVE, SDLK_BACKQUOTE, KMOD_LCTRL | KMOD_LALT, false, &q));
}

void test_unknown_key_is_0xff(void)
{
    int q;
    TEST_ASSERT_EQUAL_HEX(0xFF, key(SDL_SCANCODE_F12, SDLK_F12, &q));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_letters_and_digits_keep_their_codes);
    RUN_TEST(test_keypad_keys_map_by_position_with_numericpad_qualifier);
    RUN_TEST(test_keypad_ignores_num_lock);
    RUN_TEST(test_punctuation_keys_map_by_position);
    RUN_TEST(test_control_alt_digits_are_the_keypad);
    RUN_TEST(test_control_or_alt_alone_keeps_the_digits);
    RUN_TEST(test_release_matches_the_press);
    RUN_TEST(test_unknown_key_is_0xff);
    return UNITY_END();
}
