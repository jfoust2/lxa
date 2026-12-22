#include "unity.h"

#include <SDL.h>
#include "sdl_keys.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static int key(SDL_Scancode sc, SDL_Keycode sym, int *qual)
{
    return sdl_key_event_to_rawkey(sc, sym, qual);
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
    RUN_TEST(test_unknown_key_is_0xff);
    return UNITY_END();
}
