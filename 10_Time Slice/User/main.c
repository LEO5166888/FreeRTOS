#include "FreeRTOS.h"
#include "task.h"


volatile portCHAR flag1;
volatile portCHAR flag2;
volatile portCHAR flag3;

/* 外部引用就緒列表（僅作展示用，若系統已有定義則不需要重複定義） */
extern List_t pxReadyTasksLists[ configMAX_PRIORITIES ];

/*
*************************************************************************
* 任務控制塊和 STACK
*************************************************************************
*/
TaskHandle_t Task1_Handle;
#define TASK1_STACK_SIZE          128
StackType_t Task1Stack[TASK1_STACK_SIZE];
TCB_t Task1TCB;

TaskHandle_t Task2_Handle;
#define TASK2_STACK_SIZE          128
StackType_t Task2Stack[TASK2_STACK_SIZE];
TCB_t Task2TCB;

TaskHandle_t Task3_Handle;
#define TASK3_STACK_SIZE          128
StackType_t Task3Stack[TASK3_STACK_SIZE];
TCB_t Task3TCB;
/*
*************************************************************************
* 函數聲明
*************************************************************************
*/
void delay (uint32_t count);
void Task1_Entry( void *p_arg );
void Task2_Entry( void *p_arg );
void Task3_Entry( void *p_arg );

/*
*************************************************************************
* main() 函數
*************************************************************************
*/
int main(void)
{
    /* 硬件初始化 */
    /* 將硬件相關的初始化放在這裡，如果是軟件仿真，則沒有相關初始化代碼 */

    /* 創建任務 1 */
   /* 修正後的 Task 1 創建 */
    /* Task 1 修改後 */
    xTaskCreateStatic( (TaskFunction_t)Task1_Entry,
                    (char *)"Task1",
                    (uint32_t)TASK1_STACK_SIZE,
                    (void *) NULL,
                    (UBaseType_t) 2,             /* 補上這行：優先級 1 */
                    (StackType_t *)Task1Stack,
                    (TCB_t *)&Task1TCB );

/* Task 2 修改後 */
    xTaskCreateStatic( (TaskFunction_t)Task2_Entry,
                    (char *)"Task2",
                    (uint32_t)TASK2_STACK_SIZE,
                    (void *) NULL,
                    (UBaseType_t) 2,             /* 補上這行：優先級 2 */
                    (StackType_t *)Task2Stack,
                    (TCB_t *)&Task2TCB );
										
    xTaskCreateStatic( (TaskFunction_t)Task3_Entry,
                    (char *)"Task3",
                    (uint32_t)TASK3_STACK_SIZE,
                    (void *) NULL,
                    (UBaseType_t) 3,             /* 補上這行：優先級 2 */
                    (StackType_t *)Task3Stack,
                    (TCB_t *)&Task3TCB );
										
		portDISABLE_INTERRUPTS();								
    /* 啟動調度器，開始多任務調度，啟動成功不返回 */
    vTaskStartScheduler();

    for (;;)
    {
        /* 系統啟動成功則不會到達這裡 */
    }
}

/*
*************************************************************************
* 函數實現
*************************************************************************
*/

/* 軟件延時 */
void delay (volatile uint32_t count)
{
    for (; count!=0; count--);
}

/* 任務 1 入口函數 */
void Task1_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag1 = 1;
        delay( 100000 ); /* 延時 2 個時鐘節拍，任務進入阻塞態 */
        flag1 = 0;
        delay(100000);
    }
}

/* 任務 2 入口函數 */
void Task2_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag2 = 1;
        delay( 100000 ); /* 延時 2 個時鐘節拍，任務進入阻塞態 */
        flag2 = 0;
        delay(100000); 
    }
}

void Task3_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag3 = 1;
        vTaskDelay( 1 ); /* 延時 2 個時鐘節拍，任務進入阻塞態 */
        flag3 = 0;
        vTaskDelay(1); /*去waiting queue */
    }
}

/* * 當 FreeRTOSConfig.h 中定義 configSUPPORT_STATIC_ALLOCATION 為 1 時，
 * 必須提供 vApplicationGetIdleTaskMemory 函數，用於給空閒任務分配記憶體。
 */
StackType_t IdleTaskStack[configMINIMAL_STACK_SIZE];
TCB_t IdleTaskTCB;

void vApplicationGetIdleTaskMemory( TCB_t **ppxIdleTaskTCBBuffer, 
                                    StackType_t **ppxIdleTaskStackBuffer, 
                                    uint32_t *pulIdleTaskStackSize )
{
    *ppxIdleTaskTCBBuffer = &IdleTaskTCB;
    *ppxIdleTaskStackBuffer = IdleTaskStack;
    *pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}