/* 修正後的 task.c */

#include "FreeRTOS.h"
#include "task.h"
#include "list.h"

/* --- 一. 全域變數 --------------------------------------------------------- */
static UBaseType_t uxCurrentNumberOfTasks = ( UBaseType_t ) 0U;
TCB_t * volatile pxCurrentTCB = NULL;
TaskHandle_t xIdleTaskHandle = NULL; 

/* 記錄目前最高優先級的位圖 */
static volatile UBaseType_t uxTopReadyPriority = ( UBaseType_t ) 0U;

/* 就緒列表陣列 */
List_t pxReadyTaskLists [ configMAX_PRIORITIES ]; 

/* 系統心跳計數器 */
static volatile TickType_t xTickCount = ( TickType_t ) 0U;

/* 外部引用的任務控制塊 (由 main.c 提供) */
extern TCB_t Task1TCB;  
extern TCB_t Task2TCB;
static List_t xDelayedTaskList1;
static List_t xDelayedTaskList2;
List_t * volatile pxDelayedTaskList = NULL;
List_t * volatile pxOverflowDelayedTaskList = NULL;
static volatile TickType_t xNextTaskUnblockTime = portMAX_DELAY;
static volatile UBaseType_t xNumOfOverflows = ( UBaseType_t ) 0U;

/* ==================== 請放在 task.c 最頂部前置宣告區 ==================== */
/* 修正 Error 1：告知編譯器此靜態函數的存在 */
static void prvAddCurrentTaskToDelayedList( TickType_t xTicksToWait );

/* 修正 Error 4：告知編譯器此復位鬧鐘函數的存在 */
static void prvResetNextTaskUnblockTime( void );

/* 修正 Error 7：告知編譯器此清單移除函數實作在 list.c */
extern UBaseType_t uxListRemove( ListItem_t * const pxItemToRemove );
/* ===================================================================== */

#define prvAddToReadyList( pxTCB ) \
    taskRECORD_READY_PRIORITY( ( pxTCB )->uxPriority ); \
    vListInsertEnd( &( pxReadyTaskLists[ ( pxTCB )->uxPriority ] ), &( ( pxTCB )->xStateListItem ) );

/* 修正 Error 4：把雙延時清單切換巨集移到最前面 */
#define taskSWITCH_DELAYED_LISTS() \
{ \
    List_t *pxTemp; \
    pxTemp = pxDelayedTaskList; \
    pxDelayedTaskList = pxOverflowDelayedTaskList; \
    pxOverflowDelayedTaskList = pxTemp; \
    xNumOfOverflows++; \
    prvResetNextTaskUnblockTime(); \
}


/* --- 二. 宏定義 (必須放在函數使用之前) -------------------------------------- */

/* (1) 在位圖中記錄優先級已就緒 */
#define taskRECORD_READY_PRIORITY(uxPriority) \
    portRECORD_READY_PRIORITY(uxPriority, uxTopReadyPriority)

/* (2) 從位圖中挑選出最高優先級的任務 */
#define taskSELECT_HIGHEST_PRIORITY_TASK() \
{ \
    UBaseType_t uxTopPriority; \
    portGET_HIGHEST_PRIORITY(uxTopPriority, uxTopReadyPriority); \
    listGET_OWNER_OF_NEXT_ENTRY(pxCurrentTCB, &(pxReadyTaskLists[uxTopPriority])); \
}

/* (3) 清除特定優先級的就緒位 (當任務進入延時/等待時) */
#define taskRESET_READY_PRIORITY(uxPriority) \
{ \
    portRESET_READY_PRIORITY((uxPriority), (uxTopReadyPriority)); \
}

/* --- 三. 前置宣告 --------------------------------------------------------- */
static void prvInitialiseNewTask( TaskFunction_t pxTaskCode,
                                  const char * const pcName,
                                  const uint32_t ulStackDepth,
                                  void * const pvParameters,
                                  UBaseType_t uxPriority,
                                  TCB_t * const pxNewTCB );

