/*　定義一些TASK相關的資訊，如TCB等等 */
/* 所以會轉成port，實現freertos的可移植姓 */
 
#ifndef TASK_H
#define TASK_H

#include "FreeRTOS.h"

/* --- 1. 定義 TCB (Task Control Block) --------------------------------------------------------- */
struct tskTaskControlBlock
{
	volatile StackType_t   *pxTopOfStack; /* stack的頂端為此任務可以開始使用並存放資料的區域 */
	ListItem_t    xStateListItem; /* 用來表示此任務目前在哪一個state?(run,wait,ready) ，之後會去掛在那個list上 */
	StackType_t   *pxStack;  /* stack起點 */
	char pcTaskName[ configMAX_TASK_NAME_LEN ]; /* task name */
	TickType_t xTicksToDelay; /* 用於delay的時間 */
	UBaseType_t  uxPriority; /* 用來記錄這個任務它本身的優先級數 */
}; 

typedef struct tskTaskControlBlock TCB_t;

typedef void * TaskHandle_t; 

/* --- 2. 函式聲明 ------------------------------------------------------------------------------- */

void prvInitialiseTaskLists( void );

TaskHandle_t xTaskCreateStatic( TaskFunction_t pxTaskCode,
                                 const char * const pcName,
                                 const uint32_t ulStackDepth,
                                 void * const pvParameters,
																 UBaseType_t uxPriority,
                                 StackType_t * const pxStackBuffer,
                                 TCB_t * const pxTaskBuffer );

void vTaskStartScheduler( void );
void vTaskSwitchContext( void );

#define taskYIELD() portYIELD()

StackType_t *pxPortInitialiseStack( StackType_t *pxTopOfStack, TaskFunction_t pxCode, void *pvParameters );
BaseType_t xPortStartScheduler( void );

																 
/* --- 3. 定義進入和退出critical section的函數 ----------------------------------------------------- */
																 
#define taskENTER_CRITICAL() portENTER_CRITICAL()
#define taskENTER_CRITICAL_FROM_ISR() portSET_INTERRUPT_MASK_FROM_ISR()											 
#define taskEXIT_CRITICAL() portEXIT_CRITICAL()
#define taskEXIT_CRITICAL_FROM_ISR(X) portCLEAR_INTERRUPT_MASK_FROM_ISR()
																 
/* --- 4. 定義Delay函數 ---------------------------------------------------------------------------- */
void vTaskDelay( const TickType_t xTicksToDelay );
																 
																 
#endif /* TASK_H */