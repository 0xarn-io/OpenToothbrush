#include "regs.h"

extern uint32_t _sdata, _edata, _sidata, _sbss, _ebss, _estack;
int main(void);
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void);
void SysTick_Handler(void);
void TIM16_IRQHandler(void);

void Reset_Handler(void)
{
    for (uint32_t *d = &_sdata, *s = &_sidata; d < &_edata;) *d++ = *s++;
    for (uint32_t *d = &_sbss; d < &_ebss;) *d++ = 0;
    SCB_VTOR = 0x08000000u;
    main();
    for (;;) { }
}

typedef void (*handler_t)(void);
/* Every interrupt that is not used lands in Default_Handler, which stops the motor. */
__attribute__((section(".vectors"), used)) static const handler_t vectors[16 + 32] = {
    (handler_t)&_estack,
    Reset_Handler,
    [2 ... 14] = Default_Handler,
    [15] = SysTick_Handler,
    [16 ... 16 + IRQ_TIM16 - 1] = Default_Handler,
    [16 + IRQ_TIM16] = TIM16_IRQHandler,
    [16 + IRQ_TIM16 + 1 ... 47] = Default_Handler,
};
