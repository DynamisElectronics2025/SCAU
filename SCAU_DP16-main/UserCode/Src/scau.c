/**
  ******************************************************************************
  * @file           : scau.c
  * @brief          : Contains all function for SCAU board
  ******************************************************************************
  */

#include "scau.h"


#define TIMEOUT 100


extern TIM_HandleTypeDef htim1, htim2, htim3;
extern uint8_t TIM_200kHz_flag;
extern _Bool new_data;
extern uint32_t internal_ADC_data[2];

ADC_chdata_t readed_data;
ADC_reg_t readed_register = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};


#ifdef _TEST_HIL_
//Register for HIL testing
ADC_reg_t ADC_def_reg = {
    /*CONFIG0*/ 0x02, 
    /*CONFIG1*/ 0x03,
    /*MUXSCH*/ 	0x00,
    /*MUXDIF*/ 	0x00, 
    /*MUXSG0*/ 	0xF1, 
    /*MUXSG1*/ 	0x0F, 
    /*SYSRED*/	0x30, 
    /*GPIOC*/	0x00, 
    /*GPIOD*/ 	0x00, 
    /*ID*/ 		0x00
};
#else
//Struct for the normal configuration of the ADC register. Modified this parameter for rewrite ADC register (see readme.md)
ADC_reg_t ADC_def_reg = {
    /*CONFIG0*/ 0x02, 
    /*CONFIG1*/ 0x03,
    /*MUXSCH*/  0x00,
    /*MUXDIF*/  0x00, 
    /*MUXSG0*/  0x71, 
    /*MUXSG1*/  0x0F, 
    /*SYSRED*/  0x20, 
    /*GPIOC*/   0x00, 
    /*GPIOD*/   0x00, 
    /*ID*/ 		0x00
};
#endif



/* static functions prototypes */
static INA_prog_t create_INA_prog (INA_field1_e field1, INA_field2_e field2, uint8_t value);
static void INA_send_bits (uint32_t word, uint8_t maxbit);
static void INA_send_program_cmd (INA_prog_t ina_prog_cmd);
static void LOADCELL_send0 (void); //manda il valore 0 nel registro della loadcell
static void LOADCELL_send1 (void); //manda il valore 1 nel registro della loadcell
static void LOADCELL_wait (void); //aspetta il tempo tra un impolso e l'altro





//----------------------------------------------------------------------------------------------------------------------------------------------------
/**
  * @brief  This function initialize external ADC and LOADCELL differential amplifier
  * @retval None
  */
void SCAU_Init(void)
{
	HAL_GPIO_WritePin(ADC_nRESET_GPIO_Port, ADC_nRESET_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(ADC_START_GPIO_Port, ADC_START_Pin, GPIO_PIN_RESET);
	
	HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_SET);	
	HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_SET);
	
	//Init peripheral
	SCAU_checkADCReg();
	SCAU_progLoadcell(GAIN1, GAIN2, OFFSET); //Paramaters: First Gain, Second Gain, Offset
	
	//TIMERS start
	HAL_TIM_Base_Start_IT(&htim1); 	//BLINK timer
	HAL_TIM_Base_Start_IT(&htim3); 	//CAN timer
	
	//ADC calibration and start
	HAL_ADCEx_Calibration_Start(&hadc);
	HAL_ADC_Start_IT(&hadc);
	
	//CAN start
	CAN1_start();
	
	HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_RESET);	
	HAL_GPIO_WritePin(LED_R_GPIO_Port, LED_R_Pin, GPIO_PIN_RESET);
	
	return;
}

/**
  * @brief  This function check the value of the ADC register and reprogram it
  * @retval None
  */
