/* PY32F002A hardware layer. NOT YET RUN ON HARDWARE.
 *
 * Sleep works by resetting: port_sleep() resets the chip, and port_boot() then
 * goes into Stop mode before the watchdog has been started. The watchdog cannot
 * be stopped once started, so this lets the chip sleep without waking up to
 * feed it, and every session begins from a clean state. */
#include "port.h"
#include "board.h"
#include "bridge.h"
#include "guard.h"

#define CPU_HZ     24000000u
#define PWM_TOP    1200u  /* 20 kHz */
#define BLANK      48u    /* sample current 2 us after the bridge turns on */
#define SPIN_LIMIT 100000u
#define SLOW_EVERY 8u     /* one conversion in eight is a slow channel */

enum { SLOW_VREF, SLOW_NTC, SLOW_ID, SLOW_COUNT };
static const uint8_t slow_channel[SLOW_COUNT] = { ADC_CH_VREFINT, ADC_CH_NTC, ADC_CH_ID };

static guard_t guard;
static volatile bool motor_on, ticked, reversed;
static bridge_t phase[2];

static struct { uint8_t slot, slow, rounds; bool was_slow; } conv;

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

static void delay_us(uint32_t us)
{
    for (volatile uint32_t n = us * 3u; n; n--) { } /* at least 1 us per count */
}

/* --- Motor --- */

/* Safe from any context. */
static void bridge_off(void)
{
    pin_set(PIN_DRV_EN, false);
    T1->BDTR = TIM_OSSI | TIM_OSSR; /* both inputs driven low */
    T16->CR1 = TIM_ARPE | TIM_URS;
    T1->CCR3 = T1->CCR4 = 0;
    T1->CCR1 = BLANK;               /* keep the ADC trigger going */
    motor_on = false;
}

static void bridge_load(void)
{
    const bridge_t *b = &phase[reversed];
    T1->CCR3 = b->in1;
    T1->CCR4 = b->in2;
    T1->CCR1 = b->sample;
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

wake_t port_boot(void)
{
    RCC_IOPENR |= IOPENR_A | IOPENR_B | IOPENR_F;
    pin_out(PIN_DRV_EN, false);
    pin_out(PIN_IN1, false);
    pin_out(PIN_IN2, false);
    pin_out(PIN_BIAS, false);
    pin_out(PIN_GREEN, false);
    pin_out(PIN_RED, false);
    pin_out(PIN_INHIBIT, false);
    pin_mode(PIN_BUTTON, MODE_IN, PULL_UP);
    pin_mode(PIN_DOCK, MODE_IN, PULL_DOWN);
    pin_mode(PIN_CHRG, MODE_IN, PULL_UP);
    pin_mode(PIN_DONE, MODE_IN, PULL_UP);

    uint32_t cause = RCC_CSR;
    RCC_CSR |= CSR_RMVF;
    if (cause & CSR_IWDGRSTF) return WAKE_WATCHDOG;
    if (!(cause & CSR_SFTRSTF)) return WAKE_POWER_ON;

    /* We reset ourselves in order to sleep. Interrupts stay masked: a pending
     * one still ends WFI, but no handler runs. */
    irq_off();
    wake_line(WAKE_LINE_BUTTON, WAKE_PORT_BUTTON, false, true);
    wake_line(WAKE_LINE_DOCK, WAKE_PORT_DOCK, true, true);
    const uint32_t irqs = 1u << IRQ_EXTI0_1 | 1u << IRQ_EXTI2_3 | 1u << IRQ_EXTI4_15;
    pin_set(PIN_INHIBIT, true); /* no charging while nobody is watching */
    NVIC_ISER = irqs;
    RCC_APBENR1 |= APBENR1_PWR;
    PWR_CR1 |= PWR_CR1_LPR_;
    SCB_SCR |= SCR_SLEEPDEEP;

    uint32_t lines;
    while ((lines = EXTI_PR) == 0) wfi();

    SCB_SCR &= ~SCR_SLEEPDEEP;
    PWR_CR1 &= ~PWR_CR1_LPR_;
    EXTI_IMR = 0;
    EXTI_PR = lines;
    REG(0xE000E180u) = irqs; /* NVIC_ICER */
    NVIC_ICPR = irqs;
    irq_on();
    return lines & 1u << WAKE_LINE_BUTTON ? WAKE_BUTTON : WAKE_DOCK;
}

void port_sleep(void)
{
    irq_off();
    bridge_off();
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
    conv.was_slow = ++conv.slot % SLOW_EVERY == 0;
    ADC->ISR = ADC_CLEAR_ALL;
    if (conv.was_slow) {
        ADC->CFGR1 = ADC_OVRMOD;
        ADC->SMPR = 7u; /* 239.5 cycles, 40 us: the reference and dividers are weak */
        ADC->CHSELR = 1u << slow_channel[conv.slow];
    } else {
        /* Triggered by TIM1, so it always lands in the driven part of the cycle. */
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
    delay_us(20);
    ADC->CR = ADC_ADEN;
    delay_us(20);
    adc_next();
}

void port_start(void)
{
    watchdog_start();

    RCC_ICSCR = (RCC_ICSCR & 0xFFFF0000u) | ICSCR_HSI_24M | (HSI_TRIM_24M & 0x1FFFu);
    for (uint32_t n = SPIN_LIMIT; n && !(RCC_CR & CR_HSIRDY); n--) { }
    RCC_APBENR2 |= APBENR2_TIM1 | APBENR2_TIM16 | APBENR2_ADC;

    /* TIM1: CH3 and CH4 drive the bridge, CH1 only times the ADC trigger. */
    T1->PSC = 0;
    T1->ARR = PWM_TOP - 1u;
    T1->CR2 = TIM_MMS_OC1REF;
    T1->CCMR1 = 7u << 4 | 1u << 3;                          /* CH1: PWM 2, preload */
    T1->CCMR2 = (6u << 4 | 1u << 3) | (6u << 12 | 1u << 11); /* CH3, CH4: PWM 1, preload */
    T1->CCER = TIM_CC3E | TIM_CC4E;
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

    pin_set(PIN_BIAS, true);
    pin_mode(PIN_I_SENSE, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_NTC, MODE_ANALOG, PULL_NONE);
    pin_mode(PIN_ID, MODE_ANALOG, PULL_NONE);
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
    in->button = !pin_get(PIN_BUTTON);
    in->dock = pin_get(PIN_DOCK);
    in->chg_active = in->dock && !pin_get(PIN_CHRG);
    in->chg_done = in->dock && !pin_get(PIN_DONE);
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
        if (conv.slow == SLOW_VREF) in->vref_code = code;
        else if (conv.slow == SLOW_NTC) in->ntc_code = code;
        else in->id_code = code;
        if (++conv.slow == SLOW_COUNT) {
            conv.slow = 0;
            if (conv.rounds < 2) conv.rounds++; /* the first round may see the bias still rising */
        }
        in->adc_ready = conv.rounds >= 2;
    } else if (ok) {
        in->i_code = code;
    }
    adc_next();
}

void port_write(const out_t *out)
{
    bridge_drive(&out->drive);
    pin_set(PIN_GREEN, out->led_green);
    pin_set(PIN_RED, out->led_red);
    pin_set(PIN_INHIBIT, out->charge_inhibit);
}

void port_checkin(void)
{
    guard_checkin(&guard);
    IWDG_KR = 0xAAAAu;
}