static void prvAddNewTaskToReadyList( TCB_t *pxNewTCB );
static void prvIdleTask( void *pvParameters );
extern void vApplicationGetIdleTaskMemory( TCB_t **ppxIdleTaskTCBBuffer, StackType_t **ppxIdleTaskStackBuffer, uint32_t *pulIdleTaskStackSize );

/* --- 四. 實作函式 --------------------------------------------------------- */

/* 初始化 Ready Queue 和 waiting queue */
void prvInitialiseTaskLists( void )
{
    UBaseType_t i;
    for( i = ( UBaseType_t ) 0U; i < (UBaseType_t ) configMAX_PRIORITIES; i++)
    {
        vListInitialise( &(pxReadyTaskLists[ i ] ) );
    }
		vListInitialise( &xDelayedTaskList1 );
		vListInitialise( &xDelayedTaskList2 );
		pxDelayedTaskList = &xDelayedTaskList1;
		pxOverflowDelayedTaskList = &xDelayedTaskList2;
}

/* 靜態建立任務 */
TaskHandle_t xTaskCreateStatic( TaskFunction_t pxTaskCode,
                                const char * const pcName,
                                const uint32_t ulStackDepth,
                                void * const pvParameters,
                                UBaseType_t uxPriority,
                                StackType_t * const pxStackBuffer,
                                TCB_t * const pxCreatedTask ) 
{
    TCB_t *pxNewTCB; 
    
    /* 修正：原本這裡寫 pxTaskBuffer 是錯的，參數名稱是 pxCreatedTask */
    if(( pxCreatedTask != NULL) && ( pxStackBuffer != NULL))
    {
        pxNewTCB = ( TCB_t *) pxCreatedTask; 
        pxNewTCB->pxStack = ( StackType_t * ) pxStackBuffer;  
        
        /* 呼叫初始化函數 */
        prvInitialiseNewTask(pxTaskCode, pcName, ulStackDepth, pvParameters, uxPriority, pxNewTCB);
        
        /* 將任務加入就緒列表 */
        prvAddNewTaskToReadyList(pxNewTCB);
    }
    else
    {
        return NULL;
    }
    return (TaskHandle_t) pxNewTCB;
}

/* 初始化新任務的 TCB 內容 */
static void prvInitialiseNewTask(TaskFunction_t pxTaskCode,
                                  const char * const pcName,
                                  const uint32_t ulStackDepth,
                                  void * const pvParameters,
                                  UBaseType_t uxPriority,
                                  TCB_t * const pxNewTCB )
{
    StackType_t *pxTopOfStack;
    UBaseType_t x;

    /* 獲取棧頂地址並進行 8 字節對齊 */
    pxTopOfStack = pxNewTCB->pxStack + ( ulStackDepth - ( uint32_t ) 1 );
    pxTopOfStack = ( StackType_t * ) ( ( ( uint32_t ) pxTopOfStack ) & ( ~( ( uint32_t ) 0x0007 ) ) );

    /* 存儲任務名稱 */
    for ( x = ( UBaseType_t ) 0; x < ( UBaseType_t ) configMAX_TASK_NAME_LEN; x++ )
    {
        pxNewTCB->pcTaskName[ x ] = pcName[ x ];
        if ( pcName[ x ] == 0x00 ) break;
    }
    pxNewTCB->pcTaskName[ configMAX_TASK_NAME_LEN - 1 ] = '\0';

    /* 初始化列表項 */
    vListInitialiseItem( &( pxNewTCB->xStateListItem ) );
    listSET_LIST_ITEM_OWNER( &( pxNewTCB->xStateListItem ), pxNewTCB );

    /* 處理優先級邊界 */
    if ( uxPriority >= ( UBaseType_t ) configMAX_PRIORITIES )
    {
        uxPriority = ( UBaseType_t ) configMAX_PRIORITIES - ( UBaseType_t ) 1U;
    }
    pxNewTCB->uxPriority = uxPriority;

    /* 初始化任務棧 (由移植層 port.c 實作) */
    pxNewTCB->pxTopOfStack = pxPortInitialiseStack( pxTopOfStack, pxTaskCode, pvParameters );
}

