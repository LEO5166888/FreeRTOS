/* 硬體的翻譯官，定義32位元的變數長怎樣 ，以及portYIELD()函式*/

#ifndef PORTMACRO_H
#define PORTMACRO_H

#include <stdint.h>

/* 1. -------為了滿足FreeRTOS跨平台(大家的bit數不一定一樣)，所以先統一定義一些數據型態的名稱------------------------------------------- */
/* 定義stack的數據型別*/
typedef uint32_t StackType_t;

/* 定義時鐘的數據型別 */
typedef uint32_t TickType_t;

/* 基本類型 */
typedef uint32_t UBaseType_t;
typedef int32_t BaseType_t;

/* 2. ------硬體相關的常數定義--------------------------------------------------------------------------------------------------------- */
/* 定義最大延遲時間為TickType_t最大值 */
#define portMAX_DELAY ((TickType_t) 0xffffffffUL)

/* 找到ICSR的記憶體位子0xe000ed04，並且寫入1左移28bit，因為那個bit是PendSV，跟系統說幫我懸起一個pend中斷，準備進行任務切--------------------- */
/* ICSR(Interrupt control serveice register)的記憶體位子在0x000ed04 */
/* *(...) = ...進行寫入的動作 */
/* ( volatile uint32_t * ) 代表後面接的是一個記憶體位子 */

#define ICSR_ptr ((volatile uint32_t *)0xE000ED04)
#define portYIELD() (*ICSR_ptr = (1UL << 28UL))


#endif /* PORTMACRO_H */