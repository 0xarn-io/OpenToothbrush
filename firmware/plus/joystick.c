#include "joystick.h"
#include "config.h"

#define PER_MT       820
#define SLIDE_ON     (PER_MT)          /* MEASURE. 1 mT, calculated signal at least 1.6 */
#define SLIDE_OFF    (PER_MT / 2)
#define AGREE        2
#define LEARN_SHIFT  6                 /* follows slow drift only */
#define STUCK_MS     10000u
#define WAKE_UNIT    (PER_MT * 40 / 128)

static int32_t size(int32_t v) { return v < 0 ? -v : v; }
static uint16_t tenth_mt(int16_t z) { return (uint16_t)(size(z) * 10 / PER_MT); }

static joy_dir_t direction(int32_t x, int32_t y, bool south, int32_t limit)
{
    int32_t head = JOY_TO_HEAD(x, y), right = JOY_TO_RIGHT(x, y);
    if (size(head) < limit && size(right) < limit) return JOY_NONE;
    /* CHECK on the first board. With the magnet the other way up, every reading changes sign. */
    if (south) { head = -head; right = -right; }
    if (size(head) >= size(right)) return head > 0 ? JOY_UP : JOY_DOWN;
    return right > 0 ? JOY_RIGHT : JOY_LEFT;
}

joy_dir_t joystick_update(joystick_t *j, int16_t x, int16_t y, int16_t z, uint16_t ms)
{
    if (!j->press.primed) { j->rest_x = x * 64; j->rest_y = y * 64; }
    /* The magnet may be fitted either way up. */
    bool pressed = hall_update(&j->press, tenth_mt(z), true, ms);

    int32_t dx = x - j->rest_x / 64, dy = y - j->rest_y / 64;
    joy_dir_t now = direction(dx, dy, z < 0, j->dir ? SLIDE_OFF : SLIDE_ON);
    /* A press also moves the field sideways if the magnet is off centre. */
    if (pressed || j->press.agree) now = JOY_NONE;

    if (now == j->dir) {
        j->agree = 0;
    } else if (now != j->candidate) {
        j->candidate = now;
        j->agree = 1;
    } else if (++j->agree >= AGREE) {
        j->agree = 0;
        j->dir = now;
        j->held_ms = 0;
        return now;
    }

    if (j->dir) {
        j->held_ms = (uint16_t)(j->held_ms + ms);
        if (j->held_ms >= STUCK_MS) { j->dir = JOY_NONE; j->rest_x = x * 64; j->rest_y = y * 64; }
    } else if (!pressed && !j->agree && !j->press.agree) {
        j->rest_x += dx * 64 / (1 << LEARN_SHIFT);
        j->rest_y += dy * 64 / (1 << LEARN_SHIFT);
    }
    return JOY_NONE;
}

static uint8_t wake_level(int32_t counts)
{
    int32_t n = (counts + WAKE_UNIT - 1) / WAKE_UNIT;
    return (uint8_t)(n > 127 ? 127 : n);
}

bool joystick_wake_levels(const joystick_t *j, uint8_t level[3])
{
    if (!j->press.primed) return false;
    level[0] = wake_level(size(j->rest_x / 64) + SLIDE_ON);
    level[1] = wake_level(size(j->rest_y / 64) + SLIDE_ON);
    level[2] = wake_level((j->press.rest_x64 / 64 + CFG_HALL_PRESS_MV) * PER_MT / 10);
    return true;
}

/* A joystick still held to one side must not be taken for one at rest. */
static int32_t rest_side(uint8_t level, int16_t v) { return size(v) >= level * WAKE_UNIT ? 0 : v * 64; }

void joystick_restore(joystick_t *j, const uint8_t level[3], int16_t x, int16_t y)
{
    int32_t z = level[2] * WAKE_UNIT * 10 / PER_MT - CFG_HALL_PRESS_MV;
    *j = (joystick_t){ .rest_x = rest_side(level[0], x), .rest_y = rest_side(level[1], y) };
    if (z > 0) j->press = (hall_t){ .rest_x64 = z * 64, .primed = true };
}

bool joystick_woke_by_press(const joystick_t *j, int16_t z)
{
    return j->press.primed && tenth_mt(z) * 64 >= j->press.rest_x64 + CFG_HALL_PRESS_MV * 64;
}
