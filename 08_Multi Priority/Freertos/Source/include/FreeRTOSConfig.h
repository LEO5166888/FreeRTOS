/* 系統的說明書，決定CPU的頻率等等 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* 1. --- 基礎系統設定 ----------------------------------------------------------------------------------------------- */
/* 定義系統中的任務最多5個優先級0-4 */
#define configMAX_PRIORITIES    5
/* 定義系統時脈72NHz */
#define configCPU_CLOCK_HZ      ( ( unsigned long ) 72000000 )
	

/* 2. --- 中斷優先級設定 (與上面的式獨立的))----------------------------------------------------------------------------*/
/* 定義最低優先權為15(數字越大，優先權越低)*/
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15     // 最低優先級
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5      // 系統呼叫最高優先級 (通常設為 5)



/* 3. ---核心使用的硬體優先級定義，由於硬體只會看優先級暫存器的左邊4個bit，故把前面定義的15和5左移 4bit------------------*/
#define configKERNEL_INTERRUPT_PRIORITY         ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << 4 )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << 4 )



/* 4. --- 硬體中斷映射，FreeRTOS為了實現跨平台，所以他會用port來命名，但實際認這些handler還是得照stm32的規矩，故先把poer轉成stm32看得懂的------- */
#define vPortSVCHandler         SVC_Handler
#define xPortPendSVHandler      PendSV_Handler
#define xPortSysTickHandler     SysTick_Handler



/* 5. --- 若x=0表示某事件不成立，就會掉進這裡的for死迴圈空轉 -------------------------------------------------------------- */
#define configASSERT( x ) if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for( ;; ); }

#endif /* FREERTOS_CONFIG_H */

/* 6. --- 定義系統計數器 ------------------------------------------------------------------------------------------------- */
#define configTICK_RATE_HZ  ((TickType_t) 100 )

#define configMINIMAL_STACK_SIZE    ( ( unsigned short ) 128 )
#define configMAX_TASK_NAME_LEN     ( 16 )