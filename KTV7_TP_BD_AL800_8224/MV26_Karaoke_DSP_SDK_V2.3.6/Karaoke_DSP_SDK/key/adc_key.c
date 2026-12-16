/**
 *************************************************************************************
 * @file	adc_key.c
 * @author	 
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 for adc key
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#include "user_config.h"
#include "adc_key.h"
#include "adc.h"
#include "config.h"
#include "timeout.h"
#include "key_process.h"
#include "key_comm.h"
#include "gpio.h"
#include "misc.h"

#if CFG_ADC_KEY_EN

TIMER AdcKeyScanTimer;
KEYBOARD_MSG ad_key1_msg;
/*
 * ******************************************
 * 标准电阻值： 上拉 10k (3.30V)
 * 0 = 100(0.00V), 1 = 1K(0.30V),  2 = 2.2K(0.59V), 3 = 3.6K(0.87V), 4= 5.6K(1.18V), 5 = 8.2K(1.48V), 
 * 6 = 12K(1.80V), 7 = 18K(2.10V), 8 = 27K(2.40V),  9 = 47K(2.70V),  10=100K(3.00V),
 *
 ********************************************
*/
#define NORMAL_ADKEY         (1)    ///1 = 标准的ADKEY值处理，0 = 用户自定义ADKEY值处理

#define  ADC_KEY_CHANNEL_1          (ADC_CHANNEL1)
#define  ADC_KEY_CHANNEL_2          (ADC_CHANNEL2)
#define  ADC_KEY_SCAN_TIME			(10)
#define  ADC_KEY_JITTER_TIME		(30)
#define  ADC_KEY_CP_TIME		    (1000)
#define  ADC_KEY_CPH_TIME			(200)
#define	 ADC_KEY_COUNT				(11)
#define	 ADC_KEY_FULL_VAL			(4096)


#define ADKEY_0    (ADC_000V+ADC_030V)/2
#define ADKEY_1    (ADC_030V+ADC_060V)/2
#define ADKEY_2    (ADC_060V+ADC_085V)/2
#define ADKEY_3    (ADC_085V+ADC_110V)/2
#define ADKEY_4    (ADC_110V+ADC_140V)/2
#define ADKEY_5    (ADC_140V+ADC_165V)/2
#define ADKEY_6    (ADC_165V+ADC_180V)/2
#define ADKEY_7    (ADC_180V+ADC_200V)/2
#define ADKEY_8    (ADC_200V+ADC_230V)/2
#define ADKEY_9    (ADC_230V+ADC_260V)/2
#define ADKEY_10   (ADC_260V+ADC_290V)/2
#define ADKEY_11   (ADC_000V+ADC_030V)/2
#define ADKEY_12   (ADC_000V+ADC_030V)/2
#define ADKEY_13   (ADC_000V+ADC_030V)/2
#define ADKEY_14   (ADC_000V+ADC_030V)/2

const uint16_t UserADKey_Tab[9]=
{
	ADKEY_0,
	ADKEY_1,
	ADKEY_2,
	ADKEY_3,
	ADKEY_4,
	ADKEY_5,
	ADKEY_6,
	ADKEY_7,
	ADKEY_8,
};