/* 將新任務丟到就緒列表並更新位圖 */
static void prvAddNewTaskToReadyList(TCB_t *pxNewTCB)
{
    taskENTER_CRITICAL();
    {
        uxCurrentNumberOfTasks++;
        if(pxCurrentTCB == NULL)
        {
            pxCurrentTCB = pxNewTCB;
            if(uxCurrentNumberOfTasks == (UBaseType_t) 1)
            {
               prvInitialiseTaskLists();
            }
        }
        else
        {
            /* 優先級高的任務搶佔當前任務指標 */
            if( pxCurrentTCB->uxPriority <= pxNewTCB->uxPriority)
            {
                pxCurrentTCB = pxNewTCB;
            }
        }
        
        /* 關鍵：一定要更新優先級位圖，否則調度器找不到任務 */
        taskRECORD_READY_PRIORITY(pxNewTCB->uxPriority);
        vListInsertEnd(&(pxReadyTaskLists[pxNewTCB->uxPriority]), &(pxNewTCB->xStateListItem));
    }
    taskEXIT_CRITICAL();
}

/* 啟動調度器 */
void vTaskStartScheduler( void ) 
{
    TCB_t *pxIdleTaskTCBBuffer = NULL; 
    StackType_t *pxIdleTaskStackBuffer = NULL;
    uint32_t ulIdleTaskStackSize;

    vApplicationGetIdleTaskMemory ( &pxIdleTaskTCBBuffer, &pxIdleTaskStackBuffer, &ulIdleTaskStackSize);
    
    /* 建立空閒任務 */
    xIdleTaskHandle = xTaskCreateStatic( (TaskFunction_t)prvIdleTask, 
                                         "IDLE", 
                                         ulIdleTaskStackSize, 
                                         NULL, 
                                         taskIDLE_PRIORITY, 
                                         pxIdleTaskStackBuffer, 
                                         pxIdleTaskTCBBuffer);
	
	xNextTaskUnblockTime = portMAX_DELAY;
	xTickCount = (TickType_t) 0U;
    
    /* 啟動硬體調度 (port.c) */
    if( xPortStartScheduler() != pdFALSE )
    {
        /* 啟動成功後不會執行到這裡 */
    }
}

/* 任務切換核心邏輯 */
void vTaskSwitchContext(void)
{
    taskSELECT_HIGHEST_PRIORITY_TASK();
}

/* 延時函數 */
void vTaskDelay(const TickType_t xTicksToDelay)
{
    TCB_t *pxTCB = pxCurrentTCB;
    
    pxTCB->xTicksToDelay = xTicksToDelay;
    
    /* 如果該優先級下沒有其他就緒任務，需清除位圖中的對應位元 */
    /* 注意：簡化版這裡直接清除，正式版通常會檢查 List 是否為空 */
    taskRESET_READY_PRIORITY(pxTCB->uxPriority);
	
	  pxTCB->xTicksToDelay = xTicksToDelay; /* 設定idle time */
	  prvAddCurrentTaskToDelayedList ( xTicksToDelay ); /* 加入到waiting queue */
  
    taskYIELD();
}

