/* PY32F002A hardware layer. NOT YET RUN ON HARDWARE.
 *
 * Sleep works by resetting: port_sleep() resets the chip, and port_boot() then
 * goes into Stop mode before the watchdog has been started. The watchdog cannot
 * be stopped once started, so this lets the chip sleep without waking up to
 * feed it, and every session begins from a clean state.
 *
 * The button is an analog sensor that cannot wake the chip by itself. While
 * asleep, the low-power timer wakes it 20 times a second for one quick look. */
#include "port.h"
#include "board.h"
#include "bridge.h"
#include "config.h"
#include "guard.h"
#include "hall.h"
#include "sense.h"

#define CPU_HZ     24000000u
#define PWM_TOP    1200u  /* 20 kHz */
#define BLANK      48u    /* sample current 2 us after the bridge turns on */
#define SPIN_LIMIT 100000u
#define SLOW_EVERY_RUN 8u /* one conversion in eight is a slow channel */
#define SLOW_EVERY     2u /* with the motor off */

#define LOOK_MS      50u   /* between button checks in sleep */
#define LOOK_FAST_MS  8u   /* when the last one looked like a press */

/* The Hall output needs a supply reading taken just before it, because it is a
 * true voltage and the ADC measures relative to the cell. */
static const uint8_t slow_channel[] = {
    ADC_CH_VREFINT, ADC_CH_HALL, ADC_CH_NTC,
    ADC_CH_VREFINT, ADC_CH_HALL, ADC_CH_ID,
    ADC_CH_VREFINT, ADC_CH_HALL, ADC_CH_STAT,
};
#define SLOW_COUNT (sizeof slow_channel / sizeof slow_channel[0])

/* Kept through the reset that starts and ends sleep. */
#define NOINIT __attribute__((section(".noinit")))
static NOINIT hall_t hall;
static NOINIT bool docked_at_sleep;

static guard_t guard;
static volatile bool motor_on, ticked, reversed;
static bridge_t phase[2];

static struct { uint8_t slot, slow, rounds; bool was_slow; } conv;
static charger_t charger;
static uint16_t hall_ms;
static bool docked;

static inline void irq_off(void) { __asm volatile("cpsid i" ::: "memory"); }
static inline void irq_on(void) { __asm volatile("cpsie i" ::: "memory"); }
static inline void wfi(void) { __asm volatile("dsb\n wfi" ::: "memory"); }

/* --- Pins --- */

enum { MODE_IN = 0, MODE_OUT = 1, MODE_AF = 2, MODE_ANALOG = 3 };
enum { PULL_NONE = 0, PULL_UP = 1, PULL_DOWN = 2 };

static void pin_mode(gpio_t *p, unsigned n, unsigned mode, unsigned pull)
{
    p->PUPDR = (p->PUPDR & ~(3u << (2 * n))) | pull << (2 * n);
    p->MODER = (p->MODER & ~(3u << (2 * n))) | mode << (2 * n);
}
static void pin_af(gpio_t *p, unsigned n, unsigned af)
{
    p->AFR[n / 8] = (p->AFR[n / 8] & ~(15u << (4 * (n % 8)))) | af << (4 * (n % 8));
}
static void pin_set(gpio_t *p, unsigned n, bool high) { p->BSRR = 1u << (high ? n : n + 16); }
static bool pin_get(gpio_t *p, unsigned n) { return p->IDR >> n & 1u; }
static void pin_out(gpio_t *p, unsigned n, bool high) { pin_set(p, n, high); pin_mode(p, n, MODE_OUT, PULL_NONE); }

/* At least 8 cycles each: 1 us at 8 MHz, a third of that at 24 MHz. */
static void delay_loops(uint32_t count)
{
    for (volatile uint32_t n = count; n; n--) { }
}

static void led(bool red, bool green)
{
    if (red || green) pin_out(PIN_LED, red);
    else pin_mode(PIN_LED, MODE_IN, PULL_NONE);
}

/* --- Motor --- */

/* Safe from any context. */
static void bridge_off(void)
{
    pin_set(PIN_DRV_EN, false);
    T1->BDTR = TIM_OSSI | TIM_OSSR; /* both inputs driven low */
    T16->CR1 = TIM_ARPE | TIM_URS;
    T1->CCR1 = T1->CCR4 = 0;
    T1->CCR2 = BLANK;               /* keep the ADC trigger going */
    motor_on = false;
}

static void bridge_load(void)
{
    const bridge_t *b = &phase[reversed];
    T1->CCR1 = b->in1;
    T1->CCR4 = b->in2;
    T1->CCR2 = b->sample;
}

