#ifndef __APP_LVGL_H__
#define __APP_LVGL_H__
#include "FreeRTOS.h"
#include "queue.h"
#include "stdint.h"


#define LCD_QUEUE_DEPTH    1

#define PWD_MAX_LEN   6       // 密码最大长度

typedef struct
{
		char pwd_buf[PWD_MAX_LEN + 1];
		char password[7];
		uint8_t success;
		uint8_t fail;
}Password_Msg_def;

//外部获取LCD句柄函数
QueueHandle_t GetQueueLCD(void);

uint8_t app_lvgl_start(void);
void app_lvgl_stop(void);

#endif

