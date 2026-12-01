#include "./voice_controll/voice_controll.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <stdint.h>
#include "main.h"
/********************* 配置区 自行核对 *********************/
#define USART_RX_BUF_LEN  32
extern UART_HandleTypeDef huart2;
/**********************************************************/

static uint8_t usart2_rx_buf[USART_RX_BUF_LEN];


void voice_control_init(void)
{
    // 启动【中断方式空闲接收】
    HAL_UARTEx_ReceiveToIdle_IT(&huart2, usart2_rx_buf, USART_RX_BUF_LEN);
}

// 空闲中断回调
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    BaseType_t need_yield = pdFALSE;

    if (huart->Instance == USART2)
    {
        // 重新开启下一次接收
				
        HAL_UARTEx_ReceiveToIdle_IT(&huart2, usart2_rx_buf, USART_RX_BUF_LEN);
    }

    portYIELD_FROM_ISR(need_yield);
}

// 串口出错自动恢复接收
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART2)
    {
        HAL_UARTEx_ReceiveToIdle_IT(&huart2, usart2_rx_buf, USART_RX_BUF_LEN);
    }
}
