/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define MOTOR_INI1_Pin GPIO_PIN_0
#define MOTOR_INI1_GPIO_Port GPIOC
#define MOTOR_INI2_Pin GPIO_PIN_1
#define MOTOR_INI2_GPIO_Port GPIOC
#define MOTOR_INI3_Pin GPIO_PIN_2
#define MOTOR_INI3_GPIO_Port GPIOC
#define MOTOR_INI4_Pin GPIO_PIN_3
#define MOTOR_INI4_GPIO_Port GPIOC
#define voice_tx_Pin GPIO_PIN_2
#define voice_tx_GPIO_Port GPIOA
#define voice_rx_Pin GPIO_PIN_3
#define voice_rx_GPIO_Port GPIOA
#define LED3_Pin GPIO_PIN_7
#define LED3_GPIO_Port GPIOA
#define T_PEN_Pin GPIO_PIN_5
#define T_PEN_GPIO_Port GPIOC
#define ESP8266_TX_Pin GPIO_PIN_10
#define ESP8266_TX_GPIO_Port GPIOB
#define ESP8266_RX_Pin GPIO_PIN_11
#define ESP8266_RX_GPIO_Port GPIOB
#define T_CS_Pin GPIO_PIN_12
#define T_CS_GPIO_Port GPIOB
#define T_CLK_Pin GPIO_PIN_13
#define T_CLK_GPIO_Port GPIOB
#define T_MISO_Pin GPIO_PIN_14
#define T_MISO_GPIO_Port GPIOB
#define T_MOSI_Pin GPIO_PIN_15
#define T_MOSI_GPIO_Port GPIOB
#define LCD_BL_Pin GPIO_PIN_11
#define LCD_BL_GPIO_Port GPIOD
#define RC522_CS_Pin GPIO_PIN_15
#define RC522_CS_GPIO_Port GPIOA
#define RC522_SCK_Pin GPIO_PIN_10
#define RC522_SCK_GPIO_Port GPIOC
#define RC522_MISO_Pin GPIO_PIN_11
#define RC522_MISO_GPIO_Port GPIOC
#define RC522_MOSI_Pin GPIO_PIN_12
#define RC522_MOSI_GPIO_Port GPIOC
#define RC522_RST_Pin GPIO_PIN_2
#define RC522_RST_GPIO_Port GPIOD

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
