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

/* 初始化 Ready Queue */
void prvInitialiseTaskLists( void )
{
    UBaseType_t i;
    for( i = ( UBaseType_t ) 0U; i < (UBaseType_t ) configMAX_PRIORITIES; i++)
    {
        vListInitialise( &(pxReadyTaskLists[ i ] ) );
    }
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
    
    taskYIELD();
}

/* 系統時鐘中斷處理函數 */
BaseType_t xTaskIncrementTick(void)
{
    TCB_t *pxTCB = NULL;
    UBaseType_t i;
    
    xTickCount++;
    
    /* 遍歷所有優先級的列表尋找需要喚醒的任務 */
    for(i=0; i<configMAX_PRIORITIES; i++)
    {
        pxTCB = (TCB_t*)listGET_OWNER_OF_HEAD_ENTRY((&pxReadyTaskLists[i]));
        if(pxTCB != NULL && pxTCB->xTicksToDelay > 0)
        {
            pxTCB->xTicksToDelay--;
            if(pxTCB->xTicksToDelay == 0)
            {
                /* 延時時間到，重新標記為就緒 */
                taskRECORD_READY_PRIORITY(pxTCB->uxPriority);
            }
        }
    }
    portYIELD();
    return pdTRUE; 
}

/* 空閒任務本體 */
static void prvIdleTask( void *pvParameters )
{
    ( void ) pvParameters;
    for( ;; )
    {
        /* 可以在這裡做省電模式 (Sleep Mode) */
    }
}