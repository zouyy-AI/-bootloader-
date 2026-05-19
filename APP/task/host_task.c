#include "mytask.h"


extern TaskHandle_t start_task_Handler;

static TaskHandle_t host_task_Handler;
void host_task(void* arg)
{
    myprintf("%s\r\n",__func__); 
    while(1)
    {
        static uint16_t host_task_cnt = 0;
        cmd_line_work();
        led_board_opt->work(200);
        //3s钟打印一次堆栈剩余量
        if((++host_task_cnt)%3000==0)
        {
            
            UBaseType_t valu = uxTaskGetStackHighWaterMark(host_task_Handler);
            myprintf("--------------------------%s,%d\r\n",__func__,valu);
            valu = uxTaskGetStackHighWaterMark(start_task_Handler);
            myprintf("--------------------------%s,%d\r\n",__func__,valu);
            
            myprintf("free heap: %u\r\n", mem_get_free());
            myprintf("min ever free heap: %u\r\n", xPortGetMinimumEverFreeHeapSize());
        }

        vTaskDelay(5);

    }
}
void host_task_create(void)
{
    myprintf("%s\r\n",__func__); 
    xTaskCreate(host_task,(const char *)"host_task", 1024, NULL, 2, &host_task_Handler);
}
