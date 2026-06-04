#include <stdint.h>
#if defined (ARMCM3)
  #include "ARMCM3.h"
#endif

/* 基礎宣告 */
void Default_Handler(void); 
extern uint32_t __INITIAL_SP;
extern void __PROGRAM_START(void);

void Reset_Handler(void);
void NMI_Handler(void)       __attribute__ ((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__ ((weak));
void SVC_Handler(void)       __attribute__ ((weak, alias("Default_Handler")));
void PendSV_Handler(void)    __attribute__ ((weak, alias("Default_Handler")));
void SysTick_Handler(void)   __attribute__ ((weak, alias("Default_Handler")));

/* 向量表：只留最基本的 */
extern const VECTOR_TABLE_Type __VECTOR_TABLE[240];
const VECTOR_TABLE_Type __VECTOR_TABLE[240] __VECTOR_TABLE_ATTRIBUTE = {
    (VECTOR_TABLE_Type)(&__INITIAL_SP),
    (VECTOR_TABLE_Type)Reset_Handler,
    (VECTOR_TABLE_Type)NMI_Handler,
    (VECTOR_TABLE_Type)HardFault_Handler,
    0, 0, 0, 0, 0, 0, 0,
    (VECTOR_TABLE_Type)SVC_Handler,
    0, 0,
    (VECTOR_TABLE_Type)PendSV_Handler,
    (VECTOR_TABLE_Type)SysTick_Handler
};

void Reset_Handler(void) { SystemInit(); __PROGRAM_START(); }
void HardFault_Handler(void) { while(1); }
void Default_Handler(void)   { while(1); }