/* 系統時鐘中斷處理函數 */
/* -- 8. 更新delay的剩餘時間 -------------------------------------------------- */
BaseType_t xTaskIncrementTick( void )
{
    TCB_t *pxTCB = NULL;
    TickType_t xItemValue; 
	  BaseType_t xSwitchRequired = pdFALSE;
    
    /* 1. 宣告並鎖定當前時間常數，完成原本時間加 1 的工作 */
    const TickType_t xConstTickCount = xTickCount + 1;
    xTickCount = xConstTickCount;
    
    if( xTickCount == ( TickType_t ) 0U ) 
    {
        taskSWITCH_DELAYED_LISTS();
    }
    
    /* 3. 檢查是否有延時任務該醒來了 */
    if( xConstTickCount >= xNextTaskUnblockTime )
    {
        for( ;; )
        {
            if( listLIST_IS_EMPTY( pxDelayedTaskList ) != pdFALSE )
            {
                xNextTaskUnblockTime = portMAX_DELAY;
                break;
            }
            else
            {
                pxTCB = ( TCB_t * ) listGET_OWNER_OF_HEAD_ENTRY( pxDelayedTaskList );
                xItemValue = listGET_LIST_ITEM_VALUE( &( pxTCB->xStateListItem ) );
                
                if( xConstTickCount < xItemValue )
                {
                    xNextTaskUnblockTime = xItemValue;
                    break;
                }
                
                ( void ) uxListRemove( &( pxTCB->xStateListItem ) );
                prvAddToReadyList( pxTCB );
								
								#if ( configUSE_PREEMPTION == 1)
								{
									if( pxTCB->uxpriority >= pxCurrentTCB->uxPriority)
									{
										xSwitchRequired = pdTRUE;
									}
								}
								#endif
            }
        }
    }
		#if((configUSE_PREEMPTION == 1) && (configUSE_TIME_SLICING == 1))
		{
			if(listCURRENT_LIST_LENGTH(&(pxReadyTasksLists[pxCurrentTCB->uxPriority]))>(UBaseType_t)1)
			{
				xSwitchRequired = pdTRUE;
			}
		}
		#endif
    portYIELD();
    return pdTRUE; 
} // <--- 💡 就是這一個右大括號！確保它有好好存在，用來結束這個函數！

/* 空閒任務本體 */
static void prvIdleTask( void *pvParameters )
{
    ( void ) pvParameters;
    for( ;; )
    {
        /* 可以在這裡做省電模式 (Sleep Mode) */
    }
}





/* 插入waitimg queue */
static void prvAddCurrentTaskToDelayedList ( TickType_t xTicksToWait )
{
	TickType_t xTimeToWake;
	
	/* 獲取目前系統的時間值 */
	const TickType_t xConstTickCount = xTickCount;
	
	/* 將此任務從ready queue中移除 */
	if( uxListRemove (&(pxCurrentTCB->xStateListItem)) == (UBaseType_t)0)
	{
		portRESET_READY_PRIORITY(pxCurrentTCB->uxPriority,uxTopReadyPriority);
	}
	
	/* 此任務wake up的時間 */
	xTimeToWake = xConstTickCount + xTicksToWait;
	
	/* 將這個任務放在wainting queue裡的node value設置成他的wake up time */
	listSET_LIST_ITEM_VALUE(&(pxCurrentTCB->xStateListItem),xTimeToWake);
	
	/* overflow-就是他的wakeup time不合理 */
	if( xTimeToWake < xConstTickCount)
	{
		vListInsert(pxOverflowDelayedTaskList,&(pxCurrentTCB->xStateListItem));
	}
	else
	{
		vListInsert(pxDelayedTaskList,&(pxCurrentTCB->xStateListItem));
		
		if(xTimeToWake < xNextTaskUnblockTime)
		{
			xNextTaskUnblockTime = xTimeToWake;
		}
	}
}


/* 復位xNextTaskUnblockTime */
static void prvResetNextTaskUnblockTime(void)
{
	TCB_t *pxTCB;
	if(listLIST_IS_EMPTY(pxDelayedTaskList) != pdFALSE)
	{
		xNextTaskUnblockTime = portMAX_DELAY;
	}
	else
	{
		(pxTCB) = (TCB_t *) listGET_OWNER_OF_HEAD_ENTRY(pxDelayedTaskList);
		xNextTaskUnblockTime = listGET_LIST_ITEM_VALUE(&((pxTCB)->xStateListItem));
	}
}


