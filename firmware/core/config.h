/* Every tunable number in one place.
 * MEASURE = a guess that must be replaced by a bench measurement. */
#ifndef CONFIG_H
#define CONFIG_H

/* --- Session timing, ms --- */
/* The #ifndef values can be changed with -D for bench tests, never for use. */
#ifndef CFG_SESSION_MS
#define CFG_SESSION_MS        120000u  /* two minutes, pauses included */
#endif
#define CFG_SESSION_MIN_MS     60000u  /* range the user may choose from */
#define CFG_SESSION_MAX_MS    150000u  /* must stay below GUARD_MAX_ON_MS */
#define CFG_QUADRANT_MS        30000u
#define CFG_PAUSE_MS             400u  /* motor stops briefly at each quadrant */
#define CFG_RAMP_MS              600u  /* 0 to full drive */
/* A speed dip takes away this part of the drive, per mille. In simulation the brush slows from 68 to 46 Hz, or from 43 to 23
 * at the lowest level and pressed hard. At half the drive it stands still there. MEASURE */
#define CFG_DIP_PM               250u
#define CFG_DIP_DOWN              10u  /* per mille in a ms */
#define CFG_DIP_UP                 3u  /* slower, to limit the current */
#define CFG_DIP_SETTLE_MS        200u  /* after a dip, until current and pressure can be trusted */
#define CFG_START_MS            1000u  /* the limits for starting apply this long after each start or pause */
#define CFG_IDLE_SLEEP_MS       2000u
#define CFG_READY_TIMEOUT_MS     300u  /* sensors must answer by then */

/* --- Independent guard, runs in the tick interrupt --- */
#ifndef GUARD_MAX_ON_MS
#define GUARD_MAX_ON_MS       180000u  /* hard limit on one session */
#endif
#define GUARD_OFF_RESET_MS      2000u  /* longer than CFG_PAUSE_MS */
#define GUARD_MAIN_TIMEOUT_MS     50u  /* main loop must check in */

/* --- Button --- */
#define CFG_BTN_MS                30u
#define CFG_BTN_RUN_MS            80u  /* more filtering beside a running motor */

/* Linear Hall sensor (DRV5053RA), mV. A press is calculated to give at least 82,
 * typically 200. MEASURE. */
#define CFG_HALL_PRESS_MV         40
#define CFG_HALL_RELEASE_MV       20
#define CFG_HALL_AGREE             2   /* samples in a row */
#define CFG_HALL_LEARN_MS         50u
#define CFG_HALL_STUCK_MS      10000u
#define CFG_HALL_RISING         true   /* magnet's north pole faces the board */

/* --- Cell: LiFePO4, mV --- */
#define CFG_BATT_START_MV       3000u  /* at rest, needed to start */
#define CFG_BATT_LOW_MV         3150u  /* at rest, warn */
#define CFG_BATT_STOP_MV        2800u  /* under load; the motor driver needs 2700 */
#define CFG_BATT_STOP_MS         500u
#define CFG_BATT_CRIT_MV        2600u
#define CFG_BATT_CRIT_MS          60u
#define CFG_BATT_OVER_MV        3900u  /* not a LiFePO4 cell, or a bad reading */
#define CFG_VREFINT_MV          1200u

/* --- Cell temperature, C --- */
#define CFG_RUN_T_MIN              0
#define CFG_RUN_T_MAX             50   /* a brushed motor shares the air with the cell */
#define CFG_START_T_MAX           44   /* so a stop for heat also waits for cooling */
#ifndef CFG_CHG_T_MIN
#define CFG_CHG_T_MIN              2
#endif
#ifndef CFG_CHG_T_MAX
#define CFG_CHG_T_MAX             43   /* cell limit is typically 45 */
#endif
#define CFG_T_HYST                 3

/* --- Charging --- */
#define CFG_DOCK_MS               50u
#ifndef CFG_CHARGE_MAX_MS
#define CFG_CHARGE_MAX_MS   (5u * 3600u * 1000u)  /* a normal charge takes 3 to 4 h */
#endif
#define CFG_CHG_OVER_MV         3800u  /* charger ends by 3650, protection trips at 3750 +-25 */
#define CFG_CHG_OVER_MS          500u
#define CFG_DONE_SHOW_MS       60000u
#define CFG_NOT_CHARGING_MS  600000u  /* docked but no charge: give up and sleep */
#define CFG_HOLD_MAX_MS (4u * 3600u * 1000u) /* too hot or cold to charge: give up and sleep */

/* --- Current sense --- */
#define CFG_SHUNT_MOHM            80u  /* low-side shunt, no amplifier */
#define CFG_I_DUTY_MIN           150u  /* per mille; see read_sensors() */
#define CFG_I_ZERO_MAX            40u  /* ADC codes; more means a broken sense path */
#define CFG_HARD_OC_SAMPLES        5u  /* quick, because a jam loads the gears. The
                                        * driver itself limits at 2.0 to 3.0 A */
#define CFG_TRIM_MIN             750u  /* per mille, for motors that run faster or slower than usual */
#define CFG_TRIM_MAX            1300u
#define CFG_ENV_BAD_MS           100u  /* cartridge or temperature wrong for this long */
#define CFG_OPEN_MS              500u
#define CFG_SENSE_LOST_MS         20u

#endif