void SCAU_checkADCReg(void) 
{
	// RESET ADC
	ADC_reset();
	HAL_Delay(100);
	
	ADC_writeReg(0x00, ADC_def_reg.config0);
	ADC_writeReg(0x01, ADC_def_reg.config1);
	ADC_writeReg(0x02, ADC_def_reg.muxsch);
	ADC_writeReg(0x03, ADC_def_reg.muxdif);
	ADC_writeReg(0x04, ADC_def_reg.muxsg0);
	ADC_writeReg(0x05, ADC_def_reg.muxsg1);
	ADC_writeReg(0x06, ADC_def_reg.sysred);
	ADC_writeReg(0x07, ADC_def_reg.gpioc);
	
	HAL_Delay(100);
	
	// Read all Registers
	ADC_readAllReg(0x00); //salva i dati in readed_register
	
	//controllo che i registri appena programmati siano uguali a quelli che mi aspetto
	for(int i = 0; i < 9; i++)
	{
		if((((uint8_t*)&readed_register)[i] != ((uint8_t*)&ADC_def_reg)[i])) 
		{
			HAL_GPIO_WritePin(LED_Y_GPIO_Port, LED_Y_Pin, GPIO_PIN_RESET);
			while(1)
			{
				HAL_Delay(250);
				HAL_GPIO_TogglePin(LED_R_GPIO_Port, LED_R_Pin);
			}
		}
	}
	
	return;
}

/**
  * @brief  This function read ADC data
  * @retval None
  */
void SCAU_readADCValue(void)
{
	HAL_StatusTypeDef timeout_control;
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	
	uint8_t cmd = 0x30; //Read channel data command, MUL = 1
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);	
		
	if(HAL_SPI_Receive(&hspi1, (uint8_t*)&readed_data, 3, TIMEOUT) == HAL_OK)
	{
		//if((readed_data.status_byte & 0x80) != 0)
		{
			new_data = 1;
		}
	}
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	
	return;
}

/**
  * @brief  This function reset the ADC 
  * @retval None
  */
void ADC_reset() 
{
	uint8_t cmd = 0xC0;
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	
	return;
}
/**
  * @brief  This function read one register of the ADC
  * @retval The readed data
  */
uint8_t ADC_readReg(uint8_t addr)
{
	uint8_t cmd = 0x40 | addr;
	uint8_t return_value;
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);
	HAL_SPI_Receive(&hspi1, &return_value, 1, TIMEOUT);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	
	return return_value;
}
/**
  * @brief  This function read multiple registers of the ADC
  * @retval None
  */
void ADC_readAllReg(uint8_t addr)
{
	uint8_t cmd = 0x50 | addr;
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);
	HAL_SPI_Receive(&hspi1, (uint8_t*)&readed_register, sizeof(readed_register), TIMEOUT);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	
	return;
}
/**
  * @brief  This function write one register of the ADC
  * @retval None
  */
void ADC_writeReg(uint8_t addr, uint8_t value) 
{
	uint8_t cmd = 0x60 | addr;
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);
	HAL_SPI_Transmit(&hspi1, &value, 1, TIMEOUT);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	
	return;
}
/**
  * @brief  This function write multiple registers of the ADC
  * @retval None
  */
void ADC_writeAllReg(uint8_t addr, ADC_reg_t* value)
{
	uint8_t cmd = 0x70 | addr;
	
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_RESET);
	HAL_SPI_Transmit(&hspi1, &cmd, 1, TIMEOUT);
	HAL_SPI_Transmit(&hspi1, (uint8_t*)&value, sizeof(value), TIMEOUT);
	HAL_GPIO_WritePin(SPI1_nCS_GPIO_Port, SPI1_nCS_Pin, GPIO_PIN_SET);
	return;
}





static INA_prog_t INA_create_prog_cmd (INA_field1_e field1, INA_field2_e field2, uint8_t value)
{
    INA_prog_t ina_prog_cmd = 
    {
        .sop = INA_SOP,
        .field1 = field1,
        .field2 = field2,
        .dummy = INA_DUMMY,
        .value = value,
        .eop = INA_EOP
    };
    return ina_prog_cmd;
}


