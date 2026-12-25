/* Only the PY32F002A registers and bits this firmware uses, so that no vendor
 * code has to be copied. tests/regs_check.c compares them with Puya's header. */
#ifndef REGS_H
#define REGS_H
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(a))

/* Cortex-M0+ */
#define SYST_CSR     REG(0xE000E010u)
#define SYST_RVR     REG(0xE000E014u)
#define SYST_CVR     REG(0xE000E018u)
#define NVIC_ISER    REG(0xE000E100u)
#define NVIC_ICER    REG(0xE000E180u)
#define NVIC_ICPR    REG(0xE000E280u)
#define SCB_VTOR     REG(0xE000ED08u)
#define SCB_AIRCR    REG(0xE000ED0Cu)
#define SCB_SCR      REG(0xE000ED10u)
#define AIRCR_RESET  0x05FA0004u
#define SCR_SLEEPDEEP (1u << 2)

#define RCC_BASE_    0x40021000u
#define RCC_CR       REG(RCC_BASE_ + 0x00u)
#define RCC_ICSCR    REG(RCC_BASE_ + 0x04u)
#define RCC_IOPENR   REG(RCC_BASE_ + 0x34u)
#define RCC_APBENR1  REG(RCC_BASE_ + 0x3Cu)
#define RCC_APBENR2  REG(RCC_BASE_ + 0x40u)
#define RCC_CCIPR    REG(RCC_BASE_ + 0x54u)
#define RCC_CSR      REG(RCC_BASE_ + 0x60u)
#define CR_HSIRDY         (1u << 10)
#define ICSCR_HSI_24M     (4u << 13)
#define IOPENR_A          (1u << 0)
#define IOPENR_B          (1u << 1)
#define APBENR1_PWR       (1u << 28)
#define APBENR1_LPTIM     (1u << 31)
#define CCIPR_LPTIM_LSI   (1u << 18)
#define APBENR2_TIM1      (1u << 11)
#define APBENR2_TIM16     (1u << 17)
#define APBENR2_ADC       (1u << 20)
#define CSR_LSION         (1u << 0)
#define CSR_LSIRDY        (1u << 1)
#define CSR_RMVF          (1u << 23)
#define CSR_SFTRSTF       (1u << 28)
#define CSR_IWDGRSTF      (1u << 29)
#define HSI_TRIM_24M REG(0x1FFF0F10u)  /* factory calibration */

#define PWR_CR1      REG(0x40007000u)
#define PWR_CR1_LPR_ (1u << 14)

#define IWDG_KR      REG(0x40003000u)
#define IWDG_PR      REG(0x40003004u)
#define IWDG_RLR     REG(0x40003008u)
#define IWDG_SR      REG(0x4000300Cu)

#define EXTI_BASE_   0x40021800u
#define EXTI_RTSR    REG(EXTI_BASE_ + 0x00u)
#define EXTI_FTSR    REG(EXTI_BASE_ + 0x04u)
#define EXTI_PR      REG(EXTI_BASE_ + 0x0Cu)
#define EXTI_EXTICR(n) REG(EXTI_BASE_ + 0x60u + 4u * (n))
#define EXTI_IMR     REG(EXTI_BASE_ + 0x80u)
#define EXTI_LINE_LPTIM (1u << 29)

#define LPTIM_BASE_  0x40007C00u
#define LPTIM_ICR_   REG(LPTIM_BASE_ + 0x04u)
#define LPTIM_IER_   REG(LPTIM_BASE_ + 0x08u)
#define LPTIM_CFGR_  REG(LPTIM_BASE_ + 0x0Cu)
#define LPTIM_CR_    REG(LPTIM_BASE_ + 0x10u)
#define LPTIM_ARR_   REG(LPTIM_BASE_ + 0x18u)
#define LPTIM_ARRM    (1u << 1)
#define LPTIM_DIV32   (5u << 9)
#define LPTIM_ENABLE  (1u << 0)
#define LPTIM_SNGSTRT (1u << 1)

typedef struct {
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR, IDR, ODR, BSRR, LCKR, AFR[2], BRR;
} gpio_t;
#define PORTA ((gpio_t *)0x50000000u)
#define PORTB ((gpio_t *)0x50000400u)

typedef struct {
    volatile uint32_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, CCER, CNT, PSC, ARR, RCR,
                      CCR1, CCR2, CCR3, CCR4, BDTR;
} tim_t;
#define T1  ((tim_t *)0x40012C00u)
#define T16 ((tim_t *)0x40014400u)
#define TIM_CEN       (1u << 0)
#define TIM_URS       (1u << 2)
#define TIM_ARPE      (1u << 7)
#define TIM_MMS_OC2REF (5u << 4)
#define TIM_UIE       (1u << 0)
#define TIM_UIF       (1u << 0)
#define TIM_UG        (1u << 0)
#define TIM_CC1E      (1u << 0)
#define TIM_CC4E      (1u << 12)
#define TIM_OSSI      (1u << 10)
#define TIM_OSSR      (1u << 11)
#define TIM_MOE       (1u << 15)

typedef struct {
    volatile uint32_t ISR, IER, CR, CFGR1, CFGR2, SMPR, r0[2], TR, r1, CHSELR, r2[5], DR;
} adc_t;
#define ADC ((adc_t *)0x40012400u)
#define ADC_CCR_REG   REG(0x40012708u)
#define ADC_EOC       (1u << 2)
#define ADC_CLEAR_ALL 0x9Eu
#define ADC_ADEN      (1u << 0)
#define ADC_ADSTART   (1u << 2)
#define ADC_ADSTP     (1u << 4)
#define ADC_ADCAL     (1u << 31)
#define ADC_EXTEN_RISING (1u << 10) /* EXTSEL = 0 is TIM1 TRGO */
#define ADC_OVRMOD    (1u << 12)
#define ADC_CK_DIV4   (2u << 28)
#define ADC_VREFEN    (1u << 22)
#define ADC_CH_VREFINT 12u

/* Interrupt numbers */
#define IRQ_EXTI0_1   5u
#define IRQ_LPTIM     17u
#define IRQ_TIM16     21u
#endif
