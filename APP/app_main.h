#ifndef __APP_MAIN_H__
#define __APP_MAIN_H__

#include "stdint.h"

/**
 * @breif   系统初始化
 * @param   无
 * @retval  无
 */
void system_init(void);

/**
 * @breif   板级初始化
 * @param   无
 * @retval  无
 */
void board_init(void);

/**
 * @breif   应用初始化
 * @param   无
 * @retval  无
 */
void app_init(void);

/**
 * @breif   主函数
 * @param   无
 * @retval  无
 */
void app_main(void);


#endif