static void INA_send_bits (uint32_t word, uint8_t maxbit)
{
    for (int8_t i=(maxbit-1); i>=0; i--)
    {
        LOADCELL_wait();
        if ((word & (1<<i)) != 0) LOADCELL_send1();
        else LOADCELL_send0();
    }
}


static void INA_send_program_cmd (INA_prog_t ina_prog_cmd)
{
    INA_send_bits (ina_prog_cmd.sop, 12);
    INA_send_bits (ina_prog_cmd.field1, 2);
    INA_send_bits (ina_prog_cmd.field2, 2);
    INA_send_bits (ina_prog_cmd.dummy, 2);
    INA_send_bits (ina_prog_cmd.value, 8);
    INA_send_bits (ina_prog_cmd.eop, 12);
}

/**
  * @brief  This function program the LOADCELL differential amplifier
  * @retval None
  */
void SCAU_progLoadcell (uint8_t first_gain, uint8_t second_gain, uint8_t offset)
{
	//Controllo valori dei parametri
	if(first_gain > 127) first_gain = 127;
	if(second_gain > 7)  second_gain = 7;

    INA_prog_t gain1_prog_cmd  = INA_create_prog_cmd (INA_SIMULATE_PARAMETER_VALUE, INA_FIRST_GAIN_STAGE_CODE,  GAIN1);
    INA_prog_t gain2_prog_cmd  = INA_create_prog_cmd (INA_SIMULATE_PARAMETER_VALUE, INA_SECOND_GAIN_STAGE_CODE, GAIN2);
    INA_prog_t offset_prog_cmd = INA_create_prog_cmd (INA_SIMULATE_PARAMETER_VALUE, INA_OUTPUT_OFFSET_CODE,     OFFSET);

    INA_send_program_cmd (gain1_prog_cmd);
    INA_send_program_cmd (gain2_prog_cmd);
    INA_send_program_cmd (offset_prog_cmd);
}





//LOADCELL functions____________
/**
  * @brief  This function wait between pulses
  * @retval None
  */
static void LOADCELL_wait (void)
{
	//timer tick: 5us, time: 25us
	TIM2->CNT = 0;
	HAL_TIM_Base_Start (&htim2);
	HAL_GPIO_WritePin (DIFF_AMP_IN_GPIO_Port, DIFF_AMP_IN_Pin, GPIO_PIN_RESET);
	while (TIM2->CNT < 5);
	HAL_TIM_Base_Stop (&htim2);
}

//manda 1 nel registro
/**
  * @brief  This function send 1 to LOADCELL differential amplifier
  * @retval None
  */
static void LOADCELL_send1 (void)
{
	//timer tick: 5us, time: 75us
	TIM2->CNT = 0;
	HAL_TIM_Base_Start (&htim2);
	HAL_GPIO_WritePin (DIFF_AMP_IN_GPIO_Port, DIFF_AMP_IN_Pin, GPIO_PIN_SET);
	while (TIM2->CNT < 15);
	HAL_GPIO_WritePin (DIFF_AMP_IN_GPIO_Port, DIFF_AMP_IN_Pin, GPIO_PIN_RESET);
	HAL_TIM_Base_Stop (&htim2);
	return;
}

//manda 0 nel registro
/**
  * @brief  This function send 0 to LOADCELL differential amplifier
  * @retval None
  */
static void LOADCELL_send0 (void)
{
	//timer tick: 5us, time: 5us
	TIM2->CNT = 0;
	HAL_TIM_Base_Start (&htim2);
	HAL_GPIO_WritePin (DIFF_AMP_IN_GPIO_Port, DIFF_AMP_IN_Pin, GPIO_PIN_SET);
	while (TIM2->CNT < 1);
	HAL_GPIO_WritePin(DIFF_AMP_IN_GPIO_Port, DIFF_AMP_IN_Pin, GPIO_PIN_RESET);
	HAL_TIM_Base_Stop (&htim2);
	return;
}
