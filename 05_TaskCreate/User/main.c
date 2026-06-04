#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>

/*--- 1. Global Variable------------------------------------------------------------- */
volatile portCHAR flag1 = 0;
volatile portCHAR flag2 = 0;
extern List_t pxReadyTaskLists[ configMAX_PRIORITIES ];

/*--- 2. 宣告TCB與Stack-------------------------------------------------------------- */
TaskHandle_t Task1_Handle;
#define TASK1_STACK_SIZE  128
StackType_t Task1Stack[TASK1_STACK_SIZE];
TCB_t Task1TCB;

TaskHandle_t Task2_handle;
#define TASK2_STACK_SIZE  128
StackType_t Task2Stack[TASK2_STACK_SIZE];
TCB_t Task2TCB;

/*--- 3. 先聲明等等會用到的函數(任務)------------------------------------------------------ */
void delay (uint32_t count);
void Task1_Entry( void *p_arg );
void Task2_Entry( void *p_arg );

/*--- 4. main函數-------------------------------------------------------------------- */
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
	Task2_handle = 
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

  /* 延遲 */
void delay (uint32_t count)
{
	volatile uint32_t i;
	for(i=0; i<count; i++);
}

  /* 任務1 */
/* 任務 1 */
void Task1_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag1 = 1;
        delay( 1000000 ); /* 放大延遲時間，讓邏輯分析儀能抓到波形 */
        flag1 = 0;
        delay( 1000000 );
        
        /* 任務切換，這裡是手動切換 */
        taskYIELD();
    }
}

/* 任務 2 */
void Task2_Entry( void *p_arg )
{
    for ( ;; )
    {
        flag2 = 1;
        delay( 1000000 );
        flag2 = 0;
        delay( 1000000 );
        
        /* 任務切換，這裡是手動切換 */
        taskYIELD();
    }
}
	
										
