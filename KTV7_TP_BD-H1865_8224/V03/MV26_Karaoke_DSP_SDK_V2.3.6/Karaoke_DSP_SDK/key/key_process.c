/**
 *************************************************************************************
 * @file	key_process.c
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 key General process
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */
#include <stdint.h>
#include "adc.h"
#include "gpio.h"
#include "debug.h"
#include "config.h"
#include "adc_key.h"
#include "code_key.h"
#include "ctrlvars.h"
#include "audio_adc.h"
#include "key_process.h"
#include "adc_levels.h"
#include "irqn.h"
#include "uarts.h"
#include "uarts_interface.h"
#include "clk.h"
#include "backup.h"
#include "backup_interface.h"
#include "dac.h"
#include "watchdog.h"
#include "hw_interface.h"
#include "power_management.h"
#include "key_comm.h"
#include "audio_effect_interface.h"
#include "misc.h"
#include "gpio_key.h"
#include "ir_key.h"
#include "breakpoint.h"

void KeyAppProcess(uint16_t KeyId, uint8_t *prg);
extern const unsigned char BEEP_TAB[7008];
/*************************************************
* 电位器消息列表
*
*  注意：电位器和AD口必须一一对应，消息才会正确  采样的值才会正确！！！
***************************************************/
const uint16_t ADCLevelsMsgTab[13] =
{
		FUNC_ID_MIC_VOL_SET_LEVEL,

		FUNC_ID_REC_VOL_SET_LEVEL,

};
	
/*************************************************
* ADC KEY1按键属性对应消息列表
*
*  注：用户需要根据功能定义重新修改此表！！！
***************************************************/
static const uint16_t ADKEY1_TAB[][6] = 
{	
    //KEY_ID,  KEY_PRESS      KEY_SHORT_RELEASE      KEY_LONG_PRESS KEY_HOLD_PRESS    KEY_LONG_PRESS_RELEASE      
    #if CFG_DEEPSLEEP_EN
	{0x00,     NO_KEY,        FUNC_ID_MIC_DIG_VOL_DEC,	 FUNC_ID_DEEP_SLEEP,        NO_KEY,           NO_KEY,                },
	#else
	{0x00,     NO_KEY,        FUNC_ID_MIC_DIG_VOL_DEC,	 NO_KEY,        NO_KEY,           NO_KEY,                },
	#endif
	{0x01,     NO_KEY,        FUNC_ID_MIC_DIG_VOL_INC,   NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x02,     NO_KEY,        FUNC_ID_REVERB_GAIN_DEC,	 NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x03,     NO_KEY,        FUNC_ID_REVERB_GAIN_INC,	 NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x04,     NO_KEY,        FUNC_ID_BASS_GAIN_DEC,	 NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x05,     NO_KEY,        FUNC_ID_BASS_GAIN_INC,	 NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x06,     NO_KEY,        FUNC_ID_TREB_GAIN_DEC,     NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x07,     NO_KEY,        FUNC_ID_TREB_GAIN_INC,     NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x08,     NO_KEY,        FUNC_ID_EFFECT_MODE,       NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x09,     NO_KEY,        FUNC_ID_SHUNNING,          NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x0a,     NO_KEY,        FUNC_ID_VOICE_CUT,         NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x0b,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },    
    {0x0c,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x0d,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x0e,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x0f,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },      
};

/*************************************************
* ADC KEY2按键属性对应消息列表
*
*  注：用户需要根据功能定义重新修改此表！！！
***************************************************/
static const uint16_t ADKEY2_TAB[][6] = 
{	
    //KEY_ID,  KEY_PRESS      KEY_SHORT_RELEASE      KEY_LONG_PRESS KEY_HOLD_PRESS    KEY_LONG_PRESS_RELEASE      
	{0x00,     NO_KEY,        FUNC_ID_EFFECT_SOUND_1, NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x01,     NO_KEY,        FUNC_ID_EFFECT_SOUND_2, NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x02,     NO_KEY,        FUNC_ID_EFFECT_SOUND_3, NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x03,     NO_KEY,        FUNC_ID_EFFECT_SOUND_4,NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x04,     NO_KEY,        FUNC_ID_EFFECT_SOUND_5,NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x05,     NO_KEY,        FUNC_ID_EFFECT_SOUND_6,NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x06,     NO_KEY,        FUNC_ID_EFFECT_SOUND_7,          NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x07,     NO_KEY,        FUNC_ID_EFFECT_SOUND_8,            NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x08,     NO_KEY,        FUNC_ID_EFFECT_SOUND_9,       NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x09,     NO_KEY,        FUNC_ID_EFFECT_SOUND_10,                NO_KEY,        NO_KEY,           NO_KEY,                },
    #if CFG_UPGRADE_UDISK_EN
	{0x0a,     NO_KEY,        FUNC_ID_MUSIC_CHANNEL, FUNC_ID_UDISK_UPGRADE,        NO_KEY,           NO_KEY,                },
	#else
	{0x0a,     NO_KEY,        FUNC_ID_MUSIC_CHANNEL, NO_KEY,        NO_KEY,           NO_KEY,                },
	#endif
    {0x0b,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },    
    {0x0c,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x0d,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x0e,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x0f,     NO_KEY,        NO_KEY,                NO_KEY,        NO_KEY,           NO_KEY,                },    
};

