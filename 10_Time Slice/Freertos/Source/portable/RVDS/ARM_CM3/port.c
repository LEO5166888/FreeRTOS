/* 用來實現FreeRTOS的移植性，也是將Port翻譯成 只有本台電腦看得懂的 */
/* psp是給任務使用的stack指標，msp是給系統使用的(如LR)) */

#include "FreeRTOS.h"
#include "task.h"

#define portINITIAL_XPSR    ( 0x01000000 )
extern BaseType_t xTaskIncrementTick( void );

/* --- CH5. Task -------------------------------------------------------------------------------------------------------------- */
/* -- 1. 初始化stack (在task.c中的建立任務裡有呼叫) ------------------------------- */
StackType_t *pxPortInitialiseStack( StackType_t *pxTopOfStack, TaskFunction_t pxCode, void *pvParameters)
{
	 /* */
	 pxTopOfStack--; 
	 *pxTopOfStack = portINITIAL_XPSR;  
	
	/* 放入program counter，這一個任務的程式執行位子，後面的oxff..是為了對齊 */
	 pxTopOfStack--; 
	 *pxTopOfStack = ( ( StackType_t ) pxCode ) & ( ( StackType_t ) 0xfffffffeUL );
	
	/* 照理說這格會放回傳地址，如果看到0x14141414表示任務出問題了 */	
   pxTopOfStack--; 
	 *pxTopOfStack = ( StackType_t ) 0x14141414;  
	 
	/* 往下五個分別經過R12, R3, R2, R1不存資料，而最後到R0存pvParameter */
	 pxTopOfStack -= 5;                                                   
   *pxTopOfStack = ( StackType_t ) pvParameters;     
	
   pxTopOfStack -= 8;                                                   
   return pxTopOfStack;
}

/* -- 2. 觸發SVC中斷，準備啟用第一個任務 ------------------------------------------- */
void prvStartFirstTask(void)
{
    __asm volatile  /* 安插組合語言 */
		(			
        " ldr r0, =0xE000ED08 \n" /* 將VTOR暫存器的位子load進r0 */
        " ldr r0, [r0]        \n" /* 獲取向量表位置 */
        " ldr r0, [r0]        \n" /* 獲取 MSP(main stack pointer 系統使用的stack)初始值 */
        " msr msp, r0         \n" /* 把剛剛得到的地址強行塞進msp，復位 MSP */
        " cpsie i             \n" /* 開啟普通中斷 */
        " cpsie f             \n" /* 開啟異常中斷 */
        " dsb                 \n" /* Data Synchronization Barrier，確保所有的記憶體存取（比如剛才讀取 VTOR）都已經「全部完成」。 */
        " isb                 \n" /* 強制 CPU 清空預讀的指令 */
        " svc 0               \n" /* 觸發 SVC 中斷 (會跳轉到 vPortSVCHandler) */
        " nop                 \n"
    );
}	


/* --4. SVC 中斷服務常式 (負責真正把第一個任務的暫存器彈出並執行) -------------------*/
__attribute__((naked)) void vPortSVCHandler( void )
{
    __asm volatile(
        " ldr r3, pxCurrentTCBConst2 \n" /* 獲取 pxCurrentTCB 指標的位址 */
        " ldr r1, [r3]               \n" /* 載入 pxCurrentTCB 的值 (這是一個指標，指向當前任務的 TCB) */ 
        " ldr r0, [r1]               \n" /* 取得 TCB 的第一個成員，即 pxTopOfStack (該任務目前棧頂位址) */
        " ldmia r0!, {r4-r11}        \n" /* 從r0的位子彈出 R4~R11 */
        " msr psp, r0                \n" /* 將r0設為新的stack top(PSP) */
        " isb                        \n"
        " mov r0, #0                 \n" /* 打開中斷 */
        " msr basepri, r0            \n" /* 將 BASEPRI 設為 0，代表開啟所有中斷 */
        " orr r14, #0xd              \n" /* LR = 0xFFFFFFFD，表示異常返回，叫cpu等等去psp準備開始作task1 */
        " bx r14                     \n" /* 異常返回，硬體自動恢復 PC, 直接進入 Task1執行任務 */
        " \n"
        " .align 4                   \n"
        " pxCurrentTCBConst2: .word pxCurrentTCB \n"
    );
}

