/*
 **************************************************************************************
 * @file    misc.c
 * @brief    
 * 
 * @author  
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#include <stdint.h>
#include <string.h>
#include <nds32_intrinsic.h>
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
#include "adc.h"
#include "delay.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "adc_interface.h"
#include "dac_interface.h"
#include "key_process.h"
#include "audio_effect.h"
#include "chip_info.h"
#include "audio_adc.h"
#include "audio_effect_interface.h"
#include "hw_interface.h"
#include "misc.h"
/*
****************************************************************
* 可在此增加其它各类显示屏，LED，LCD
* 1ms调用一次，中断执行时间要求很小，否则影响音效算法
*
****************************************************************
*/
void LedSegDisplay(void)
{
	   static uint8_t dly=0;
	   
	   dly++;
	   dly &= 0x01;
	   if(dly==0) return;
	   //----TODO Display------------------------//	
}