/*
****************************************************************
* 根据采样的ADC值，获取key的index
*1.每路ADC最多支持11个KEY
*
****************************************************************
*/
static uint16_t AdcKeyGetIndex(uint32_t Channel)
{
	uint16_t Val,i;	
	uint16_t KeyIndex = NO_KEY;

	Val = GetAdcVal(Channel);
	
#if NORMAL_ADKEY

	if(Val >= (ADC_KEY_FULL_VAL - (ADC_KEY_FULL_VAL / ADC_KEY_COUNT)))
	{
		return NO_KEY;
	}
	
	KeyIndex = (Val + (ADC_KEY_FULL_VAL / ADC_KEY_COUNT) / 2) * ADC_KEY_COUNT / ADC_KEY_FULL_VAL;
    
	return KeyIndex;

#else

	for(i = 0; i < sizeof(UserADKey_Tab)/sizeof(UserADKey_Tab[0]); i++)
	{
		if(Val < UserADKey_Tab[i])
		{
			return i;
		}
	}
	
	return NO_KEY;
	
#endif

   
}
/*
****************************************************************
* 获取adc key的index值
*
*
****************************************************************
*/
uint16_t AdcKeyGetIndexForWakeUp(void)
{
	uint16_t KeyIndex;

	uint32_t adc_ch;   
	
	adc_ch = ADCKEY_CHANNEL_MAP;
	if(adc_ch & ADCKEY_1_MAP)
	{
		KeyIndex = AdcKeyGetIndex(ADCKEY_1_MAP);

	}
    if(adc_ch & ADCKEY_2_MAP)
	{
		if(KeyIndex == NO_KEY)
		{
			KeyIndex = AdcKeyGetIndex(ADCKEY_2_MAP);		
		}
	}
	return KeyIndex;
}
/*
****************************************************************
* adc按键扫描处理
*1.目前sdk支持2路adc key
*
****************************************************************
*/
void AdcKeyScan(void)
{
	
	uint16_t KeyIndex;

	uint32_t adc_ch;   

	if(!IsTimeOut(&AdcKeyScanTimer))
	{
		return ;
	}

    TimeOutSet(&AdcKeyScanTimer, KEY_SCAN_TIME);
	
	adc_ch = ADCKEY_CHANNEL_MAP;

	KeyIndex = NO_KEY;
    if(adc_ch & ADCKEY_1_MAP)
	{
		KeyIndex = AdcKeyGetIndex(ADCKEY_1_MAP);

		if(KeyIndex !=NO_KEY)
		{
			ad_key1_msg.key_type = ADK1_ID;
		}
	}
    if(adc_ch & ADCKEY_2_MAP)
	{
		if(KeyIndex == NO_KEY)
		{
			KeyIndex = AdcKeyGetIndex(ADCKEY_2_MAP);
			if(KeyIndex !=NO_KEY)
			{
				ad_key1_msg.key_type = ADK2_ID;
			}			
		}
	}

    if(ad_key1_msg.key_type != ad_key1_msg.key_type_bakup)
    {
    	ad_key1_msg.key_type_bakup      = ad_key1_msg.key_type;
    	ad_key1_msg.key_scan_state      = KEY_SCAN_STATE_IDLE;
    	ad_key1_msg.key_pre_value       = NO_KEY;
    	ad_key1_msg.key_value           = NO_KEY;
    	ad_key1_msg.key_scan_counter    = 0;
    	ad_key1_msg.key_dbclick_counter = 0;
    	ad_key1_msg.key_dbclick_timeout = 0;
    }

	ad_key1_msg.key_value = KeyIndex;
	
	KeyJitter(&ad_key1_msg);
}

/*
****************************************************************
* adc按键处理主函数
*1.目前sdk支持2路adc key
*
****************************************************************
*/
void AdcKeyProcess(void)
{
     AdcKeyScan();
}

/*
****************************************************************
* adc按键初始化函数
*
*
****************************************************************
*/
void AdcKeyInit(void)
{
	uint8_t k;	
	uint32_t adc_ch;

	ad_key1_msg.key_type            = 0x00;
	ad_key1_msg.key_type_bakup      = UNKNOW_KEY_ID;
	ad_key1_msg.key_state           = KEY_UNKOWN_TYPE;
	ad_key1_msg.key_scan_state      = KEY_SCAN_STATE_IDLE;
	ad_key1_msg.key_pre_value       = NO_KEY;
	ad_key1_msg.key_value           = NO_KEY;
	ad_key1_msg.key_scan_counter    = 0;

	ad_key1_msg.key_dbclick_en      = 0;
	ad_key1_msg.key_dbclick_counter = 0;
	ad_key1_msg.key_dbclick_timeout = 0;	
	ad_key1_msg.key_dbclick_msg     = NO_KEY;//某个KEY做双击按键消息设置，例：FUNC_ID_AUTO_TUNE为双击消息，ad_key1_msg.key_dbclick_msg=FUNC_ID_AUTO_TUNE；
	ad_key1_msg.key_click_msg       = NO_KEY;//某个KEY做单击按键消息设置，例：FUNC_ID_SHUNNING为单击消息，ad_key1_msg.key_click_msg=FUNC_ID_SHUNNING；

	TimeOutSet(&AdcKeyScanTimer, KEY_SCAN_TIME);
		
	adc_ch = ADCKEY_CHANNEL_MAP;
		
	for(k = 0; k< (sizeof(ADC_CHANNEL_Select_Tab)/sizeof(ADC_CHANNEL_Select_Tab[0])); k++)
	{
		if( adc_ch & ADC_CHANNEL_Select_Tab[k] )
		{
			GPIO_RegOneBitSet(ADC_CHANNEL_Init_Tab[k*2], ADC_CHANNEL_Init_Tab[k*2 + 1]);
		}
	}
}
#endif
