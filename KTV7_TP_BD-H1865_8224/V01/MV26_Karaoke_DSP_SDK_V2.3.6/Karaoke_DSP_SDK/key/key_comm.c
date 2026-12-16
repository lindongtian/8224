/**
 *************************************************************************************
 * @file	key_comm.c
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 key General process
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#include "adc_key.h"
#include "adc.h"
#include "config.h"
#include "timeout.h"
#include "key_process.h"
#include "delay.h"
#include "watchdog.h"
#include "gpio.h"
#include "key_comm.h"

inline void GIE_ENABLE();
inline void GIE_DISABLE();

struct MSG_POOL
{
	uint16_t msg;
	uint8_t prg[MSG_POOL_PRG_LEN];
};
 
struct MSG_POOL  MsgPool[MSG_POOL_LEN];
 
uint16_t write_ptr = 0,read_ptr = 0;

#define OS_DLY()     WaitMs(1)

#define GIE_DIS()    //GIE_DISABLE()

#define GIE_EN()    // GIE_ENABLE()

/*************************************************
* 获取消息处理函数
*
*
***************************************************/
void GetMessage(uint32_t *msg,uint8_t *prg,uint32_t timeout)
{
	uint8_t i;
	do
	{
		GIE_DIS();

		if( read_ptr == write_ptr)
		{			
			*msg = NO_MSG;

			GIE_EN();

			return;
		}

		*msg = MsgPool[read_ptr].msg;

		for(i = 0; i < MSG_POOL_PRG_LEN; i++)
		{
			if(prg != NULL)  *(prg+i) = MsgPool[read_ptr].prg[i];
		}

		MsgPool[read_ptr].msg = NO_MSG;

		read_ptr++;

		if(read_ptr>=	MSG_POOL_LEN)
		{
			read_ptr = 0;
		}
		if(*msg != NO_MSG) 
		{
			GIE_EN();	

			return ;
		}
		GIE_EN();	

		if(timeout) {OS_DLY();}

#if CFG_WATCH_DOG_EN
		WDG_Feed();
#endif			 
	}while(timeout--);								
}

/*************************************************
* 发送消息处理函数
*
*
***************************************************/
void SendMessage(uint32_t *msg,uint8_t *prg)
{
	uint8_t i;

	uint16_t Id    =  *msg & 0xFFFF;

	GIE_DIS();

	if( (Id == FUNC_ID_NULL) || (Id > FUNC_ID_FIRMWARE_UPDATE) )//msg error
	{
		GIE_EN();

		return;
	}

	MsgPool[write_ptr].msg = *msg;

	for(i = 0; i < MSG_POOL_PRG_LEN; i++)
	{
		if(prg != NULL) MsgPool[write_ptr].prg[i] = *(prg+i);
	}

	write_ptr++;

	if(write_ptr>=	MSG_POOL_LEN)
	{
		write_ptr = 0;
	}

	GIE_EN();
}

/*************************************************
* 消息缓存清0处理函数
*
*
***************************************************/
void FlushMessage(void)
{
	uint8_t i,k;

	GIE_DIS();

	for(i = 0; i < MSG_POOL_LEN; i++)
	{
		MsgPool[i].msg = NO_MSG;

		for(k = 0;k<MSG_POOL_PRG_LEN;k++)
		{
			MsgPool[i].prg[k]= 0x00;
		}
	}

	read_ptr = write_ptr =0;

	GIE_EN();
}

/*************************************************
* 按键属性处理函数
*
*  按键开始按下
***************************************************/
void KEY_SCAN_IDLE(KEYBOARD_MSG *Msg)
{	
	if(Msg->key_value != NO_KEY)
	{
		Msg->key_pre_value  = Msg->key_value;
		Msg->key_scan_state = KEY_SCAN_STATE_SHORT_PRESS;
	}

	Msg->key_scan_counter  = 0;
}

/*************************************************
* 按键属性处理函数
*
*  按键短按释放和长按开始
***************************************************/
void KEY_SCAN_SHORT_PRESS(KEYBOARD_MSG *Msg)
{
	if(Msg->key_value != Msg->key_pre_value)
	{
		if(Msg->key_scan_counter > KEY_SHORT_PRESS_TIME)
		{
			//if(Msg->key_value == NO_KEY)
			{
				Msg->key_state	  = KEY_SHORT_RELEASED;
				Msg->key_value	  = Msg->key_pre_value;
				Msg->key_pre_value  = NO_KEY;
				TranslateMessage(Msg);
			}
		}
		Msg->key_scan_state	  = KEY_SCAN_STATE_IDLE;
		Msg->key_scan_counter  = 0;
		Msg->key_type_bakup    = UNKNOW_KEY_ID;
	}
	else
	{
		if(Msg->key_scan_counter	> KEY_SHORT_PRESS_TIME/2)
		{
			Msg->key_scan_state 	= KEY_SCAN_STATE_LONG_PRESS;
			Msg->key_state			= KEY_PRESSED;
			Msg->key_scan_counter	= 0;
			TranslateMessage(Msg);
		}
	}
}

