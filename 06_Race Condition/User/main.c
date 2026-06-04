#include "FreeRTOS.h"
#include "task.h"  // 必須要有這行，main 才會認識 TCB_t
TCB_t Task1TCB; 
TCB_t Task2TCB;

int main(void)
{
    /* 你的初始化與任務建立代碼 */
    // xTaskCreate(..., &Task1TCB); 
    
    for(;;);
}



