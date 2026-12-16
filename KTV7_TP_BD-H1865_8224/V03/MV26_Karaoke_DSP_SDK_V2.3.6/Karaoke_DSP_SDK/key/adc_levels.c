/**
 *************************************************************************************
 * @file	adc_levels.c
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 for  Sliding rheostat
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#include "adc_levels.h"
#include "adc.h"
#include "config.h"
#include "timeout.h"
#include "key_process.h"
#include "gpio.h"
#include "debug.h"
#include "key_comm.h"
#include "misc.h"
#include "ctrlvars.h"
#include "user_config.h"

#if CFG_ADC_LEVEL_KEY_EN
TIMER   ADCLevelsScanTimer;
uint8_t ADCLevelsScanCount = 0;
uint8_t ADCLevelChannelTotal;
uint16_t ADCLevelsValue[13]  = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
static uint16_t ADCLevelsChannel[13];
ADCLevelsMsg SliderResistor;

extern const uint16_t ADCLevelsMsgTab[13];

//adc 电位器电压列表，供参考
const uint16_t adc_tab[]={
	(ADC_020V+ADC_000V)/2,
	(ADC_040V+ADC_020V)/2,	
	(ADC_060V+ADC_040V)/2,
	(ADC_080V+ADC_060V)/2,	
	(ADC_100V+ADC_080V)/2,
	(ADC_120V+ADC_100V)/2,	
	(ADC_140V+ADC_120V)/2,
	(ADC_160V+ADC_140V)/2,		
};	

/*
****************************************************************
* adc电位器初始化函数
*
*
****************************************************************
*/
void ADCLevelsKeyInit(void)
{
    uint8_t k;

    uint32_t adc_ch;

	ADCLevelChannelTotal = 0;

    adc_ch = ADCLEVL_CHANNEL_MAP;
	
	for(k = 0; k< (sizeof(ADC_CHANNEL_Select_Tab)/sizeof(ADC_CHANNEL_Select_Tab[0])); k++)
	{
		if( adc_ch & ADC_CHANNEL_Select_Tab[k] )
		{
			GPIO_RegOneBitSet(ADC_CHANNEL_Init_Tab[k*2], ADC_CHANNEL_Init_Tab[k*2 + 1]);

			ADCLevelsChannel[ADCLevelChannelTotal] = ADC_CHANNEL_Select_Tab[k];

			ADCLevelChannelTotal++;
		}
	}
	
	gCtrlVars.ADC_LEVEL_CHANGE_Flag = ADCLevelChannelTotal;

	TimeOutSet(&ADCLevelsScanTimer, 0);
}

/*
****************************************************************
* adc电位器稳定性滤波处理
*
*
****************************************************************
*/
uint8_t CompareJitter(uint16_t CurVal, uint16_t PreVal)
{
     uint16_t err;
	 
	//---------上下误差--------------------------------------//
	if(CurVal > PreVal)
	{
		err = CurVal -PreVal;
	}
	else
	{
		err = PreVal - CurVal;
	}		

	if(err > 100)//40*(3.3/4095) *1000 = XXxmV
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

/*
****************************************************************
* adc电位器扫描处理
*
*
****************************************************************
*/
void ADCLevelsScan(void)
{
	uint16_t     Val;
    
    if(!IsTimeOut(&ADCLevelsScanTimer))
	{
		return ;
	}
	TimeOutSet(&ADCLevelsScanTimer, ADCLevelsTimer);

	if(ADCLevelChannelTotal == 0) return;

	ADCLevelsScanCount++;

	if(ADCLevelsScanCount >= ADCLevelChannelTotal)
	{
		ADCLevelsScanCount = 0;
	}

	if(gCtrlVars.init_param & 0x01)
	{
		gCtrlVars.init_param &= ~0x01;

		for(Val = 0; Val < ADCLevelChannelTotal; Val++)
		{
			ADCLevelsValue[Val] = 0xffff;
		}
	}
	
    Val = GetAdcVal(ADCLevelsChannel[ADCLevelsScanCount]);	 

	if(CompareJitter(Val,ADCLevelsValue[ADCLevelsScanCount]))
	{  
		if(Val != ADCLevelsValue[ADCLevelsScanCount])/////
		{
			ADCLevelsValue[ADCLevelsScanCount] =  Val;
			//----0-0f  ,maybe modfiy-----------//
			if(Val > 4095)
			{
				Val = (MAX_ADCLEVL_STEP-1);
			}
			else
			{
				Val >>= 7;
			}

			Val &= (MAX_ADCLEVL_STEP-1);
			//--------------------------------------//	 
			SliderResistor.index = ADCLevelsScanCount;

			SliderResistor.value = Val;
		}		
	}    
}

/*
****************************************************************
* adc电位器处理主函数
*
*
****************************************************************
*/
void AdcLevelKeyProcess(void)
{
	uint32_t msg;

	uint8_t prg[4];

	SliderResistor.index = 100;
	SliderResistor.value = 0;

	ADCLevelsScan();

	if(SliderResistor.index < ADCLevelChannelTotal)
	{
		msg = ADCLevelsMsgTab[SliderResistor.index];
		prg[0] = 0;
		prg[1] = 0;
		prg[2] = 0;
		prg[3] = SliderResistor.value;
		SendMessage(&msg,(uint8_t *)&prg);
	}
}

void AdcLevelKeyInit(uint8_t ADCLevelsScanNum)
{

 	uint32_t msg;
	uint16_t     Val;

	uint8_t prg[4];

	SliderResistor.index = 100;
	SliderResistor.value = 0;

   Val = GetAdcVal(ADCLevelsChannel[ADCLevelsScanNum]);	 

	if(CompareJitter(Val,ADCLevelsValue[ADCLevelsScanNum]))
	{  
		if(Val != ADCLevelsValue[ADCLevelsScanNum])/////
		{
			ADCLevelsValue[ADCLevelsScanNum] =  Val;
			//----0-0f  ,maybe modfiy-----------//
			if(Val > 4095)
			{
				Val = (MAX_ADCLEVL_STEP-1);
			}
			else
			{
				Val >>= 7;
			}

			Val &= (MAX_ADCLEVL_STEP-1);
			//--------------------------------------//	 
			SliderResistor.index = ADCLevelsScanNum;

			SliderResistor.value = Val;
		}		
	}    

	if(SliderResistor.index < ADCLevelChannelTotal)
	{
		msg = ADCLevelsMsgTab[SliderResistor.index];
		prg[0] = 0;
		prg[1] = 0;
		prg[2] = 0;
		prg[3] = SliderResistor.value;
		SendMessage(&msg,(uint8_t *)&prg);
	}


}

void ADC_LEVEL_INIT(void)
{
	static uint8_t i = 0;
	
	if(!gCtrlVars.ADC_LEVEL_INIT_Flag)
	{
		if(i < gCtrlVars.ADC_LEVEL_CHANGE_Flag)
		{
			AdcLevelKeyInit(i);
			i++;
		}
		else
		{
			i = 0;
			gCtrlVars.ADC_LEVEL_INIT_Flag = 1;
		}
	}
}


#endif
