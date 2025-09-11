/**
  ******************************************************************************
  * File Name          : scau.h
  * Description        : This file contains define needed by scau.c
  ******************************************************************************
	*/

//INCLUDES
#ifndef _SCAU_HEADER_
#define _SCAU_HEADER_

#include "main.h"
#include "adc.h"
#include "can.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"

/* ============================================================
/                     ADC STRUCTS AND DEFINES                
/  ============================================================*/
typedef struct 
{
	uint8_t status_byte; // NEW _ OVF _ SUPPLY _ CHID4 _CHID3 _CHID2 _ CHID1 _ CHID0
	uint8_t MSB;
	uint8_t LSB;
} ADC_chdata_t;


typedef struct {
	uint8_t config0;
	uint8_t config1;
	uint8_t muxsch;
	uint8_t muxdif;
	uint8_t muxsg0;
	uint8_t muxsg1;
	uint8_t sysred;
	uint8_t gpioc; //GPIO of ADC are not used
	uint8_t gpiod;
	uint8_t ID;
} __attribute__((__packed__)) ADC_reg_t;



/* ============================================================
/                     INA STRUCTS AND DEFINES                
/  ============================================================*/

//INA Configuration
#define GAIN1 	(uint8_t)61			//0 - 127, code=61 => G=5.013
#define GAIN2 	(uint8_t)1			//0 - 7, code=1 => G=25, code=5 => G=100
#define OFFSET 	(uint8_t)128		//0 - 255, 128=Vcc/2


#define INA_SOP     (uint16_t)0x801       //binary: 1000 0000 0001
#define INA_EOP     (uint16_t)0x7Fe       //binary: 0111 1111 1110
#define INA_DUMMY   (uint8_t)0x2         //binary: 10

typedef enum
{
    INA_CHANGE_SENSE_CURRENT=0,
    INA_SIMULATE_PARAMETER_VALUE,
    INA_PROGRAM_PARAMETER_VALUE,
    INA_READ_PARAMETER_VALUE
}INA_field1_e;

typedef enum
{
    INA_SECOND_GAIN_STAGE_CODE=0,
    INA_FIRST_GAIN_STAGE_CODE,
    INA_OUTPUT_OFFSET_CODE,
    INA_OTHER_FUNCTIONS
}INA_field2_e;


typedef struct __packed
{
    uint64_t sop:12;
    uint64_t field1:2;
    uint64_t field2:2;
    uint64_t dummy:2;
    uint64_t value:8;
    uint64_t eop:12;
}INA_prog_t;





void SCAU_Debug(void); 
void SCAU_Init(void); //Inizialize SCAU

void ADC_reset(void); //manda un segnale di reset all'ADC
uint8_t ADC_readReg(uint8_t addr);
void ADC_readAllReg(uint8_t addr);
void ADC_writeReg(uint8_t addr, uint8_t value);
void ADC_writeAllReg(uint8_t addr, ADC_reg_t* value);
	
void SCAU_checkADCReg(void); //Read and write register parameters
void SCAU_readADCValue(void);

void SCAU_progLoadcell(uint8_t first_gain, uint8_t second_stage, uint8_t offset); //Write the volatile register of the loadcell differential apmplifier


//exported global variables
extern ADC_chdata_t readed_data;
extern ADC_reg_t ADC_def_reg;

#endif /*_SCAU_HEADER_*/
