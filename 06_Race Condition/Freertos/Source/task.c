/* 先定義一下任務執行會用到的函式 */

#include "FreeRTOS.h"
#include "task.h"

/* --- 一. 宣告global variable -------------------------------------------------------------------- */

/* -- 指向目前正在cpu裡面運行的TCB ----- */
TCB_t * volatile pxCurrentTCB = NULL;

/* -- 宣告一個陣列，型態是List_t--- */
/* 陣列中有五個head node分別表示五種優先級，後面會有其他相同優先級的任務排隊 */
List_t pxReadyTaskLists [ configMAX_PRIORITIES ]; 

/* -- 系統心跳計數器 ------------ */
static volatile TickType_t xTickCount = ( TickType_t ) 0U;

/* -- 宣告TCB ------------------- */
extern TCB_t Task1TCB;  /* extern是告訴系統Task1TCB在別的地方宣告(main.c) */
extern TCB_t Task2TCB;

/* ---  二. 開始宣告實作函示 ----------------------------------------------------------------------- */

/* -- 1. 初始化所有優先級的Ready Queue(5個) --------------------- */
void prvInitialiseTaskLists( void )
{
	UBaseType_t i;
	for( i = ( UBaseType_t ) 0U; i < (UBaseType_t ) configMAX_PRIORITIES; i++)
	{
		vListInitialise( &(pxReadyTaskLists[ i ] ) );
	}
}

/* -- 2. 靜態建立任務 -------------------------------------------- */
TaskHandle_t xTaskCreateStatic( TaskFunction_t pxTaskCode,  
                                const char * const pcName,
                                const uint32_t ulStackDepth,
                                void * const pvParameters,
                                StackType_t * const pxStackBuffer,
																	TCB_t * const pxTaskBuffer ) /* 任務主體函數指標, 任務名稱, 任務的stack大小, 任務參數, 任務的起始位子, TCB指針*/
{
	TCB_t *pxNewTCB; /* 宣告一個新的任務 */
	
	if(( pxTaskBuffer != NULL) && ( pxStackBuffer != NULL))
	{
		pxNewTCB = ( TCB_t *) pxTaskBuffer; /* 貼上此次要執行的TCB的指針 */
		pxNewTCB->pxStack = ( StackType_t * ) pxStackBuffer;  /* 貼上stack的起始位子 */ 
		/* 初始化stack，實際操作在port.c裡面 */
		pxNewTCB->pxTopOfStack = pxPortInitialiseStack(pxNewTCB->pxStack + (ulStackDepth - (uint32_t) 1), pxTaskCode, pvParameters); 
		
		/* 初始化這個任務的state ListItem */
		vListInitialiseItem( &(pxNewTCB->xStateListItem) );
		
		/* 設定列表項的擁有者為此 TCB，這樣之後才能從 List 找回 TCB */
		listSET_LIST_ITEM_OWNER( &( pxNewTCB->xStateListItem), pxNewTCB);
	}
	return (TaskHandle_t) pxNewTCB;
}

/* -- 3. 啟動任務調度器 ------------------------------------------ */
void vTaskStartScheduler( void )
{
	/* 先手動設定task1當第一個執行任務 */
	pxCurrentTCB = &Task1TCB; 
	
	/* 呼叫硬體層port函數來啟動第一個task1 */
  if( xPortStartScheduler() != pdFALSE )
  {
    
	}
}


/* -- 4. 任務切換邏輯 --------------------------------------------- */
void vTaskSwitchContext(void)
{
	if (pxCurrentTCB == &Task1TCB)
	{
		pxCurrentTCB = &Task2TCB;
	}
	else
	{
		pxCurrentTCB = &Task1TCB;
  }
}


/* -- 5. 更新系統心跳 ----------------------------------------------- */ 
BaseType_t xTaskIncrementTick( void )
{
    BaseType_t xSwitchRequired = pdFALSE;

    /* 更新心跳計數器 */
    const TickType_t xConstTickCount = xTickCount + 1;
    xTickCount = xConstTickCount;

    /* 在目前手刻階段先預設為 pdFALSE，未來實作時間片輪轉時會用到這個回傳值 */
    return xSwitchRequired;
}

		
		
		
		
		
		
		
		
		
		
		
		
		
		
		
		
		
		
															




















