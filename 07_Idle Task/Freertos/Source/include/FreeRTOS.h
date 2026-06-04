/* 負責把所有的.h表頭檔集結起來，main只需要#include "FreeRTOS.h" */

#ifndef FREERTOS_H
#define FREERTOS_H

#include <stddef.h>    
#include "FreeRTOSConfig.h"
#include "list.h"
#include "portmacro.h"     
/* --- 基礎型別定義 (放在這裡確保包含 task.h 之前編譯器就認識它們) --- */
typedef void (*TaskFunction_t)( void * ); /* 宣告一個指向函數的指標 */
typedef char portCHAR;

/* 用basetype來作0,1的邏輯判斷會比較快 */
#define pdFALSE ( ( BaseType_t ) 0 )
#define pdTRUE  ( ( BaseType_t ) 1 )
#endif /* FREERTOS_H */