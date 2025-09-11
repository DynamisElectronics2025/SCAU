/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "adc.h"
#include "can.h"
#include "dma.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "scau.h"
#include "can_library.h"
#include "bootloader.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LOADCELL_ADDRESS 0x08

#define APPS1_ADDRESS 0x0C
#define APPS2_ADDRESS 0x0D
#define APPS3_ADDRESS 0x0E
#define AUX_ADDRESS  	0x0F

#define BPS2_ADDRESS 	0x10
#define BPS1_ADDRESS 	0x11
#define EBS2_ADDRESS 	0x12
#define EBS1_ADDRESS 	0x13

#define OFFSET_ADRESS	0x18
#define VCC_ADDRESS		0x1A
#define TEMP_ADDRESS	0x1B
#define GAIN_ADDRESS 	0x1C
#define REF_ADDRESS 	0x1D


#define TS_CAL1 (*((uint16_t*) 0x1FFFF7B8))
#define TS_CAL2 (*((uint16_t*) 0x1FFFF7C2))

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

#define CALC_TEMP_VALUE(adc_data) ((110.0f - 30.0f)/(float)(TS_CAL2 - TS_CAL1))*((float)(adc_data) - TS_CAL1)+30.0f

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
//FLAGS
volatile _Bool TIM_100Hz_flag = 0, TIM_10Hz_flag = 0;
_Bool new_data = 0;
_Bool ready_to_send = 0;
_Bool IntADC_Conv_Cplt = 0;

//BOOTLOADER-----
volatile CAN_RxPacket_t bootloaderBufferedRxMessage;
volatile uint8_t bootloaderMessagePending;
//---------------

//SENSOR--------- 
//Sensor data
uint16_t APPS1_data = 0, APPS2_data = 0, APPS3_data = 0, LOADCELL_data = 0, EBS1_data = 0, EBS2_data = 0, BPS2_data = 0, BPS1_data = 0, AUX_data = 0;
uint16_t REF_data = 0, VCC_data = 0, GAIN_data = 0, TEMP_data = 0;

uint32_t internal_ADC_data[2] = {0,0};
extern uint8_t channel;

//Sensor value
#ifdef _TEST_HIL_
float APPS1_value = 0.f, APPS2_value = 0.f, APPS3_value = 0.f, LOADCELL_value = 0.f, EBS1_value = 0.f, EBS2_value = 0.f, BPS1_value = 0.f, BPS2_value = 0.f, AUX_value = 0.f;
float REF_value = 5.f, VCC_value = 5.f , GAIN_value = 1.f;
float internal_Temp = 0.f;
#endif
#ifndef _TEST_HIL_
float REF_value = 5.f;
#endif

//CAN struct
extern SCAU_can_struct_out_t SCAU;
extern void CAN1_TX(uint16_t ID);

//LED control
uint8_t LED_count = 0;

