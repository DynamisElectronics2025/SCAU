/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "stm32f0xx_hal.h"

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
#define SDC_IN_Pin GPIO_PIN_1
#define SDC_IN_GPIO_Port GPIOA
#define SPI1_nCS_Pin GPIO_PIN_2
#define SPI1_nCS_GPIO_Port GPIOA
#define ADC_START_Pin GPIO_PIN_3
#define ADC_START_GPIO_Port GPIOA
#define ADC_nDRDY_Pin GPIO_PIN_4
#define ADC_nDRDY_GPIO_Port GPIOA
#define ADC_nRESET_Pin GPIO_PIN_0
#define ADC_nRESET_GPIO_Port GPIOB
#define DIFF_AMP_IN_Pin GPIO_PIN_1
#define DIFF_AMP_IN_GPIO_Port GPIOB
#define LED_R_Pin GPIO_PIN_15
#define LED_R_GPIO_Port GPIOA
#define LED_Y_Pin GPIO_PIN_3
#define LED_Y_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
#define _SCAU_

#define _CAN1_

#define _CAN_

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