static void bridge_drive(const drive_t *d)
{
    bridge_t fwd = bridge_compute(d->duty_pm, false, PWM_TOP, BLANK);
    bridge_t rev = bridge_compute(d->duty_pm, true, PWM_TOP, BLANK);
    irq_off();
    if (d->mode == DRIVE_OFF || guard.tripped) {
        bridge_off();
    } else {
        phase[0] = fwd;
        phase[1] = rev;
        if (d->mode == DRIVE_AC) {
            T16->ARR = d->half_period_us - 1u;
            T16->CR1 = TIM_ARPE | TIM_URS | TIM_CEN;
        } else {
            T16->CR1 = TIM_ARPE | TIM_URS;
            reversed = false;
        }
        bridge_load();
        T1->BDTR = TIM_OSSI | TIM_OSSR | TIM_MOE;
        pin_set(PIN_DRV_EN, true);
        motor_on = true;
    }
    irq_on();
}

void TIM16_IRQHandler(void)
{
    T16->SR = ~TIM_UIF;
    if (!motor_on) return;
    reversed = !reversed;
    bridge_load();
}

void SysTick_Handler(void)
{
    if (!guard_tick(&guard, motor_on)) bridge_off();
    ticked = true;
}

/* A crash: motor off, then wait for the watchdog. */
void Default_Handler(void)
{
    irq_off();
    bridge_off();
    for (;;) { }
}

/* --- Boot and sleep --- */

static void wake_line(unsigned line, unsigned port, bool rising, bool falling)
{
    unsigned shift = 8u * (line % 4u);
    EXTI_EXTICR(line / 4u) = (EXTI_EXTICR(line / 4u) & ~(3u << shift)) | port << shift;
    if (rising) EXTI_RTSR |= 1u << line;
    if (falling) EXTI_FTSR |= 1u << line;
    EXTI_IMR |= 1u << line;
}

/* One conversion started by software and waited for. */
static uint16_t convert_now(uint32_t channel, uint32_t sample_time)
{
    ADC->ISR = ADC_CLEAR_ALL;
    ADC->CHSELR = 1u << channel;
    ADC->SMPR = sample_time;
    ADC->CR |= ADC_ADSTART;
    for (uint32_t n = 2000; n && !(ADC->ISR & ADC_EOC); n--) { }
    return ADC->ISR & ADC_EOC ? (uint16_t)(ADC->DR & 0xFFFu) : 0;
}

/* Power the sensor, read it, and switch it off again. About 0.2 ms at 8 MHz. */
static bool look_at_button(uint16_t ms)
{
    pin_set(PIN_SENSORS_N, false);
    ADC_CCR_REG = ADC_VREFEN;
    ADC->CR = ADC_ADEN;
    delay_loops(20);
    uint16_t vref = convert_now(ADC_CH_VREFINT, 7u); /* 125 us; the sensor needs 100 to settle */
    uint16_t code = convert_now(ADC_CH_HALL, 4u);
    pin_set(PIN_SENSORS_N, true);
    ADC->CR = 0;
    ADC_CCR_REG = 0;

    bool before = hall.pressed;
    if (sense_batt_mv(vref) == 0 || code == 0) return false;
    return hall_update(&hall, sense_mv(code, vref), CFG_HALL_RISING, ms) && !before;
}

