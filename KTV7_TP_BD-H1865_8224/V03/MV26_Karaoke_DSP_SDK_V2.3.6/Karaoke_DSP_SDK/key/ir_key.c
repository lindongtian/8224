/**
 *************************************************************************************
 * @file	ir_key.c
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
#include "gpio.h"
#include "misc.h"
#include "ir_key.h"
#include "ir_nec_key.h" 
#include "key_comm.h"

#if CFG_IR_KEY_EN

#define IR_KEY_SCAN_TIME 1

TIMER IRKeyScanTimer;

uint16_t IR_TimeoutCounter;

KEYBOARD_MSG ir_key_msg;

#define IR_MANU_ID 0xff00

const uint8_t IR_TAB[]=
{
	0xf0,
	0xf1,
	0xf2,
	0xf3,
	0xf4,
	0xf5,
	0xf6,
	0xf7,
	0xf8,
	0xf9,	
};
	
//get ir key index
static uint16_t GetIrKeyIndex(void)
{
    static uint32_t IrKeyVal;
    static uint16_t KeyIndex = NO_KEY;

	if(IR_TimeoutCounter)///10ms*12
	{
		IR_TimeoutCounter--;

		//return KeyIndex;
	}

    IrKeyVal = GetIRNecKeyIndex();

    if(((IrKeyVal >> 24) & 0x000000FF) + ((IrKeyVal >> 16) & 0x000000FF) != 0xFF)
    {
        if(IR_TimeoutCounter==0)   KeyIndex = NO_KEY;/////ir
		return KeyIndex;
    }

    if((IrKeyVal & 0x0000FFFF) == IR_MANU_ID)
    {
        for(KeyIndex = 0; KeyIndex < sizeof(IR_TAB)/sizeof(IR_TAB[0]); KeyIndex++)
        {
            if(((IrKeyVal >> 24) & 0x000000FF) == IR_TAB[KeyIndex])
            {    
                break;
            }
        }

		if(KeyIndex == sizeof(IR_TAB)/sizeof(IR_TAB[0]))
		{
			if(IR_TimeoutCounter==0)   KeyIndex = NO_KEY;////////ir
			return KeyIndex;
		}
    }
	
	IR_TimeoutCounter = 110;///10ms*11
	return KeyIndex;
	
}


// check ir key input
// return : low 14 bits -- keyid¡ê?high 2 bits -- keystate
void IrKeyScan(void)
{
	uint16_t KeyIndex;

	if(!IsTimeOut(&IRKeyScanTimer))
	{
		return;
	}

	TimeOutSet(&IRKeyScanTimer, IR_KEY_SCAN_TIME);

	KeyIndex = GetIrKeyIndex();
	
	ir_key_msg.key_type = IRKEY_ID;
	
	ir_key_msg.key_value = KeyIndex;

	KeyJitter(&ir_key_msg);

}


void IrKeyProcess(void)
{
     IrKeyScan();
}

void IrKeyInit(void)
{

	ir_key_msg.key_type            = 0x00;
	ir_key_msg.key_state           = KEY_UNKOWN_TYPE;
	ir_key_msg.key_scan_state      = KEY_SCAN_STATE_IDLE;
	ir_key_msg.key_pre_value       = NO_KEY;
	ir_key_msg.key_value           = NO_KEY;
	ir_key_msg.key_scan_counter    = 0;

	ir_key_msg.key_dbclick_en      = 0;
	ir_key_msg.key_dbclick_counter = 0;
	ir_key_msg.key_dbclick_timeout = 0;	
	ir_key_msg.key_dbclick_msg     = NO_KEY;
	ir_key_msg.key_click_msg       = NO_KEY;

	TimeOutSet(&IRKeyScanTimer, 0);

	IR_TimeoutCounter = 0;

    IRNecKeyInit();
}

#endif
