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
#include "stm32f1xx_hal.h"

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
#define USER_BUTTON_Pin GPIO_PIN_13
#define USER_BUTTON_GPIO_Port GPIOC
#define USER_BUTTON_EXTI_IRQn EXTI15_10_IRQn
#define SER_Pin GPIO_PIN_0
#define SER_GPIO_Port GPIOA
#define SRCLK_Pin GPIO_PIN_1
#define SRCLK_GPIO_Port GPIOA
#define SQW_IN_Pin GPIO_PIN_2
#define SQW_IN_GPIO_Port GPIOA
#define SQW_IN_EXTI_IRQn EXTI2_IRQn
#define OE_Pin GPIO_PIN_4
#define OE_GPIO_Port GPIOA
#define USER_LED_Pin GPIO_PIN_5
#define USER_LED_GPIO_Port GPIOA
#define RCLK_Pin GPIO_PIN_6
#define RCLK_GPIO_Port GPIOA
#define SRCLEAR_Pin GPIO_PIN_7
#define SRCLEAR_GPIO_Port GPIOA
#define SET_BUTTON_Pin GPIO_PIN_10
#define SET_BUTTON_GPIO_Port GPIOA
#define DEC_BUTTON_Pin GPIO_PIN_11
#define DEC_BUTTON_GPIO_Port GPIOA
#define INC_BUTTON_Pin GPIO_PIN_12
#define INC_BUTTON_GPIO_Port GPIOA
#define TMS_Pin GPIO_PIN_13
#define TMS_GPIO_Port GPIOA
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define CLK_PIN_Pin GPIO_PIN_3
#define CLK_PIN_GPIO_Port GPIOB
#define DATA_A_Pin GPIO_PIN_4
#define DATA_A_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