static wake_t sleep_until_wanted(void)
{
    const uint32_t irqs = 1u << IRQ_EXTI0_1 | 1u << IRQ_LPTIM;
    uint32_t ms = LOOK_MS, set_ms = 0;
    wake_t why;

    /* Interrupts stay masked: a pending one still ends WFI, but no handler runs. */
    irq_off();
    wake_line(WAKE_LINE_DOCK, WAKE_PORT_DOCK, true, true);
    EXTI_IMR |= EXTI_LINE_LPTIM;
    RCC_APBENR1 |= APBENR1_PWR | APBENR1_LPTIM;
    RCC_APBENR2 |= APBENR2_ADC;
    RCC_CSR |= CSR_LSION;
    for (uint32_t n = SPIN_LIMIT; n && !(RCC_CSR & CSR_LSIRDY); n--) { }
    RCC_CCIPR = CCIPR_LPTIM_LSI;
    LPTIM_CFGR_ = LPTIM_DIV32; /* 1024 Hz */
    LPTIM_IER_ = LPTIM_ARRM;
    ADC->CFGR1 = ADC_OVRMOD;
    ADC->CFGR2 = ADC_CK_DIV4; /* 2 MHz */
    ADC->CR = ADC_ADCAL;
    for (uint32_t n = SPIN_LIMIT; n && (ADC->CR & ADC_ADCAL); n--) { }
    ADC->CR = 0;
    NVIC_ISER = irqs;

    /* On the dock, charging stays off while nobody is watching. Off the dock the
     * pin floats, because driving it high costs 3 uA. */
    bool dock = !pin_get(PIN_DOCK_N);
    if (dock) pin_out(PIN_CHG_OFF, true);

    for (;;) {
        /* The timer runs on its own slow clock. Set it up before the look, so
         * that several of its cycles pass before it is started. */
        LPTIM_CR_ = 0;
        LPTIM_ICR_ = LPTIM_ARRM;
        LPTIM_CR_ = LPTIM_ENABLE;
        bool pressed = look_at_button((uint16_t)ms);
        if (pressed) { why = WAKE_BUTTON; break; }
        if (EXTI_PR & 1u << WAKE_LINE_DOCK || dock != docked_at_sleep) { why = WAKE_DOCK; break; }
        ms = hall.agree ? LOOK_FAST_MS : LOOK_MS;
        if (ms != set_ms) {
            LPTIM_ARR_ = ms;
            set_ms = ms;
            delay_loops(120);
        }
        NVIC_ICPR = 1u << IRQ_LPTIM;
        LPTIM_CR_ = LPTIM_ENABLE | LPTIM_SNGSTRT;
        PWR_CR1 |= PWR_CR1_LPR_;
        SCB_SCR |= SCR_SLEEPDEEP;
        wfi();
        SCB_SCR &= ~SCR_SLEEPDEEP;
        PWR_CR1 &= ~PWR_CR1_LPR_;
    }

    NVIC_ICER = irqs;
    LPTIM_IER_ = 0;
    LPTIM_CR_ = 0;
    EXTI_IMR = 0;
    EXTI_PR = 1u << WAKE_LINE_DOCK;
    NVIC_ICPR = irqs;
    irq_on();
    return why;
}

wake_t port_boot(void)
{
    RCC_IOPENR |= IOPENR_A | IOPENR_B;
    pin_out(PIN_DRV_EN, false);
    pin_out(PIN_IN1, false);
    pin_out(PIN_IN2, false);
    pin_out(PIN_SENSORS_N, true);
    pin_mode(PIN_LED, MODE_IN, PULL_NONE);
    pin_mode(PIN_CHG_OFF, MODE_IN, PULL_NONE);
    pin_mode(PIN_DOCK_N, MODE_IN, PULL_UP);

    uint32_t cause = RCC_CSR;
    RCC_CSR |= CSR_RMVF;
    if (!(cause & CSR_IWDGRSTF) && cause & CSR_SFTRSTF)
        return sleep_until_wanted(); /* we reset ourselves in order to sleep */
    hall = (hall_t){ 0 };
    return cause & CSR_IWDGRSTF ? WAKE_WATCHDOG : WAKE_POWER_ON;
}

void port_sleep(void)
{
    irq_off();
    bridge_off();
    docked_at_sleep = docked;
    __asm volatile("dsb");
    SCB_AIRCR = AIRCR_RESET;
    __asm volatile("dsb");
    for (;;) { }
}

/* --- Start --- */

static void watchdog_start(void)
{
    RCC_CSR |= CSR_LSION;
    IWDG_KR = 0xCCCCu;
    IWDG_KR = 0x5555u;
    IWDG_PR = 3u;   /* 32768 / 32 = 1024 Hz */
    IWDG_RLR = 511u; /* 0.5 s */
    for (uint32_t n = SPIN_LIMIT; n && IWDG_SR; n--) { }
    IWDG_KR = 0xAAAAu;
}

static void adc_next(void)
{
    conv.was_slow = ++conv.slot % (motor_on ? SLOW_EVERY_RUN : SLOW_EVERY) == 0;
    ADC->ISR = ADC_CLEAR_ALL;
    if (conv.was_slow) {
        ADC->CFGR1 = ADC_OVRMOD;
        ADC->SMPR = 7u; /* 239.5 cycles, 40 us: the reference and dividers are weak */
        ADC->CHSELR = 1u << slow_channel[conv.slow];
    } else {
        /* Triggered by TIM1, so that switching noise is the same every time. */
        ADC->CFGR1 = ADC_OVRMOD | ADC_EXTEN_RISING;
        ADC->SMPR = 4u; /* 28.5 cycles, 4.8 us */
        ADC->CHSELR = 1u << ADC_CH_I;
    }
    ADC->CR |= ADC_ADSTART;
}

static void adc_start(void)
{
    ADC->CFGR2 = ADC_CK_DIV4; /* 6 MHz */
    ADC->CR = ADC_ADCAL;
    for (uint32_t n = SPIN_LIMIT; n && (ADC->CR & ADC_ADCAL); n--) { }
    ADC_CCR_REG = ADC_VREFEN;
    delay_loops(60);
    ADC->CR = ADC_ADEN;
    delay_loops(60);
    adc_next();
}

