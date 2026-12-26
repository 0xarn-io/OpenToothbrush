/* What the display shows, and what swipes do.
 *
 * Two taps start brushing and one stops it, whatever is on the display. Up and down
 * change the speed while brushing. With the motor off, they open the menu:
 * left and right choose a setting, up and down change it. */
#ifndef UI_H
#define UI_H
#include "app.h"
#include "coach.h"
#include "touch.h"
#include "screen.h"
#include "settings.h"
#include "speed.h"

/* Everything on the display, small enough to hand from one task to another. */
typedef struct {
    bool on;
    char title[17];   /* words of at most 6 letters, so that each fits on a line */
    char main[17];    /* taller, or large digits */
    bool alarm;       /* pressing too hard: the title is taller too */
    bool inverted;    /* dark on light. The display does this itself */
    bool tick;        /* pressing just right */
    uint8_t bars;     /* battery, 0 to BARS, or NO_BATTERY */
    uint8_t progress; /* 0 to 100, a line at the bottom; 0 = none */
    bool menu;
    uint8_t item, items; /* place in the menu */
} view_t;

typedef enum { PAIR_NONE, PAIR_WAITING, PAIR_CODE, PAIR_DONE, PAIR_FAILED } pair_t;

typedef struct {
    direction_t dir;
    bool moved;       /* the pads are touched */
    bool full;        /* charging has finished */
    pair_t pair;
    uint32_t code;    /* PAIR_CODE: to be typed on the phone */
    bool gauge;       /* there is a working strain gauge */
    coach_state_t coach;
    cal_step_t cal;
    speed_step_t speed;
    bool slips;       /* the motor turns, but probably not the brush */
    touch_state_t touch;
} ui_in_t;

#define BARS 4
#define NO_BATTERY 255u

typedef struct {
    view_t view;
    uint32_t quiet_ms;    /* since the user last did something */
    uint32_t hard_ms;     /* how long the user has been pressing too hard */
    uint32_t note_ms;     /* a changed speed is shown for a moment */
    uint32_t last_run_ms; /* length of the last session, 0 = none since waking */
    state_t before;
    uint8_t item;         /* place in the menu */
    bool menu, finished;
    bool ask_pair;        /* the user wants to pair a phone; true for one step */
    bool ask_cal, end_cal; /* the same for calibrating the gauge: go on, or give up */
    bool ask_speed, end_speed; /* and for setting the motor's speed */
    uint8_t items;        /* how many the menu has now */
    uint8_t bars;
    bool locked;          /* travel lock: swipe right, then left, or put it on a charging pad */
    uint32_t unlock_ms;   /* left for the second swipe */
    fault_t fault;        /* the last one, until the next start or charge */
} ui_t;

void ui_init(ui_t *ui, bool locked);
/* Every ms, after app_step(). True: a setting changed. While `locked`, don't start the motor. */
bool ui_step(ui_t *ui, app_t *a, settings_t *s, const ui_in_t *in);
void ui_draw(const view_t *v, screen_t *s);
uint8_t ui_bars(uint16_t rest_mv);
#endif
