/**
 *************************************************************************************
 * @file	adc_sample.c
 * @author	llh
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 optimization adc sample
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */


#include <stdint.h>
#include <string.h>
#include <nds32_intrinsic.h>
#include "remap.h"
#include "spi_flash.h"
#include "gpio.h"
#include "uarts.h"
#include "irqn.h"
#include "uarts_interface.h"
#include "timeout.h"
#include "debug.h"
#include "watchdog.h"
#include "config.h"
#include "clk.h"
#include "audio_adc.h"
#include "dac.h"
#include "adc.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "adc_interface.h"
#include "dac_interface.h"
#include "key_process.h"
#include "audio_effect.h"
#include "chip_info.h"
#include "otg_device_stor.h"
#include "otg_device_standard_request.h"
#include "power_management.h"
#include "audio_effect_interface.h"
#include "key_comm.h"
#include "hw_interface.h"
#include "misc.h"

/*
****************************************************************
* 全部ADC通道初始化列表
*
*
****************************************************************
*/
const uint32_t ADC_CHANNEL_Init_Tab[16*2]=
{
	0x00,0x00,/**channel VIN*/

	0x00,0x00,/**channel VDDA*/

	0x00,0x00,/**channel 1.2V*/

	GPIO_A_ANA_EN, GPIO_INDEX17,/**channel 0*/

	GPIO_A_ANA_EN, GPIO_INDEX18,/**channel 1*/

	GPIO_A_ANA_EN, GPIO_INDEX23,/**channel 2*/

	GPIO_A_ANA_EN, GPIO_INDEX24,/**channel 3*/

	GPIO_A_ANA_EN, GPIO_INDEX25,/**channel 4*/

	GPIO_A_ANA_EN, GPIO_INDEX26,/**channel 5*/

	GPIO_A_ANA_EN, GPIO_INDEX27,/**channel 6*/

	GPIO_A_ANA_EN, GPIO_INDEX28,/**channel 7*/

	GPIO_A_ANA_EN, GPIO_INDEX29,/**channel 8*/

	GPIO_A_ANA_EN, GPIO_INDEX30,/**channel 9*/

	GPIO_A_ANA_EN, GPIO_INDEX31,/**channel 10*/

    //注意:若选用8264系列芯片，输入通路选择MIC1,MIC2,则B6,B7无法作为ADC来使用!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	GPIO_B_ANA_EN, GPIO_INDEX6,	/**channel 12*/

	GPIO_B_ANA_EN, GPIO_INDEX7,	/**channel 13*/
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
};
	
/*
****************************************************************
*  ADC通道选择列表
*
*
****************************************************************
*/
const uint32_t ADC_CHANNEL_Select_Tab[16]=
{
	ADC_VIN,/**channel VIN*/
	ADC_VDDA,/**channel VDDA*/
	ADC_VDD1V2,/**channel VDD1.2V*/
	ADC0_GPIOA17,/**channel 0*/
	ADC1_GPIOA18,/**channel 1*/
	ADC2_GPIOA23,/**channel 2*/
	ADC3_GPIOA24,/**channel 3*/
	ADC4_GPIOA25,/**channel 4*/
	ADC5_GPIOA26,/**channel 5*/
	ADC6_GPIOA27,/**channel 6*/
	ADC7_GPIOA28,/**channel 7*/
	ADC8_GPIOA29,/**channel 8*/
	ADC9_GPIOA30,/**channel 9*/
	ADC10_GPIOA31,/**channel 10*/
	//注意:若选用8264系列芯片，输入通路选择MIC1,MIC2,则B6,B7无法作为ADC来使用!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	ADC12_GPIOB6,/**channel 12*/
	ADC13_GPIOB7,/**channel 13*/
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
};

