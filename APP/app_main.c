#include "main.h"

#include "FreeRTOS.h"
#include "task.h"

#include "./app_main.h"
#include "./app_state.h"
#include "./app_lvgl.h"
#include "./lvgl.h"
#include "./examples/porting/lv_port_disp.h"
#include "./examples/porting/lv_port_indev.h"
#include "./demos/stress/lv_demo_stress.h"
#include "./app_freertos.h"
#include "./voice_controll/voice_controll.h"
#include "./rc522/bsp_rc522.h"

#include "tim.h"
#include "./debug/debug.h"
#include "./delay/delay.h"
#include "string.h"


/**
 * @breif   系统初始化
 * @param   无
 * @retval  无
 */
 
uint8_t lvgl_memory_pool[LV_MEM_SIZE] 
    __attribute__((section("CCM_RAM"), aligned(8)));
void system_init(void)
{
    LOG_init();
    delay_init(168);
}

/**
 * @breif   板级初始化
 * @param   无
 * @retval  无
 */
void board_init(void)
{
	voice_control_init();
	HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
	HAL_GPIO_WritePin(GPIOA,GPIO_PIN_6,GPIO_PIN_SET);
}

/**
 * @breif   应用初始化
 * @param   无
 * @retval  无
 */
void app_init(void)
{
	#undef	LV_MEM_ADR
	#define LV_MEM_ADR   ((lv_uintptr_t)lvgl_memory_pool)
    lv_init();
    extern void lv_port_disp_init(void);
    lv_port_disp_init();
    extern void lv_port_indev_init(void);
    lv_port_indev_init();
    LOG_OK("LVGL initialized successfully");
//    app_state_start();
		board_init();
    app_lvgl_start();
		//自己的freertos任务
		app_freertos_Init();
	
	
	
}

/**
 * @breif   主函数
 * @param   无
 * @retval  无
 */
void app_main(void)
{
    system_init();
    board_init();
    app_init();
			
   	vTaskStartScheduler();
		Error_Handler();
	
}
