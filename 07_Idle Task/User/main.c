#include "FreeRTOS.h"
#include "task.h"

portCHAR flag1;
portCHAR flag2;
extern List_t pxReadyTaskLists[ configMAX_PRIORITIES];
#define TASK_STACK_SIZE 128
#define configMINIMAL_STACK_SIZE 128

TaskHandle_t Task1_Handle;
#define TASK1_STACK_SIZE  128
StackType_t Task1Stack[TASK_STACK_SIZE];
TCB_t Task1TCB;

TaskHandle_t Task2_Handle;
#define TASK2_STACK_SIZE  128
StackType_t Task2Stack[TASK_STACK_SIZE];
TCB_t Task2TCB;

void delay(uint32_t count);
void Task1_Entry(void *p_arg);
void Task2_Entry(void *p_arg);

int main(void)
{
	/* 初始化ready queue */
	prvInitialiseTaskLists();
	
	/* 創建任務1 */
	Task1_Handle = 
	xTaskCreateStatic((TaskFunction_t)Task1_Entry,
	                  (char *)"Task1",
										(uint32_t)TASK1_STACK_SIZE,
										(void *)NULL,
										(StackType_t *)Task1Stack,
										(TCB_t *)&Task1TCB );
	
	/* 將task1加入到ready queue */
	/* pxReadyTasksList[0] 不放任務 他之後會用來放idle task */
	vListInsertEnd(&( pxReadyTaskLists[1]),&(((TCB_t *)(&Task1TCB))->xStateListItem));
	
		/* 創建任務2 */
	Task2_Handle = 
	xTaskCreateStatic((TaskFunction_t)Task2_Entry,
	                  (char *)"Task2",
										(uint32_t)TASK2_STACK_SIZE,
										(void *)NULL,
										(StackType_t *)Task2Stack,
										(TCB_t *)&Task2TCB );
	
	vListInsertEnd(&( pxReadyTaskLists[2]),&(((TCB_t *)(&Task2TCB))->xStateListItem));
										
										
	/* 啟動調度器 */
	vTaskStartScheduler();
	
  for (;;)
	{
		
	}
}


 /* 任務 1 */
void Task1_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag1 = 1;
        vTaskDelay( 2 );
				/* vTaskDelay() -> portYIELD懸起pendSV Handler -> 跳去Scheduler switch決定下一個執行者 -> 回到pendSV完成context switch */
        flag1 = 0;
        vTaskDelay( 2 );
    }
}

/* 任務 2 */
void Task2_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag2 = 1;
        vTaskDelay( 2 );
        flag2 = 0;
        vTaskDelay( 2 );
    }
}

/* 獲取空閒任務的內存 */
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