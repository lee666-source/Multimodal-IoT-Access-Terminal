#ifndef __APP_STATE_H__
#define __APP_STATE_H__

#include "stdint.h"
#include "stdio.h"
/**
 * @breif   启动应用状态
 * @param   无
 * @retval  0 成功，1 已经在运行或创建任务失败
 */
uint8_t app_state_start(void);

/**
 * @breif   停止应用状态
 * @param   无
 * @retval  无
 */
void app_state_stop(void);

#endif



