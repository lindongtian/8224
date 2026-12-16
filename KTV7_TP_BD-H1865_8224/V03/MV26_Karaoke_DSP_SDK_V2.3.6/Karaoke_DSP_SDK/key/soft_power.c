#include <stdint.h>
#include "gpio.h"
#include "irqn.h"
#include "config.h"
#include "code_key.h"
#include "key_process.h"
#include "timeout.h"
#include "hw_interface.h"
#include "watchdog.h"
#include "key_comm.h"
#include "gpio_key.h"
#include "user_config.h"
#if CFG_SOFT_POWER_KEY_EN
#include "adc_key.h"

/*************************************************
* 外部软开关电路功能初始化配置函数
*
* 注：此功能需要打开CFG_GPIO_KEY_EN；    
***************************************************/
void SoftPowerInit(void)
{
	MUTE_ON();
	POWER_OFF(); 
	#if CFG_LED_EN
	POWER_LED_OFF(); 
	#endif
}

/*************************************************
* 外部软开关电路功能处理函数
*
* 注：1.此功能需要打开CFG_GPIO_KEY_EN； 
      2.此函数在系统初始化时调用
***************************************************/
void WaitSoftKey(void)
{
	uint32_t KeyValue;

	while(1)
	{
#if CFG_WATCH_DOG_EN
		WDG_Feed();
#endif

#if CFG_GPIO_KEY_EN
		GpioKeyProcess();
#endif	
#if CFG_ADC_KEY_EN
        //AdcKeyProcess();
#endif
		GetMessage(&KeyValue,0,0);

		KeyValue &= 0xFFFF;

		if(KeyValue == FUNC_ID_POWER_KEY)
		{
			POWER_ON();
			#if CFG_LED_EN
			POWER_LED_ON(); 
			#endif
			DBG("power ON\n");
			break;
		}
	}
}
#endif



