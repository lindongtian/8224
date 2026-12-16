/**
 *************************************************************************************
 * @file	gpio_key.c
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 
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
#include "gpio_key.h"

#if CFG_GPIO_KEY_EN
TIMER GpioKeyScanTimer;

KEYBOARD_MSG io_key_msg;

const uint32_t GPIOKey_Init_Tab[][5] =
{
	#if CFG_SOFT_POWER_KEY_EN
	{POWER_KEY_OE,POWER_KEY_IE,POWER_KEY_PU,POWER_KEY_PD,POWER_KEY_PIN},
	#endif
	#if CFG_GPIO_KEY1_EN
	{GPIO_KEY1_OE,GPIO_KEY1_IE,GPIO_KEY1_PU,GPIO_KEY1_PD,GPIO_KEY1},
	#endif
	#if CFG_GPIO_KEY2_EN
	{GPIO_KEY2_OE,GPIO_KEY2_IE,GPIO_KEY2_PU,GPIO_KEY2_PD,GPIO_KEY2},
	#endif	   
};	

/*
****************************************************************
* 根据对应GPIO检测为低，获取key的index
*1.每路GPIO对应1个key
*
****************************************************************
*/
static uint16_t GpioKeyGetIndex(void)
{
	uint16_t KeyIndex;

	KeyIndex = NO_KEY;

#if CFG_SOFT_POWER_KEY_EN
	if(!GPIO_RegOneBitGet(POWER_KEY_IN,POWER_KEY_PIN))
	{
		KeyIndex = 0;
		return KeyIndex;
	}
#endif
#if CFG_GPIO_KEY1_EN
	if(!GPIO_RegOneBitGet(GPIO_KEY1_IN,GPIO_KEY1))
	{
		KeyIndex = 1;
	}
#endif
#if CFG_GPIO_KEY2_EN	
	else if(!GPIO_RegOneBitGet(GPIO_KEY2_IN,GPIO_KEY2))
	{
		KeyIndex = 2;
	}
#endif
	return KeyIndex;
}

/*
****************************************************************
* GPIO KEY扫描处理
*
*
****************************************************************
*/
void GpioKeyScan(void)
{
    #define GPIO_KEY_SCAN_TIME 5

	
	uint16_t KeyIndex;

	if(!IsTimeOut(&GpioKeyScanTimer))
	{
		return;
	}

	TimeOutSet(&GpioKeyScanTimer, GPIO_KEY_SCAN_TIME);

	KeyIndex = GpioKeyGetIndex();

	io_key_msg.key_type = IOKEY_ID;

	io_key_msg.key_value = KeyIndex;
	
	KeyJitter(&io_key_msg);
}

/*
****************************************************************
* GPIO KEY处理主函数
*
*
****************************************************************
*/
void GpioKeyProcess(void)
{
     GpioKeyScan();
}

/*
****************************************************************
* GPIO KEY初始化函数
*
*
****************************************************************
*/
void GpioKeyInit(void)
{
    volatile uint32_t i,pu,pd,ie,oe,pin;

	io_key_msg.key_type            = 0x00;
	io_key_msg.key_state           = KEY_UNKOWN_TYPE;
	io_key_msg.key_scan_state      = KEY_SCAN_STATE_IDLE;
	io_key_msg.key_pre_value       = NO_KEY;
	io_key_msg.key_value           = NO_KEY;
	io_key_msg.key_scan_counter    = 0;

	io_key_msg.key_dbclick_en      = 0;
	io_key_msg.key_dbclick_counter = 0;
	io_key_msg.key_dbclick_timeout = 0;	
	io_key_msg.key_dbclick_msg     = NO_KEY;
	io_key_msg.key_click_msg       = NO_KEY;

	TimeOutSet(&GpioKeyScanTimer, 0);

	#if CFG_SOFT_POWER_KEY_EN || CFG_GPIO_KEY1_EN || CFG_GPIO_KEY2_EN
	for(i = 0; i < sizeof(GPIOKey_Init_Tab)/sizeof(GPIOKey_Init_Tab[0]); i++)
	{
		oe    = GPIOKey_Init_Tab[i][0];
		ie    = GPIOKey_Init_Tab[i][1];
		pu    = GPIOKey_Init_Tab[i][2];
		pd    = GPIOKey_Init_Tab[i][3];
		pin   = GPIOKey_Init_Tab[i][4];

		///input en
		GPIO_RegOneBitSet(ie, pin);
		GPIO_RegOneBitClear(oe, pin);
		///pull enable
		GPIO_RegOneBitSet(pu, pin);
		GPIO_RegOneBitClear(pd, pin);  
	}
	#endif
}
#endif
