/* The radio messages, and the engine's sound. */
#include "rules/rules.h"
#include "rules/inside.h"

/* The panel moves to the left by two characters in each frame. New ones come in
 * at the places 40 and 41. 0xB6ED */
static uint16_t radio_put(uint16_t a)
{
    uint8_t c = radio_byte(a);

    if (c == 0xFF)
        return a;
    if (c == 0x80) {
        radio_text[40] = '0' + race.rival_secs / 10;
        radio_text[41] = '0' + race.rival_secs % 10;
        return a + 1;
    }
    radio_text[40] = c;
    radio_text[41] = ' ';
    c = radio_byte(++a);
    if (c == 0xFF)
        return a;
    radio_text[41] = c;
    return a + 1;
}

/* 0xB7FC */
static void radio_start(uint16_t a)
{
    race.say = a;
    race.radio = 0;
    race.radio_cells = 0;
}

/* 0xB85B: the message goes away now. */
void radio_away(void)
{
    race.radio = 0x0F;
    race.radio_left = 0x16;
}

/* 0xB727 */
void radio_frame(void)
{
    uint8_t n;

    if (race.radio == 0xF0) {
        if (race.radio_hold && !--race.radio_hold && !race.hold)
            radio_away();
        return;
    }
    if (race.radio == 0xFF)
        return;
    for (n = 0; n != 42; ++n)
        radio_text[n] = radio_text[n + 2];
    if (!race.radio) {
        ++race.radio_cells;
        race.say = radio_put(race.say);
        if (radio_byte(race.say) != 0xFF)
            return;
        if (race.radio_two) {
            race.say = race.say_two;
            race.radio_two = 0;
            return;
        }
        n = 0x16 - race.radio_cells;
        if (n < 4)
            race.radio = 0xF0;
        else {
            race.radio_left = (n >> 1) - 1;
            race.radio = 0x80;
        }
        race.radio_hold = race.radio_time;
        return;
    }
    if (--race.radio_left)
        return;
    if (race.radio == 0x80) {
        race.radio = 0xF0;
        return;
    }
    if (!race.radio_next) {
        race.radio = 0xFF;
        return;
    }
    if (race.radio_two_next) {
        race.say_two = race.say_two_next;
        race.radio_two_next = 0;
        race.radio_two = 0xFF;
    }
    race.radio_next = 0;
    radio_start(race.say_next);
}

/* 0xB7F5: one message waits at most. */
void say_dead(uint16_t a)
{
    if (race.radio == 0xFF)
        radio_start(a);
    else if (!race.radio_next) {
        race.radio_next = 0xFF;
        race.say_next = a;
    }
}

/* 0xB7F0 */
void say(uint16_t a)
{
    if (!race.dead)
        say_dead(a);
}

/* 0xB818: a message in two parts. */
void say_both_dead(uint16_t a, uint16_t b)
{
    if (race.radio == 0xFF) {
        radio_start(a);
        race.radio_two = 0xFF;
        race.say_two = b;
    } else if (!race.radio_next) {
        race.radio_next = 0xFF;
        race.say_next = a;
        race.radio_two_next = 0xFF;
        race.say_two_next = b;
    }
}

/* 0xB813 */
void say_both(uint16_t a, uint16_t b)
{
    if (!race.dead)
        say_both_dead(a, b);
}

/* 0xB7E1: in place of the one that is there. */
void say_now(uint16_t a)
{
    radio_away();
    race.radio_two = race.radio_two_next = 0;
    race.radio_next = 0xFF;
    race.say_next = a;
}

/* 0xAEEC */
void engine_mute(void)
{
    race.mute = 0xFF;
    ay_out(8, 0);
    ay_out(9, 0);
    ay_out(10, 0);
}

/* 0xAFC4: the period of the envelope is the note. The tones are 4, 8 and 3 times it. */
static void engine_note(void)
{
    uint16_t n = race.note, t;

    ay_out(11, (uint8_t)n);
    ay_out(12, (uint8_t)(n >> 8));
    t = n << 2;
    ay_out(0, (uint8_t)t);
    ay_out(1, (uint8_t)(t >> 8));
    t = n << 3;
    ay_out(2, (uint8_t)t);
    ay_out(3, (uint8_t)(t >> 8));
    t = n * 3;
    ay_out(4, (uint8_t)t);
    ay_out(5, (uint8_t)(t >> 8));
}

/* 0xAF90 */
void engine_start(void)
{
    race.note = race.note_to - 1;
    race.mute = 0;
    race.bang = 0;
    race.note_wait = 1;
    ay_out(7, race.mixer);
    ay_out(8, 0x10);
    ay_out(9, 0x10);
    ay_out(10, 0x10);
    ay_out(13, race.shape);
    engine_note();
}

/* 0xAF35: the note goes to that of the revs by 1, more slowly in a high gear. */
void engine_frame(void)
{
    if (race.mute)
        return;
    if (race.bang || (!race.note_set && race.gear && race.revs)) {
        if (--race.note_wait)
            return;
        if (race.bang) {
            engine_start();
            return;
        }
        race.note_wait = race.slip ? 1 : 4 - race.boost + race.gear;
    } else
        race.note_wait = 1;
    if (race.note_to == race.note)
        return;
    if (race.note_to < race.note)
        --race.note;
    else
        ++race.note;
    engine_note();
}

/* 0xB001: the note of the revs. The shape of the envelope tells if they fall. */
void engine_revs(uint8_t falls)
{
    uint8_t shape = falls ? 0x0C : 0x08;

    race.note_low = falls ? 0xFF : 0;
    race.note_to = (race.note_to & 0xFF00) | notes[race.revs >> 1];
    if (race.shape != shape) {
        race.shape = shape;
        ay_out(13, shape);
    }
}

/* 0xB8E0 */
void engine_bang(void)
{
    race.bang = 0xFF;
    race.note_wait = 5;
    ay_out(6, 0x1E);
    ay_out(7, 0x06);
    ay_out(9, 0x10);
    ay_out(10, 0x10);
    ay_out(12, 0x32);
    ay_out(13, 0x09);
}