#ifdef _TEST_HIL_
const uint8_t LED_Y_flow = 0xAA;
#endif
#ifndef _TEST_HIL_
const uint8_t LED_Y_flow = 0xA8;
#endif

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
	
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
	
  HAL_RCC_DeInit ();
	
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CAN_Init();
  MX_USART1_UART_Init();
  MX_ADC_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  SCAU_Init();	
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		
		//BOOTLOADER CODE ------------------------------------------------
    if (bootloaderMessagePending==1)
    {
      bootloaderMessagePending = 0;
      CAN1_RX(bootloaderBufferedRxMessage);
    }
    send_bootloader_id ();
    //-----------------------------------------------------------------
    
    
    //READ VALUE FROM EXTERNAL ADC_____________________________________
    //pulse convert command
    uint8_t cmd = 0x80;
    HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
    HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
        
    while(HAL_GPIO_ReadPin(ADC_nDRDY_GPIO_Port, ADC_nDRDY_Pin));
    
    SCAU_readADCValue();
    
    if(new_data == 1)
    {
        switch(readed_data.status_byte & 0x1F)
        {
            //SENSOR ADDRESS
            case(LOADCELL_ADDRESS):
                LOADCELL_data = (readed_data.MSB << 8) | readed_data.LSB;
            #ifndef _TEST_HIL_
                SCAU.DRIVER.LoadCell = LOADCELL_data;
            #endif
            #ifdef _TEST_HIL_
                LOADCELL_value = (LOADCELL_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(APPS1_ADDRESS):
                APPS1_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.DRIVER.APPS1 = APPS1_data;
            #ifdef _TEST_HIL_
                APPS1_value = (APPS1_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(APPS2_ADDRESS):
                APPS2_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.DRIVER.APPS2 = APPS2_data;
            #ifdef _TEST_HIL_
                APPS2_value = (APPS2_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
          
            case(APPS3_ADDRESS):
                APPS3_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.DRIVER.APPS3 = APPS3_data;
            #ifdef _TEST_HIL_
                APPS3_value = (APPS3_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(EBS1_ADDRESS): 
                EBS1_data = (readed_data.MSB << 8) | readed_data.LSB;
            #ifdef _TEST_HIL_
                EBS1_value = (EBS1_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                SCAU.PRESSURE.pValveRawR = EBS1_data;
                break;
            
            case(EBS2_ADDRESS):
                EBS2_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.PRESSURE.pValveRawL = EBS2_data;
            #ifdef _TEST_HIL_	
                EBS2_value = (EBS2_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(BPS1_ADDRESS):
                BPS1_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.PRESSURE.pBrakeRawF = BPS1_data;
            #ifdef _TEST_HIL_
                BPS1_value = (BPS1_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(BPS2_ADDRESS):
                BPS2_data = (readed_data.MSB << 8) | readed_data.LSB;
                SCAU.PRESSURE.pBrakeRawR = BPS2_data;
            #ifdef _TEST_HIL_	
                BPS2_value = (BPS2_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            case(AUX_ADDRESS):
                AUX_data = (readed_data.MSB << 8) | readed_data.LSB;
            #ifdef _TEST_HIL_
                SCAU.DRIVER.LoadCell = AUX_data;
                AUX_value = (AUX_data * (REF_value / 30720.f)) / GAIN_value;
            #endif
                break;
            
            //ADC INTERNAL MEASURE ADDRESS
            case(REF_ADDRESS):
                REF_data = (readed_data.MSB << 8) | readed_data.LSB;
                REF_value = REF_data / 3072.f;
            
                if(REF_value < 4)
                    HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
                else
                    HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_RESET);
            
                break;
            
            case(VCC_ADDRESS):
                VCC_data = (readed_data.MSB << 8) | readed_data.LSB;
            #ifdef _TEST_HIL_
                VCC_value = VCC_data / 3072.f;
            #endif
                break;
            
            case(GAIN_ADDRESS):
                GAIN_data = (readed_data.MSB << 8) | readed_data.LSB;
            #ifdef _TEST_HIL_
                GAIN_value = GAIN_data /  30720.f;
            #endif
                break;
            
            default:
                break;
        }
        new_data = 0;
    }
    
    //READ VALUE OF KILL ADC and TEMPERATURE___________________________
    //la lettura viene fatta in adc.c
    if(IntADC_Conv_Cplt == 1)
    {
        HAL_ADC_Stop_IT(&hadc);
        
        channel = 0;
        SCAU.DEBUG.vSDC_CD_Cockpit = internal_ADC_data[0];
        
        if(internal_ADC_data[0] > 2234)
            SCAU.DEBUG.bSDC_CD_Cockpit = 1;
        else
            SCAU.DEBUG.bSDC_CD_Cockpit = 0;

        SCAU.DEBUG.SCAU_Temp = CALC_TEMP_VALUE(internal_ADC_data[1]);
            
        HAL_ADC_Start_IT(&hadc);
         
        IntADC_Conv_Cplt = 0;
    }
    
    
    //CAN SEND SENSOR DATA________________________________________________
    if(TIM_100Hz_flag == 1)
    {
        CAN1_TX(SCAU_DRIVER_ID);
        CAN1_TX(SCAU_PRESSURE_ID);
        
        ready_to_send = 0;				
        TIM_100Hz_flag = 0;
    }
    
    //LED UPDATE and CAN SEND SDC DATA_____________________________________
    if(TIM_10Hz_flag == 1)
    {
        //Send SDC data
        CAN1_TX(SCAU_DEBUG_ID);		
        
        //Update Led
        if(((LED_Y_flow >> LED_count) & 1) != 0)
            HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_SET);
        else
            HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_RESET);
        
        LED_count++;
        
        if(LED_count > 8*sizeof(LED_Y_flow))
            LED_count = 0;
            
        TIM_10Hz_flag = 0;
    }
  }
	
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI14|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSI14State = RCC_HSI14_ON;
  RCC_OscInitStruct.HSI14CalibrationValue = 16;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL2;
  RCC_OscInitStruct.PLL.PREDIV = RCC_PREDIV_DIV1;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_SYSCLK;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	//TIM1
	//10Hz timer
	//LED timer
	if(htim->Instance == TIM1)
	{
		TIM_10Hz_flag = 1;
	}
	
	//TIM3
	//100Hz timer
	//CAN timer
	if(htim->Instance == TIM3)
	{		
		TIM_100Hz_flag = 1;
	}
	return;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
	HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_RESET);
  while (1)
  {
		HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
		HAL_GPIO_TogglePin(LED_Y_GPIO_Port, LED_Y_Pin);
		HAL_Delay(500);
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