/*
****************************************************************
* 获取对应ADC通道的ADC采样值
*
*
****************************************************************
*/
uint16_t GetAdcVal(uint32_t adc_ch)
{
    uint16_t Val = 0x00;
	
	if(adc_ch == ADC_VIN)	         /**channel VIN*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_VIN);
	}
	else if(adc_ch == ADC_VDDA)	     /**channel VDDA*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_VDDA);
	}
	else if(adc_ch == ADC_VDD1V2)	 /**channel 1.2V*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_VDD1V2);
	}	
	else if(adc_ch == ADC0_GPIOA17)	 /**channel 0*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA17);
	}
	else if(adc_ch == ADC1_GPIOA18)  /**channel 1*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA18);
	}
	else if(adc_ch == ADC2_GPIOA23)  /**channel 2*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA23);
	}
	else if(adc_ch == ADC3_GPIOA24)  /**channel 3*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA24);
	}
	else if(adc_ch == ADC4_GPIOA25)  /**channel 4*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA25);
	}
	else if(adc_ch == ADC5_GPIOA26)  /**channel 5*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA26);
	}
	else if(adc_ch == ADC6_GPIOA27)  /**channel 6*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA27);
	}
	else if(adc_ch == ADC7_GPIOA28)  /**channel 7*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA28);
	}
	else if(adc_ch == ADC8_GPIOA29)  /**channel 8*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA29);
	}
	else if(adc_ch == ADC9_GPIOA30)  /**channel 9*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA30);
	}
	else if(adc_ch == ADC10_GPIOA31) /**channel 10*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOA31);
	}
	//注意:若选用8264系列芯片，输入通路选择MIC1,MIC2,则B6,B7无法作为ADC来使用!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	else if(adc_ch == ADC12_GPIOB6)  /**channel 12*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOB6);
	}
	else if(adc_ch == ADC13_GPIOB7)  /**channel 13*/
	{
		Val = ADC_SingleModeDataGet(ADC_CHANNEL_GPIOB7);
	}
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	else
	{
		Val = 0x00;
	}
	return Val;

}

/*
****************************************************************
* ADC通道选择
*
*
****************************************************************
*/
bool AdcChannelSel(uint32_t adc_ch)
{
	if(adc_ch == ADC_VIN)	 /**channel VIN*/
	{
		DBG("ADC Channel = ADC_VIN\n");
	}
	else if(adc_ch == ADC_VDDA)	 /**channel VDDA*/
	{
		DBG("ADC Channel = ADC_VDDA\n");
	}
	else if(adc_ch == ADC_VDD1V2)	 /**channel 1.2V*/
	{
		//GPIO_RegOneBitSet(ADC_VDD1V2, GPIO_INDEX17);
		DBG("ADC Channel = ADC_VDD1V2\n");
	}	  
	else if(adc_ch == ADC0_GPIOA17)	/**channel 0*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX17);
		DBG("ADC Channel = ADC0_GPIOA17\n");
	}
	else if(adc_ch == ADC1_GPIOA18)	/**channel 1*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX18);
		DBG("ADC Channel = ADC1_GPIOA18\n");
	}
	else if(adc_ch == ADC2_GPIOA23)	/**channel 2*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX23);
		DBG("ADC Channel = ADC2_GPIOA23\n");
	}
	else if(adc_ch == ADC3_GPIOA24)	/**channel 3*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX24);
		DBG("ADC Channel = ADC3_GPIOA24\n");
	}
	else if(adc_ch == ADC4_GPIOA25)	/**channel 4*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX25);
		DBG("ADC Channel = ADC4_GPIOA25\n");
	}
	else if(adc_ch == ADC5_GPIOA26)	/**channel 5*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX26);
		DBG("ADC Channel = ADC5_GPIOA26\n");
	}
	else if(adc_ch == ADC6_GPIOA27)	/**channel 6*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX27);
		DBG("ADC Channel = ADC6_GPIOA27\n");
	}
	else if(adc_ch == ADC7_GPIOA28)	/**channel 7*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX28);
		DBG("ADC Channel = ADC7_GPIOA28\n");
	}
	else if(adc_ch == ADC8_GPIOA29)	/**channel 8*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX29);
		DBG("ADC Channel = ADC8_GPIOA29\n");
	}
	else if(adc_ch == ADC9_GPIOA30)	/**channel 9*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX30);
		DBG("ADC Channel = ADC9_GPIOA30\n");
	}
	else if(adc_ch == ADC10_GPIOA31)	/**channel 10*/
	{
		GPIO_RegOneBitSet(GPIO_A_ANA_EN, GPIO_INDEX31);
		DBG("ADC Channel = ADC10_GPIOA31\n");
	}
	//注意:若选用8264系列芯片，输入通路选择MIC1,MIC2,则B6,B7无法作为ADC来使用!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	else if(adc_ch == ADC12_GPIOB6)	/**channel 12*/
	{
		GPIO_RegOneBitSet(GPIO_B_ANA_EN, GPIO_INDEX6);
		DBG("ADC Channel = ADC12_GPIOB6\n");
	}
	else if(adc_ch == ADC13_GPIOB7)		/**channel 13*/
	{
		GPIO_RegOneBitSet(GPIO_B_ANA_EN, GPIO_INDEX7);
		DBG("ADC Channel = ADC13_GPIOB7\n");
	}
	//!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	else
	{
		DBG("ADC Channel select fail\n");
		return FALSE;
	}
	return TRUE;
}