void port_start(void)
{
    watchdog_start();

    RCC_ICSCR = (RCC_ICSCR & 0xFFFF0000u) | ICSCR_HSI_24M | (HSI_TRIM_24M & 0x1FFFu);
    for (uint32_t n = SPIN_LIMIT; n && !(RCC_CR & CR_HSIRDY); n--) { }
    RCC_APBENR2 |= APBENR2_TIM1 | APBENR2_TIM16 | APBENR2_ADC;

    /* TIM1: CH1 and CH4 drive the bridge, CH2 only times the ADC trigger. */
    T1->PSC = 0;
    T1->ARR = PWM_TOP - 1u;
    T1->CR2 = TIM_MMS_OC2REF;
    T1->CCMR1 = (6u << 4 | 1u << 3) | (7u << 12 | 1u << 11); /* CH1: PWM 1, CH2: PWM 2, preload */
    T1->CCMR2 = 6u << 12 | 1u << 11;                         /* CH4: PWM 1, preload */
    T1->CCER = TIM_CC1E | TIM_CC4E;
    T16->PSC = CPU_HZ / 1000000u - 1u;
    T16->ARR = 0xFFFFu;
    T16->CR1 = TIM_ARPE | TIM_URS;
    T16->EGR = TIM_UG;
    T16->SR = 0;
    T16->DIER = TIM_UIE;
    bridge_off();
    T1->EGR = TIM_UG;
    T1->CR1 = TIM_ARPE | TIM_CEN;
    pin_af(PIN_IN1, MOTOR_AF);
    pin_af(PIN_IN2, MOTOR_AF);
    pin_mode(PIN_IN1, MODE_AF, PULL_NONE);
    pin_mode(PIN_IN2, MODE_AF, PULL_NONE);

    pin_set(PIN_SENSORS_N, false);
    pin_mode(PIN_I_SENSE, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_NTC, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_ID, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_HALL, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_STAT, MODE_ANALOG, PULL_NONE);
    adc_start();

    NVIC_ISER = 1u << IRQ_TIM16;
    SYST_RVR = CPU_HZ / 1000u - 1u;
    SYST_CVR = 0;
    SYST_CSR = 7u;
}

/* --- Each millisecond --- */

void port_wait_tick(void)
{
    for (;;) {
        irq_off();
        bool t = ticked;
        ticked = false;
        if (!t) wfi(); /* wakes even though interrupts are masked, so no tick is lost */
        irq_on();
        if (t) return;
    }
}

void port_read(in_t *in)
{
    in->dock = docked = !pin_get(PIN_DOCK_N);
    if (hall_ms < UINT16_MAX) hall_ms++;
    in->guard_trip = guard.tripped;

    bool ok = ADC->ISR & ADC_EOC;
    uint16_t code = (uint16_t)(ADC->DR & 0xFFFu);
    if (ADC->CR & ADC_ADSTART) {
        ADC->CR |= ADC_ADSTP;
        for (uint32_t n = 1000; n && (ADC->CR & ADC_ADSTART); n--) { }
    }
    in->adc_ok = ok;
    in->i_fresh = ok && !conv.was_slow;
    if (ok && conv.was_slow) {
        switch (slow_channel[conv.slow]) {
        case ADC_CH_VREFINT: in->vref_code = code; break;
        case ADC_CH_NTC: in->ntc_code = code; break;
        case ADC_CH_ID: in->id_code = code; break;
        case ADC_CH_STAT: charger = sense_charger(sense_mv(code, in->vref_code)); break;
        case ADC_CH_HALL:
            /* The first round may see the sensor supply still rising. */
            if (conv.rounds && sense_batt_mv(in->vref_code))
                hall_update(&hall, sense_mv(code, in->vref_code), CFG_HALL_RISING, hall_ms);
            hall_ms = 0;
            break;
        }
        if (++conv.slow == SLOW_COUNT) {
            conv.slow = 0;
            if (conv.rounds < 2) conv.rounds++;
        }
        in->adc_ready = conv.rounds >= 2;
    } else if (ok) {
        in->i_code = code;
    }
    in->button = hall.pressed;
    in->chg_active = in->dock && charger == CHG_ACTIVE;
    in->chg_done = in->dock && charger == CHG_DONE;
    adc_next();
}

void port_write(const out_t *out)
{
    bridge_drive(&out->drive);
    led(out->led_red, out->led_green);
    pin_out(PIN_CHG_OFF, out->charge_inhibit);
}

void port_checkin(void)
{
    guard_checkin(&guard);
    IWDG_KR = 0xAAAAu;
}
