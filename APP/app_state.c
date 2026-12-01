#include "./app_state.h"
#include "./debug/debug.h"

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"

static uint8_t app_state_flag =  0;
char task_log_buf[256];

static void app_state(void *pvParameters)
{
    TickType_t tick = xTaskGetTickCount();
    app_state_flag = 1;
    while (app_state_flag)
    {
        // System Heap Info
        size_t total_heap = configTOTAL_HEAP_SIZE;
        size_t free_heap = xPortGetFreeHeapSize();
        size_t used_heap = total_heap - free_heap;
        size_t min_free = xPortGetMinimumEverFreeHeapSize();

        LOG_INFO("========== FreeRTOS Heap ==========");
        sim_printf("Total Heap: %u bytes, Used: %u bytes, Free: %u bytes\r\n", total_heap, used_heap, free_heap);
        sim_printf("Min Free Ever: %u bytes\r\n", min_free);

        // Task List
        LOG_INFO("========== Task List ==========");
        vTaskList(task_log_buf);
        sim_printf("                                Name   State  Prio  Stack  Num\r\n");
        sim_printf(" \r\n%s", task_log_buf);
        vTaskDelayUntil(&tick, 3000);
    }
    app_state_flag = 0;
    vTaskDelete(NULL);
}


uint8_t app_state_start(void)
{
    if(app_state_flag)
    {
        LOG_WARN("App state already running");
        return 1;
    }
    else
    {
        if (xTaskCreate(app_state, "app_state", 128, NULL, 1, NULL) != pdPASS)
        {
            LOG_ERROR("Failed to create app_state task");
            return 1;
        }
        LOG_OK("App state is starting : %d", app_state_flag);
        return 0;
    }
}

void app_state_stop(void)
{
    if(app_state_flag)
    {
        app_state_flag = 0;
        LOG_OK("App state is stopping : %d", app_state_flag);
    }
    else
    {
        LOG_WARN("App state not running");
    }
}





