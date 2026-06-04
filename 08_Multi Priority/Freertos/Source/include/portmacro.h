/* 硬體的翻譯官，定義32位元的變數長怎樣 ，將為了讓大家都可以看得懂的port函數 轉成本地電腦看得懂的函數名稱*/

#ifndef PORTMACRO_H
#define PORTMACRO_H

#include <stdint.h>

/* 一. -------為了滿足FreeRTOS跨平台(大家的bit數不一定一樣)，所以先統一定義一些數據型態的名稱------------------------------------------- */
/* 定義stack的數據型別*/
typedef uint32_t StackType_t;

/* 定義時鐘的數據型別 */
typedef uint32_t TickType_t;

/* 基本類型 */
typedef uint32_t UBaseType_t;
typedef int32_t BaseType_t;

/* 二. ------硬體相關的常數定義--------------------------------------------------------------------------------------------------------- */
/* 定義最大延遲時間為TickType_t最大值 */
#define portMAX_DELAY ((TickType_t) 0xffffffffUL)

/* 找到ICSR的記憶體位子0xe000ed04，並且寫入1左移28bit，因為那個bit是PendSV，跟系統說幫我懸起一個pend中斷，準備進行任務切--------------------- */
/* ICSR(Interrupt control serveice register)的記憶體位子在0x000ed04 */
/* *(...) = ...進行寫入的動作 */
/* ( volatile uint32_t * ) 代表後面接的是一個記憶體位子 */

#define ICSR_ptr ((volatile uint32_t *)0xE000ED04)
#define portYIELD() (*ICSR_ptr = (1UL << 28UL))  /* 這邊會懸起pendsv，接下來讓pendsv來做context switch */


/* 三. --- Interrupt --------------------------------------------------------------------------------------------------------------------- */
#define portNVIC_INT_CTRL_REG    ( *( ( volatile uint32_t * ) 0xe000ed04 ) )
#define portVECTACTIVE_MASK      ( 0xFFUL ) /* 取低 8 或 9 位元 */
#define vPortClearBASEPRIFromISR()    vPortSetBASEPRI( 0 )

/* -- 1. 不帶返回值的「關閉」中斷------------------------------------------------- */
#define portDISABLE_INTERRUPTS() vPortRaiseBASEPRI()

static inline void vPortRaiseBASEPRI( void )
{
    uint32_t ulNewBASEPRI = configMAX_SYSCALL_INTERRUPT_PRIORITY; 
    __asm volatile
    (
        "msr basepri, %0 \n"
        "dsb             \n"
        "isb             \n"
        : : "r" (ulNewBASEPRI) : "memory"
    );
}

/* -- 2. 帶返回值的「關閉」中斷 --------------------------------------------------- */
#define portSET_INTERRUPT_MASK_FROM_ISR() ulPortRaiseBASEPRI()
static inline uint32_t ulPortRaiseBASEPRI( void ) 
{
    uint32_t ulReturn, ulNewBASEPRI = configMAX_SYSCALL_INTERRUPT_PRIORITY;

    __asm volatile
    (
        "mrs %0, basepri \n"  /* 1. 把 basepri 讀到第 0 個變數 (%0) */
        "msr basepri, %1 \n"  /* 2. 把第 1 個變數 (%1) 寫入 basepri */
        "dsb             \n"  /* 3. 數據同步屏障 */
        "isb             \n"  /* 4. 指令同步屏障 */
        
        : "=r" (ulReturn)     /* 輸出清單：ulReturn 對應到 %0 */
        : "r" (ulNewBASEPRI)  /* 輸入清單：ulNewBASEPRI 對應到 %1 */
        : "memory"            /* 損毀清單：告訴編譯器這會影響記憶體 */
    );

    return ulReturn;          /* 記得加分號！ */
}

/* -- 3. 不帶中斷保護的「開啟」中斷函數 ----------------------------------------- */
#define portENABLE_INTERRUPTS() vPortSetBASEPRI(0)
	
/* -- 4. 帶中斷保護的「開啟」中斷函數 ------------------------------------------- */
#define portCLEAR_INTERRUPT_MASK_FROM_ISR(X) vPortSetBASEPRI(X)
static inline void vPortSetBASEPRI( uint32_t ulBASEPRI )
{
    __asm volatile
    (
        "msr basepri, %0 \n"
        "dsb             \n"
        "isb             \n"
        : : "r" (ulBASEPRI) : "memory"
    );
}

/* -- 四. 定義進入和離開 critical section 的函數名稱 -------------------------------- */

/* 1. 修正拼字：CRITICAL (你原本寫 CRITAL 少了 I) */
#define portENTER_CRITICAL()                      vPortEnterCritical()
#define portEXIT_CRITICAL()                       vPortExitCritical()

/* 2. 這是最關鍵的：補上 configASSERT 需要的「接線」 */
/* 把通用的名稱對接到你寫好的 vPortRaiseBASEPRI */
#define portDISABLE_INTERRUPTS()                  vPortRaiseBASEPRI()

#define taskDISABLE_INTERRUPTS()                  portDISABLE_INTERRUPTS()
#define taskENABLE_INTERRUPTS()                   portENABLE_INTERRUPTS()

/* 3. 確保其餘巨集對接正確 */
#define portSET_INTERRUPT_MASK_FROM_ISR()         ulPortRaiseBASEPRI()
#define portCLEAR_INTERRUPT_MASK_FROM_ISR(X)      vPortSetBASEPRI(X)

/* 給 task.h 統一調用的介面 */
#define taskENTER_CRITICAL()                      portENTER_CRITICAL()
#define taskEXIT_CRITICAL()                       portEXIT_CRITICAL()




/* 3. IDLE TASK---------------------------------------------------------------- */
/* 暫存器位址定義 */
#define portNVIC_SYSTICK_CTRL_REG    (*((volatile uint32_t *) 0xe000e010))
#define portNVIC_SYSTICK_LOAD_REG    (*((volatile uint32_t *) 0xe000e014))
#define portNVIC_SYSPRI2_REG         (*((volatile uint32_t *) 0xe000ed20))

/* 時脈配置 */
#ifndef configSYSTICK_CLOCK_HZ
    #define configSYSTICK_CLOCK_HZ   configCPU_CLOCK_HZ
#endif

/* 位元操作定義 */
#define portNVIC_SYSTICK_CLK_BIT     (1UL << 2UL)
#define portNVIC_SYSTICK_INT_BIT     (1UL << 1UL)
#define portNVIC_SYSTICK_ENABLE_BIT  (1UL << 0UL)
#define portNVIC_PENDSV_PR1          ((uint32_t) 0x00ff0000)
#define portNVIC_SYSTICK_PRI         ((uint32_t) 0xff000000)

/* 4. 多優先權操作 ------------------------------------------------------------- */
/* -- (1) 當有人見來ready queue去看一下他所屬的優先級bit是否為0，若是就改 ---- */
#define portRECORD_READY_PRIORITY(uxPriority, uxReadyPriorities) (uxReadyPriorities) |= (1UL << (uxPriority) )

/* -- (2) 找出下一個victim取出來 ------------------- */
#define portGET_HIGHEST_PRIORITY(uxTopPriority, uxReadyPriorities) \
        uxTopPriority = (31UL - (uint32_t)__builtin_clz((uxReadyPriorities)))

/* -- (3) 當有人去waiting 檢查他所屬的優先級裡是否還有人在RQ等，若沒有就要把那個BIT清空 */
#define portRESET_READY_PRIORITY(uxPriority, uxReadyPriorities) \
        (uxReadyPriorities) &= ~(1UL << (uxPriority))












#endif /* PORTMACRO_H */