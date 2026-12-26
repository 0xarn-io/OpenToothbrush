#ifndef CARTRIDGE_H
#define CARTRIDGE_H
#include "types.h"

#define LEVELS 3u /* gentle, medium, normal */

/* How to drive one cartridge type. */
typedef struct {
    uint16_t id_code;     /* centre of the ID band */
    drive_mode_t mode;
    uint16_t motor_mv[LEVELS]; /* average drive; duty is corrected for cell voltage */
    uint16_t r_comp_mohm; /* adds this times the current, to hold speed under load */
    uint16_t boost_max_mv; /* limit on that addition */
    uint16_t freq_hz;     /* DRIVE_AC */
    uint16_t sweep_lo_hz, sweep_hi_hz; /* 0 = no resonance search */
    uint16_t i_hard_ma;   /* stop at once */
    uint16_t i_start_ma;  /* the same, for the first CFG_START_MS */
    uint16_t i_stall_ma;  /* stop after stall_ms */
    uint16_t stall_ms;
    uint16_t start_stall_ms; /* the same, for the first CFG_START_MS */
    uint16_t i_min_ma;    /* below this the motor is not connected */
    uint16_t air_hz[LEVELS]; /* swings a second with nothing touching the brush */
    uint16_t ripple_x100; /* ripples of the motor's current in 100 swings; 0 = unknown */
    uint16_t i_press_ma;  /* red light above this; 0 = off */
} cartridge_t;

/* NULL if absent, shorted or unknown. */
const cartridge_t *cartridge_from_id(uint16_t id_code);
#endif