/*************************************************
* GPIO按键属性对应消息列表
*
*  注：用户需要根据功能定义重新修改此表！！！
***************************************************/
static const uint16_t IOKEY_TAB[][6] = 
{	
    //KEY_ID,  KEY_PRESS      KEY_SHORT_RELEASE      KEY_LONG_PRESS KEY_HOLD_PRESS    KEY_LONG_PRESS_RELEASE      
    {0x00,     NO_KEY,        FUNC_ID_EFFECT_MODE,   FUNC_ID_POWER_KEY,   NO_KEY,           NO_KEY,                },
	{0x01,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x02,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x03,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x04,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x05,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x06,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x07,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },  
	{0x08,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x09,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x0a,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x0b,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },    
    {0x0c,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },  
	{0x0d,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x0e,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x0f,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },    

};

/*************************************************
* 遥控按键属性对应消息列表
*
*  注：用户需要根据功能定义重新修改此表！！！
***************************************************/
static const uint16_t IRKEY_TAB[][6] = 
{	
    //KEY_ID,  KEY_PRESS      KEY_SHORT_RELEASE      KEY_LONG_PRESS KEY_HOLD_PRESS    KEY_LONG_PRESS_RELEASE      
	{0x00,     NO_KEY,        FUNC_ID_EFFECT_MODE,   FUNC_ID_POWER_KEY,   NO_KEY,           NO_KEY,                },
	{0x01,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x02,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x03,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x04,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x05,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x06,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x07,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },  
	{0x08,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x09,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x0a,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x0b,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },    
    {0x0c,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },  
	{0x0d,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
	{0x0e,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },
    {0x0f,     NO_KEY,        NO_KEY,                NO_KEY,              NO_KEY,           NO_KEY,                },    

};
	
/*************************************************
* UART命令按键属性对应消息列表
*
*  注：用户需要根据功能定义重新修改此表！！！
***************************************************/
static const uint16_t UART_KEY_TAB[][6] = 
{	
    //KEY_ID,  KEY_PRESS      KEY_SHORT_RELEASE      KEY_LONG_PRESS KEY_HOLD_PRESS    KEY_LONG_PRESS_RELEASE      
	{0x00,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x01,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x02,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x03,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x04,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x05,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x06,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x07,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x08,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x09,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x0a,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x0b,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },    
    {0x0c,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },  
	{0x0d,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
	{0x0e,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },
    {0x0f,     NO_KEY,        NO_KEY,           NO_KEY,        NO_KEY,           NO_KEY,                },    

};
	
/*************************************************
* 按键消息发送处理函数
*
*  
***************************************************/
void TranslateMessage(KEYBOARD_MSG *Msg)
{
	uint32_t msg;
	uint16_t key_sta;
	uint16_t  KeyType,  KeyValue;

	KeyType = Msg->key_type;

	KeyValue = Msg->key_state;

	KeyValue <<= 8;

	KeyValue |=  Msg->key_value;

	PrintKeyStatus(KeyType,KeyValue);

	//hight 8bit = key_status :PRESS=1  SHORT_RELEASE=2 LONG_PRESS=3 HOLD_PRESS=4 LONG_PRESS_RELEASE =5
	key_sta  = (KeyValue >> 8)&0x00ff;

	//low 8bit = key_Value :0~~~255
	KeyValue = (KeyValue >> 0)&0x00ff;

	//KeyType :ADK1=1  ADK2=2  IOKEY=3 IIC_UART_KEY=4 IR_KEY=5
	  
	if(KeyType == ADK1_ID)//ADK1
	{
		msg = ADKEY1_TAB[KeyValue][key_sta];
	}
	else if(KeyType == ADK2_ID)//ADK2
	{
		msg = ADKEY2_TAB[KeyValue][key_sta];
	}
	else if(KeyType == IOKEY_ID)//io
	{
		msg = IOKEY_TAB[KeyValue][key_sta];
	}	
	else if(KeyType == UARTKEY_ID)//IIC,UART
	{
		msg = UART_KEY_TAB[KeyValue][key_sta];
	}	
	else if(KeyType == IRKEY_ID)//IIC,UART
	{
		msg = IRKEY_TAB[KeyValue][key_sta];
	}		  
	else
	{
		msg = NO_KEY;
	}	 
	  
	if(key_sta == 0)
	{
		DBG("Current press key id:%02x\n",KeyValue);
		msg = NO_KEY;
	}
	
	if(msg != NO_KEY) 
	{
		if(Msg->key_dbclick_en)
		{
			if((Msg->key_click_msg == msg)&&(Msg->key_state == KEY_SHORT_RELEASED))/////only short press key
			{
				Msg->key_dbclick_timeout = KEY_SHORT_PRESS_TIME*4;
				Msg->key_dbclick_counter += 1;
			}
			else
			{
				SendMessage(&msg,NULL);
				Msg->key_dbclick_timeout = 0;
				Msg->key_dbclick_counter = 0;
			}
		}
		else
		{
			SendMessage(&msg,NULL);
			#if CFG_BEEP_EN
			gCtrlVars.beep_en = 1;
			gCtrlVars.RemindSoundAddr = 0;
			gCtrlVars.RemindSoundSize = sizeof(BEEP_TAB);
			gCtrlVars.RemindSoundAddr = (uint8_t *)&BEEP_TAB[0];
			#endif
		}
	}
}

/*************************************************
* 编码开关处理函数
*
*  
***************************************************/
#if CFG_CODE_KEY_EN
void CodeKeyProcess(void)
{
    uint32_t msg;
    int32_t CodeKey = CodeKeyScan();
    
    switch(CodeKey)
    {
		case CODE_KEY_FORWARD:
			msg = FUNC_ID_MIC_ANA_VOL_DEC;
			SendMessage(&msg,NULL);
			break;

		case CODE_KEY_BACKWARD:
			msg = FUNC_ID_MIC_ANA_VOL_INC;
			SendMessage(&msg,NULL);
			break;

		default:
			break;
    }
}
#endif

/*************************************************
* UART KEY处理函数
*
*  
***************************************************/
#if CFG_UART_KEY_EN
void UartKeyProcess(void)
{
	uint8_t Val;
	uint32_t msg;

	UARTS_RecvByte(0, &Val);

	if(Val==0xff) return;

	msg = UART_KEY_TAB[Val][2];

	SendMessage(&msg,NULL);

}
/*
****************************************************************
* uart按键初始化函数
*
*
****************************************************************
*/
void UartKeyInit(void)
{


}
#endif////CFG_UART_KEY_EN
/*************************************************
* POWER KEY初始化配置函数
*
*  
***************************************************/
#if CFG_POWER_KEY_EN
void PowerKeyInit(void)
{
	Backup_Clock(BACKUP_CLK_32K_RC);//开发板基于32K晶体，RTC需要高精度RTC
	while(!BACKUP_IsOscClkToggle());	//wait backup clk ready.
	SystemPowerKeyInit(CFG_POWER_KEY_MODE, CFG_POWER_KEY_SWITCH_TIME);
	PowerKeyModeGet();
}
#endif

/*************************************************
* POWER KEY处理函数
*
*  
***************************************************/
#if CFG_POWER_KEY_EN
void PowerKeyProcess(void)
{
#if	CFG_POWER_KEY_MODE == POWERKEY_MODE_PUSH_BUTTON
	if(SystemPowerKeyDetect())
	{
		//SystemPowerDown();
		uint32_t msg;
		msg = FUNC_ID_POWER_KEY;
		SendMessage(&msg,NULL);
	}
#endif
}
#endif

/*************************************************
* KEY总初始化函数
*
*  
***************************************************/
void KeyInit(void)
{
	//sadc init
	Clock_SarADCClkDivSet(7);
	ADC_Enable();
	ADC_ClockDivSet(CLK_DIV_8);
	ADC_VrefSet(ADC_VREF_VDDA);
	ADC_ModeSet(ADC_CON_SINGLE);
	ADC_Calibration();//上电校准一次即可
	
	#if CFG_ADC_KEY_EN
	AdcKeyInit();
	#endif
	#if CFG_GPIO_KEY_EN
	GpioKeyInit();
	#endif
	#if CFG_IR_KEY_EN
	IrKeyInit();
	#endif
	#if CFG_CODE_KEY_EN
	CodeKeyInit();
	#endif
	#if CFG_ADC_LEVEL_KEY_EN
	ADCLevelsKeyInit();
	#endif
    #if CFG_SOFT_POWER_KEY_EN	
	SoftPowerInit();
	#endif
	#if CFG_POWER_KEY_EN
	PowerKeyInit();
	#endif
}

/*************************************************
* KEY处理主函数
*
*  
***************************************************/
void KeyProcess(void)
{
    uint32_t KeyValue;

	uint8_t KeyPrg[4];

    #if CFG_ADC_KEY_EN
    AdcKeyProcess();
    #endif
	#if CFG_GPIO_KEY_EN
    GpioKeyProcess();
    #endif	
	#if CFG_IR_KEY_EN
    IrKeyProcess();
    #endif
    #if CFG_CODE_KEY_EN
    CodeKeyProcess();
    #endif
	#if CFG_UART_KEY_EN
    UartKeyProcess();
	#endif
    #if CFG_POWER_KEY_EN
    PowerKeyProcess();
    #endif
    #if CFG_ADC_LEVEL_KEY_EN
    AdcLevelKeyProcess();
    #endif

	GetMessage(&KeyValue,&KeyPrg[0],0);
    #if CFG_FUNC_BREAKPOINT_EN
	BreakPointSave(KeyValue,500);
	#endif
	
    if(KeyValue != NO_MSG)
    {
        uint16_t KeyId    = KeyValue & 0xFFFF;

        //DBG("[KEY]:KeyID= (%d, %d)\n", KeyId, KeyParam);
	    KeyAppProcess(KeyId, &KeyPrg[0]);
		
    }
}
