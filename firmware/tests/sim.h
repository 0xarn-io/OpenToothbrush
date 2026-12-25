/* A crude toothbrush: cell with internal resistance, motor, sensors. It checks
 * the logic, not the physics. */
#ifndef SIM_H
#define SIM_H
#include "app.h"
#include "guard.h"

#define ID_ORALB 2048
#define ID_SONIC 1016

typedef struct {
    app_t app;
    guard_t guard;
    in_t in;
    out_t out;
    uint32_t ms, motor_ms, starts;
    /* knobs */
    double cell_mv, cell_mohm, temp_c;
    double motor_ma;      /* at full duty, normal load */
    double limit_ma;      /* where the motor driver starts to limit; 2000 to 3000 */
    double resonance_hz;  /* 0 = flat */
    bool adc_dead;
    bool ignore_sleep;
} sim_t;

void sim_init(sim_t *s, wake_t wake);
void sim_step(sim_t *s);
void sim_run(sim_t *s, uint32_t ms);
void sim_press(sim_t *s);              /* 150 ms press, then release */
bool sim_start(sim_t *s);              /* boot, press, reach full drive */
bool sim_until(sim_t *s, state_t st, uint32_t max_ms);
uint16_t sim_ntc_code(double c);
#endif