/* -- 5. PendSV 中斷服務常式 (負責任務之間切換context switch) ----------------- */
void xPortPendSVHandler( void )
{
    __asm volatile(
        " mrs r0, psp                \n" /* 獲取當前任務的 PSP */
        " isb                        \n" /* 強制將pipeline裡面，後面進來的指令清空 */
        " \n"
        " ldr r3, pxCurrentTCBConst  \n" /* 先把當前執行任務的TCB存起來 */
        " ldr r2, [r3]               \n" 
        " \n"
        " stmdb r0!, {r4-r11}        \n" /* 把目前任務暫存器裡的參數R4~R11 存到當前任務堆疊 */
        " str r0, [r2]               \n" /* 更新新的stack top */
        " \n"
        " stmdb sp!, {r3, r14}       \n" /* 將 R3(pcCurrent) 和 LR(返回位子) 壓入 MSP 保護起來 */
        " cpsid i                    \n" /* 關中斷 */
        " bl vTaskSwitchContext      \n" /* 跳去scheduler選擇下一個被執行的任務 */
        " cpsie i                    \n" /* 開中斷 */
        " ldmia sp!, {r3, r14}       \n" /* 恢復 R3 和 LR */
        " \n"
        " ldr r1, [r3]               \n" /* 獲取新的 pxCurrentTCB */
        " ldr r0, [r1]               \n" /* r0 = 新任務的 pxTopOfStack */
        " ldmia r0!, {r4-r11}        \n" /* 從新任務堆疊恢復 R4~R11 */
        " msr psp, r0                \n" /* 更新 PSP 給新任務使用 */
        " isb                        \n"
        " bx r14                     \n" /* 異常返回，硬體自動跳到新任務 */
        " \n"
        " .align 4                   \n"
        " pxCurrentTCBConst: .word pxCurrentTCB \n"
    );
}

/* --- CH6. 進入和離開 critical section -------------------------------------------------------------------------------- */
static uint32_t uxCriticalNesting = 0xaaaaaaaa;

/* -- 1. 進入CS(不帶返回值)------------------------- */
void vPortEnterCritical(void)
{
	portDISABLE_INTERRUPTS();
	uxCriticalNesting ++; 
	
	if(uxCriticalNesting == 1) /* 第一次進入CS */
	{
		/* configassert在freertosconfig定義 */
		/* portNVIC_INT_CTRL_REG是一個0x1FF 九個1的數值 */
		/* portVECTACTIVE_MASK右邊9個bit表示系統的中斷任務，若其中一個亮就不可以插隊 */
		configASSERT ((portNVIC_INT_CTRL_REG & portVECTACTIVE_MASK) == 0);
	}
}
/* -- 2. 進入CS(帶返回值)------------------------- */
/* -- 3. 離開CS(不帶返回值)------------------------- */
void vPortExitCritical(void)
{
	configASSERT( uxCriticalNesting );
	uxCriticalNesting--;
	if(uxCriticalNesting == 0)
	{
		portENABLE_INTERRUPTS();
	}
}

/* -- 4. 離開CS(帶返回值)------------------------- */

/* --- CH7. 空任務-------------------------------------------------------------------------------------------------------- */
/* -- 1. 中斷服務函數 ---------------------------- */
void xPortSysTickHandler(void)
{
	/* 關中斷 */
	vPortRaiseBASEPRI();
	{
		if( xTaskIncrementTick() != pdFALSE)
		{
			taskYIELD();
		}
	}
	/* 開中斷 */
	vPortClearBASEPRIFromISR();
}

/* -- 2 . systick暫存器---------------------------- */
void vPortSetupTimerInterrupt (void)
{
	portNVIC_SYSTICK_LOAD_REG = (configSYSTICK_CLOCK_HZ / configTICK_RATE_HZ) - 1UL;
	portNVIC_SYSTICK_CTRL_REG = (portNVIC_SYSTICK_CLK_BIT | portNVIC_SYSTICK_INT_BIT | portNVIC_SYSTICK_ENABLE_BIT);
}

/* -- 3. 啟動調度器 -------------------------------- */
BaseType_t xPortStartScheduler(void)
{
	portNVIC_SYSPRI2_REG |= portNVIC_PENDSV_PR1;
	portNVIC_SYSPRI2_REG |= portNVIC_SYSTICK_PRI;
	
	vPortSetupTimerInterrupt();
	
	/* 去啟動第一個任務，這行下去CPU就交給FreeRTOS了 */
	prvStartFirstTask();
	
	/* 正常情況不會來這 */
	return pdTRUE;
}

/* -- 4. idle task記憶體 --------------------------- */

void vApplicationGetIdleTaskMemory( TCB_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );


