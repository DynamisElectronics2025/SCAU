/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    can.c
  * @brief   This file provides code for the configuration
  *          of the CAN instances.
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
/* Includes ------------------------------------------------------------------*/
#include "can.h"

/* USER CODE BEGIN 0 */
#include "can_library.h"
#include "bootloader.h"

CAN_RxPacket_t can1ReceivedMessage;
extern volatile CAN_RxPacket_t bootloaderBufferedRxMessage;
extern volatile uint8_t bootloaderMessagePending;
/* USER CODE END 0 */

CAN_HandleTypeDef hcan;

/* CAN init function */
void MX_CAN_Init(void)
{

  /* USER CODE BEGIN CAN_Init 0 */

  /* USER CODE END CAN_Init 0 */

  /* USER CODE BEGIN CAN_Init 1 */

  /* USER CODE END CAN_Init 1 */
  hcan.Instance = CAN;
  hcan.Init.Prescaler = 3;
  hcan.Init.Mode = CAN_MODE_NORMAL;
  hcan.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan.Init.TimeSeg1 = CAN_BS1_2TQ;
  hcan.Init.TimeSeg2 = CAN_BS2_1TQ;
  hcan.Init.TimeTriggeredMode = DISABLE;
  hcan.Init.AutoBusOff = ENABLE;
  hcan.Init.AutoWakeUp = DISABLE;
  hcan.Init.AutoRetransmission = ENABLE;
  hcan.Init.ReceiveFifoLocked = DISABLE;
  hcan.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN_Init 2 */

  /* USER CODE END CAN_Init 2 */

}

void HAL_CAN_MspInit(CAN_HandleTypeDef* canHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(canHandle->Instance==CAN)
  {
  /* USER CODE BEGIN CAN_MspInit 0 */

  /* USER CODE END CAN_MspInit 0 */
    /* CAN clock enable */
    __HAL_RCC_CAN1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**CAN GPIO Configuration
    PA11     ------> CAN_RX
    PA12     ------> CAN_TX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_12;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_CAN;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* CAN interrupt Init */
    HAL_NVIC_SetPriority(CEC_CAN_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(CEC_CAN_IRQn);
  /* USER CODE BEGIN CAN_MspInit 1 */

  /* USER CODE END CAN_MspInit 1 */
  }
}

void HAL_CAN_MspDeInit(CAN_HandleTypeDef* canHandle)
{

  if(canHandle->Instance==CAN)
  {
  /* USER CODE BEGIN CAN_MspDeInit 0 */

  /* USER CODE END CAN_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_CAN1_CLK_DISABLE();

    /**CAN GPIO Configuration
    PA11     ------> CAN_RX
    PA12     ------> CAN_TX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_11|GPIO_PIN_12);

    /* CAN interrupt Deinit */
    HAL_NVIC_DisableIRQ(CEC_CAN_IRQn);
  /* USER CODE BEGIN CAN_MspDeInit 1 */

  /* USER CODE END CAN_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

uint8_t hcan1StartReturn = 0;


void CAN1_set_filter(uint8_t filterBank, uint16_t filterMask, uint16_t filterID, uint32_t CAN_FIFO_Number)
{
	CAN_FilterTypeDef CAN_FilterConfigHeader;
	CAN_FilterConfigHeader.FilterBank = filterBank;
	CAN_FilterConfigHeader.FilterMode = CAN_FILTERMODE_IDMASK;
	CAN_FilterConfigHeader.FilterScale = CAN_FILTERSCALE_32BIT;
	CAN_FilterConfigHeader.FilterIdHigh = (filterID << 5);
	CAN_FilterConfigHeader.FilterIdLow = 0x0000;
	CAN_FilterConfigHeader.FilterMaskIdHigh = (filterMask << 5);
	CAN_FilterConfigHeader.FilterMaskIdLow = 0x0000;
	CAN_FilterConfigHeader.FilterFIFOAssignment = CAN_FIFO_Number;
	CAN_FilterConfigHeader.FilterActivation = ENABLE;	
	CAN_FilterConfigHeader.SlaveStartFilterBank = 13;
	HAL_CAN_ConfigFilter(&hcan, &CAN_FilterConfigHeader);
}

void CAN1_filter_config(void)
{
	CAN1_set_filter(0, 0xF00, 0x000, CAN_RX_FIFO0);
}

void CAN1_start(void)
{
	CAN1_filter_config();
	HAL_CAN_ActivateNotification(&hcan, CAN_IT_TX_MAILBOX_EMPTY);
	HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO0_MSG_PENDING);
	HAL_CAN_ActivateNotification(&hcan, CAN_IT_RX_FIFO1_MSG_PENDING);
	hcan1StartReturn = HAL_CAN_Start(&hcan);
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *can) 
{
	HAL_CAN_GetRxMessage(&hcan, CAN_RX_FIFO0, &(can1ReceivedMessage.packetHeader), can1ReceivedMessage.packetData);

  if (can1ReceivedMessage.packetHeader.StdId == BOOTLOADER_COMMAND_ID)
  {
    bootloaderMessagePending = 1;
    bootloaderBufferedRxMessage = can1ReceivedMessage;
  }
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *can) {
	//Timers.Counters.canErrorCleaner = 0;
}


/* USER CODE END 1 */