/*************************************************
* 按键属性处理函数
*
*  1.按键长按保持；
   2.或短按释放，未到长按开始的时间，放手后，都认为是短按释放
***************************************************/
void KEY_SCAN_LONG_PRESS(KEYBOARD_MSG *Msg)
{
	if(Msg->key_value != Msg->key_pre_value)
	{
		//if(Msg->key_value == NO_KEY)
		{
			Msg->key_state = KEY_SHORT_RELEASED;
			Msg->key_value = Msg->key_pre_value;
			TranslateMessage(Msg);
		}
		Msg->key_scan_state    = KEY_SCAN_STATE_IDLE;
		Msg->key_scan_counter  = 0;
		Msg->key_type_bakup    = UNKNOW_KEY_ID;
	}
	if(Msg->key_scan_counter > KEY_LONG_PRESS_TIME)
	{
		Msg->key_scan_state 	= KEY_SCAN_STATE_LONG_PRESS_HOLD;
		Msg->key_state			= KEY_LONG_PRESSED;
		Msg->key_scan_counter	= 0;
		TranslateMessage(Msg);			  
	}
}

/*************************************************
* 按键属性处理函数
*
*  按键长按保持或长按释放
***************************************************/
void KEY_SCAN_LONG_PRESS_HOLD(KEYBOARD_MSG *Msg)
{
	if(Msg->key_value != Msg->key_pre_value)
	{
		if(Msg->key_value == NO_KEY)
		{
			Msg->key_state = KEY_LONG_RELEASED;
			Msg->key_value = Msg->key_pre_value;
			TranslateMessage(Msg);
		}

		Msg->key_scan_state    = KEY_SCAN_STATE_IDLE;
		Msg->key_scan_counter  = 0;
		Msg->key_type_bakup    = UNKNOW_KEY_ID;
	}

	if(Msg->key_scan_counter > KEY_HOLD_TIME)
	{
		Msg->key_state         = KEY_LONG_PRESS_HOLD;
		Msg->key_scan_counter  = 0;
		TranslateMessage(Msg);
	}
}

/*************************************************
* 按键双击或多击处理函数
*
*  
***************************************************/
void KEY_SCAN_DBCLICK(KEYBOARD_MSG *Msg)
{
	if(Msg->key_dbclick_en)
	{
		if( (Msg->key_dbclick_timeout) && (Msg->key_value == NO_KEY) )
		{
			Msg->key_dbclick_timeout--;
			if(Msg->key_dbclick_counter == 1) 
			{
				if(Msg->key_dbclick_timeout==0) 
				{
					SendMessage(&Msg->key_click_msg,NULL);
					Msg->key_dbclick_counter = 0;
				}
			}
			else if(Msg->key_dbclick_counter == 2) 
			{
				SendMessage(&Msg->key_dbclick_msg,NULL);
				Msg->key_dbclick_counter = 0;
				Msg->key_dbclick_timeout = 0;
			}
			else
			{
				Msg->key_dbclick_counter = 0; 
				Msg->key_dbclick_timeout = 0;
			}
		}
	}
}

/*************************************************
* 按键属性处理函数列表
*
*  
***************************************************/
void (*KeyScanStatus[])(KEYBOARD_MSG *Msg)=
{
     KEY_SCAN_IDLE,
	 	
	 KEY_SCAN_SHORT_PRESS, 	

	 KEY_SCAN_LONG_PRESS,

	 KEY_SCAN_LONG_PRESS_HOLD,   	
};

/*************************************************
* 按键属性处理主函数
*
*  
***************************************************/
void  KeyJitter(KEYBOARD_MSG *Msg)
{

    if(Msg->key_scan_state > KEY_SCAN_STATE_LONG_PRESS_HOLD) Msg->key_scan_state = KEY_SCAN_STATE_IDLE;

	Msg->key_scan_counter  += 1;

	KEY_SCAN_DBCLICK(Msg);

    (*KeyScanStatus[Msg->key_scan_state])(Msg);
}
			
