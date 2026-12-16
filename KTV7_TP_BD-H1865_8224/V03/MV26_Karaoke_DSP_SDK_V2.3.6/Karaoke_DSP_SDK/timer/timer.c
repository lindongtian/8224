/**
 **************************************************************************************
 * @file   
 * @brief   
 * 
 * @author  
 * @version 
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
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
#include "chip_info.h"
#include "otg_device_stor.h"
#include "otg_device_standard_request.h"
#include "hw_interface.h"
#include "power_management.h"
#include "sys.h"
#include "timer.h"
#include "otg_detect.h"
#include "led_display.h"
#if CFG_CODE_KEY_EN
#include "code_key.h"
#endif
#include "backup_interface.h"
void SpdifSampleRateCheckBySW(void);
#if CFG_HDMI_IN_EN
#include "hdmi_in_api.h"
#endif

#if CFG_USB_HW_MICRO_ADJUST
extern uint32_t gSysTick_1;
#endif
/**
 **************************************************************************************
 * 1MS 定时中断函数
 *
 * 
 * 
 **************************************************************************************
 */
__attribute__((section(".driver.isr"))) void Timer2Interrupt(void)
{
#if CFG_USB_EN	
	if(!gCtrlVars.usb_timecounter)
	{
	   
	    #if CFG_UPGRADE_UDISK_EN
		OTG_PortLinkCheck();
		OTG_PortDeviceIsLink();
        if(OTG_PortHostIsLink())
    	{
    		extern void start_up_grate(void );
			start_up_grate();
    	}
		#endif
        #if CFG_USB_HW_MICRO_ADJUST
	    gSysTick_1++;
        #endif
	}
#endif	

	LedSegDisplay();

    #if CFG_SPDIF_IN_EN
	SpdifSampleRateCheckBySW();
    #endif

	#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
    I2sInSampleRateCheckBySW();
	#endif
	
    #if CFG_CODE_KEY_EN
    #if !CFG_INT_MODE_EN
	CodingKeyCheckInTimer();
	#endif	
	#endif
	
#if	CFG_POWER_KEY_EN
#if	((CFG_POWER_KEY_MODE == POWERKEY_MODE_SLIDE_SWITCH_LPD) || (POWERKEY_MODE == POWERKEY_MODE_SLIDE_SWITCH_HPD))
	{
		static uint32_t CntTimer = 500;
		if(SystemPowerKeyDetect())
		{
			CntTimer--;
			if(CntTimer == 0)
			{
				SystemPowerDown();
			}
		}
		else
		{
			CntTimer = 500;
		}
	}
#endif
#endif
	
	Timer_InterruptFlagClear(TIMER2, UPDATE_INTERRUPT_SRC);
}
/**
 **************************************************************************************
 * 
 *
 * 
 * 
 **************************************************************************************
 */
void Timer2Init(void)
{

	DBG("Timer 2 init\n");

	Timer_ClockSel(TIMER2,0);
	
	Timer_Config(TIMER2,1000,0);////1ms
		
	Timer_InterruptFlagClear(TIMER2, UPDATE_INTERRUPT_SRC);
	
	NVIC_EnableIRQ(Timer2_IRQn);
	
	Timer_Start(TIMER2);

}
	
	

