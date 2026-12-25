/* Compile-time comparison of port/py32f002a/regs.h with Puya's own header.
 * Not part of the normal build, because the header is not in this repo. Get
 * py32f002ax5.h and the CMSIS core headers, then:
 *   arm-none-eabi-gcc -mcpu=cortex-m0plus -mthumb -fsyntax-only \
 *     -Iport/py32f002a -I<folder with the headers> tests/regs_check.c */
#include <stddef.h>
#include "py32f002ax5.h"

/* Names both headers define; ours are checked under a prefix. */
#undef ADC
#include "regs.h"

#define SAME(name, a, b) _Static_assert((uint32_t)(a) == (uint32_t)(b), name)
#define ADDR(base, type, field) ((base) + offsetof(type, field))

SAME("rcc", RCC_BASE_, RCC_BASE);
SAME("rcc icscr", 0x04, offsetof(RCC_TypeDef, ICSCR));
SAME("rcc iopenr", 0x34, offsetof(RCC_TypeDef, IOPENR));
SAME("rcc apbenr1", 0x3C, offsetof(RCC_TypeDef, APBENR1));
SAME("rcc apbenr2", 0x40, offsetof(RCC_TypeDef, APBENR2));
SAME("rcc csr", 0x60, offsetof(RCC_TypeDef, CSR));
SAME("hsirdy", CR_HSIRDY, RCC_CR_HSIRDY);
SAME("iop a", IOPENR_A, RCC_IOPENR_GPIOAEN);
SAME("iop b", IOPENR_B, RCC_IOPENR_GPIOBEN);
SAME("rcc ccipr", 0x54, offsetof(RCC_TypeDef, CCIPR));
SAME("lptim en", APBENR1_LPTIM, RCC_APBENR1_LPTIMEN);
SAME("lptim lsi", CCIPR_LPTIM_LSI, RCC_CCIPR_LPTIMSEL_0);
SAME("lptim", LPTIM_BASE_, LPTIM_BASE);
SAME("lptim icr", 0x04, offsetof(LPTIM_TypeDef, ICR));
SAME("lptim ier", 0x08, offsetof(LPTIM_TypeDef, IER));
SAME("lptim cfgr", 0x0C, offsetof(LPTIM_TypeDef, CFGR));
SAME("lptim cr", 0x10, offsetof(LPTIM_TypeDef, CR));
SAME("lptim arr", 0x18, offsetof(LPTIM_TypeDef, ARR));
SAME("lptim arrm", LPTIM_ARRM, LPTIM_IER_ARRMIE);
SAME("lptim arrm clear", LPTIM_ARRM, LPTIM_ICR_ARRMCF);
SAME("lptim presc", LPTIM_DIV32, LPTIM_CFGR_PRESC_2 | LPTIM_CFGR_PRESC_0);
SAME("lptim enable", LPTIM_ENABLE, LPTIM_CR_ENABLE);
SAME("lptim start", LPTIM_SNGSTRT, LPTIM_CR_SNGSTRT);
SAME("lptim exti", EXTI_LINE_LPTIM, EXTI_IMR_IM29);
SAME("irq lptim", IRQ_LPTIM, LPTIM1_IRQn);
SAME("lsirdy", CSR_LSIRDY, RCC_CSR_LSIRDY);
SAME("pwr en", APBENR1_PWR, RCC_APBENR1_PWREN);
SAME("tim1 en", APBENR2_TIM1, RCC_APBENR2_TIM1EN);
SAME("tim16 en", APBENR2_TIM16, RCC_APBENR2_TIM16EN);
SAME("adc en", APBENR2_ADC, RCC_APBENR2_ADCEN);
SAME("lsion", CSR_LSION, RCC_CSR_LSION);
SAME("rmvf", CSR_RMVF, RCC_CSR_RMVF);
SAME("sftrstf", CSR_SFTRSTF, RCC_CSR_SFTRSTF);
SAME("iwdgrstf", CSR_IWDGRSTF, RCC_CSR_IWDGRSTF);
SAME("hsi fs", ICSCR_HSI_24M, 4u << RCC_ICSCR_HSI_FS_Pos);
SAME("pwr", 0x40007000u, ADDR(PWR_BASE, PWR_TypeDef, CR1));
SAME("lpr", PWR_CR1_LPR_, PWR_CR1_LPR);
SAME("iwdg", 0x40003000u, IWDG_BASE);
SAME("iwdg sr", 0x0C, offsetof(IWDG_TypeDef, SR));
SAME("exti", EXTI_BASE_, EXTI_BASE);
SAME("exti ftsr", 0x04, offsetof(EXTI_TypeDef, FTSR));
SAME("exti pr", 0x0C, offsetof(EXTI_TypeDef, PR));
SAME("exti cr", 0x60, offsetof(EXTI_TypeDef, EXTICR));
SAME("exti imr", 0x80, offsetof(EXTI_TypeDef, IMR));
SAME("exticr spacing", 8, EXTI_EXTICR1_EXTI1_Pos);
SAME("gpioa", 0x50000000u, GPIOA_BASE);
SAME("gpiob", 0x50000400u, GPIOB_BASE);
SAME("gpio bsrr", offsetof(gpio_t, BSRR), offsetof(GPIO_TypeDef, BSRR));
SAME("gpio afr", offsetof(gpio_t, AFR), offsetof(GPIO_TypeDef, AFR));
SAME("tim1", 0x40012C00u, TIM1_BASE);
SAME("tim16", 0x40014400u, TIM16_BASE);
SAME("tim ccr1", offsetof(tim_t, CCR1), offsetof(TIM_TypeDef, CCR1));
SAME("tim bdtr", offsetof(tim_t, BDTR), offsetof(TIM_TypeDef, BDTR));
SAME("mms", TIM_MMS_OC2REF, TIM_CR2_MMS_2 | TIM_CR2_MMS_0);
SAME("cc1e", TIM_CC1E, TIM_CCER_CC1E);
SAME("cc4e", TIM_CC4E, TIM_CCER_CC4E);
SAME("ossi", TIM_OSSI, TIM_BDTR_OSSI);
SAME("ossr", TIM_OSSR, TIM_BDTR_OSSR);
SAME("moe", TIM_MOE, TIM_BDTR_MOE);
SAME("adc", 0x40012400u, ADC1_BASE);
SAME("adc ccr", 0x40012708u, ADC_BASE);
SAME("adc chselr", offsetof(adc_t, CHSELR), offsetof(ADC_TypeDef, CHSELR));
SAME("adc dr", offsetof(adc_t, DR), offsetof(ADC_TypeDef, DR));
SAME("eoc", ADC_EOC, ADC_ISR_EOC);
SAME("isr all", ADC_CLEAR_ALL, ADC_ISR_EOSMP | ADC_ISR_EOC | ADC_ISR_EOSEQ | ADC_ISR_OVR | ADC_ISR_AWD);
SAME("aden", ADC_ADEN, ADC_CR_ADEN);
SAME("adstart", ADC_ADSTART, ADC_CR_ADSTART);
SAME("adstp", ADC_ADSTP, ADC_CR_ADSTP);
SAME("adcal", ADC_ADCAL, ADC_CR_ADCAL);
SAME("exten", ADC_EXTEN_RISING, ADC_CFGR1_EXTEN_0);
SAME("ovrmod", ADC_OVRMOD, ADC_CFGR1_OVRMOD);
SAME("ck", ADC_CK_DIV4, ADC_CFGR2_CKMODE_1);
SAME("vrefen", ADC_VREFEN, ADC_CCR_VREFEN);
SAME("irq exti0", IRQ_EXTI0_1, EXTI0_1_IRQn);
SAME("irq tim16", IRQ_TIM16, TIM16_IRQn);
SAME("flash", 0x08000000u, FLASH_BASE);
SAME("flash size", 20u * 1024u, FLASH_SIZE);
SAME("ram end", 0x20000000u + 3u * 1024u - 1u, SRAM_END);
