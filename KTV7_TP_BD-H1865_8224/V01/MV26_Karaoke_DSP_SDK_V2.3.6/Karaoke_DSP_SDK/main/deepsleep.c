//#include "app_config.h"
#include "user_config.h"
#include "powercontroller.h"
#include "deepsleep.h"
#include "gpio.h"
#include "timeout.h"
#include "audio_adc.h"
#include "dac.h"
#include "clk.h"
#include "chip_info.h"
#include "otg_device_hcd.h"
#include "rtc.h"
#include "irqn.h"
#include "debug.h"
#include "adc_key.h"
#include "hdmi_in_api.h"
#include "sys.h"
#include "sadc_interface.h"
#include "watchdog.h"
#include "delay.h"   
#include "hw_interface.h"
#include "spi_flash.h" 
#include "misc.h"

#if	CFG_DEEPSLEEP_EN
/*重要：*/
/*SystermDeepSleepConfig特别是SleepAgainConfig的IO上下拉电平配置以实际电路为准*/
/*deepsleep关闭codeflash，需要将.deepsleep_section代码段设置在ram sag文件中修改，否则唤醒崩溃*/

extern CECInfo  		*gCECCt;

inline void GIE_ENABLE(void);
inline void SystemOscConfig(void);
inline void SleepMainAppTask(void);
void SleepAgainConfig(void);

void WakeupMain(void);

inline void SleepMain(void);
//inline void LogUartConfig(void);

#define CHECK_SCAN_TIME				1000		//醒来确认有效唤醒源 扫描限时ms。
#define     IR_KEY_POWER               (0xED127F80)


static uint32_t sources;
#if defined(CFG_PARA_WAKEUP_SOURCE_RTC) && defined(CFG_PARA_WAKEUP_TIME_RTC)
uint32_t SleepAlarm;//延时唤醒设置的rtc计数值（秒）
#endif

#define 	ADCKEYWAKEUP		0//Adc按键唤醒键值

__attribute__((section(".driver.isr")))void WakeupInterrupt(void)
{
	if(Power_WakeupSourceGet() != WAKEUP_SOURCE_NONE)
	{
		sources |= Power_WakeupSourceGet();
		Power_WakeupSourceClear();
	}
}


void SystermGPIOWakeupConfig(uint32_t source,uint32_t gpio,uint8_t edge)
{
	if(gpio < 32)
	{
		GPIO_RegOneBitSet(GPIO_A_IE,   (1 << gpio));
		GPIO_RegOneBitClear(GPIO_A_OE, (1 << gpio));
		if( edge == WAKEUP_GPIONEGE )
		{
			GPIO_RegOneBitSet(GPIO_A_PU, (1 << gpio));//因为芯片的GPIO有内部上下拉电阻,选择下降沿触发时要将指定的GPIO唤醒管脚配置为上拉
			GPIO_RegOneBitClear(GPIO_A_PD, (1 << gpio));
		}
		else
		{
			GPIO_RegOneBitClear(GPIO_A_PU, (1 << gpio));//因为芯片的GPIO有内部上下拉电阻，所以选择上升沿触发时要将指定的GPIO唤醒管脚配置为下拉
			GPIO_RegOneBitSet(GPIO_A_PD, (1 << gpio));
		}
	}
	else if(gpio < 41)
	{
		GPIO_RegOneBitSet(GPIO_B_IE,   (1 << (gpio - 32)));
		GPIO_RegOneBitClear(GPIO_B_OE, (1 << (gpio - 32)));
		if( edge == WAKEUP_GPIONEGE )
		{
			GPIO_RegOneBitSet(GPIO_B_PU, (1 << (gpio - 32)));//因为芯片的GPIO有内部上下拉电阻,选择下降沿触发时要将指定的GPIO唤醒管脚配置为上拉
			GPIO_RegOneBitClear(GPIO_B_PD, (1 << (gpio - 32)));
		}
		else
		{
			GPIO_RegOneBitClear(GPIO_B_PU, (1 << (gpio - 32)));//因为芯片的GPIO有内部上下拉电阻，所以选择上升沿触发时要将指定的GPIO唤醒管脚配置为下拉
			GPIO_RegOneBitSet(GPIO_B_PD, (1 << (gpio - 32)));
		}
	}

	Power_WakeupSourceClear();
	Power_WakeupSourceSet(source, gpio, edge);
	Power_WakeupEnable(source);

	NVIC_EnableIRQ(Wakeup_IRQn);
	NVIC_SetPriority(Wakeup_IRQn, 0);
	GIE_ENABLE();
}

//RTC延时睡眠唤醒
#if defined(CFG_PARA_WAKEUP_SOURCE_RTC)
//RTC唤醒 并不会进入RTC中断
void SystermRTCWakeupConfig(void)
{
	Power_WakeupSourceClear();
	Power_WakeupSourceSet(WAKEUP_SOURCE6_RTC, 0, 0);
	Power_WakeupEnable(WAKEUP_SOURCE6_RTC);
	
	RTC_WakeupEnable();
	NVIC_EnableIRQ(Wakeup_IRQn);
	NVIC_SetPriority(Wakeup_IRQn, 0);
	GIE_ENABLE();
}
#endif //CFG_PARA_WAKEUP_RTC

inline void SleepMainAppTask(void)
{
	//AudioCoreSourceDisable(0);
//	OTG_PortSetDetectMode(0,0);//禁用usb/device 扫描驱动

	NVIC_DisableIRQ(Timer2_IRQn);
	WDG_Disable();
//	OTG_PowerDown(); //usb device 声卡 等 禁止。
	OTG_DeepSleepBackup();
	ADC_Disable();//按键扫描
	AudioADC_PowerDown();
	AudioADC_VcomConfig(2);//注意，VCOM会和DAC配置重叠。参数2，PowerDown VCOM

	SPDIF_AnalogModuleDisable();//spdif,HDMI

	AudioDAC_PowerDown(DAC0);
	AudioDAC_PowerDown(DAC1);
}

void SystermDeepSleepConfig(void)
{//根据实际应用配置 调整
	
	//SleepMainAppTask();
	WDG_Disable();
	GPIO_DeepSleepModeConfig();//GPIOA17~A22 ,flash接口相关，用户可自行选择关闭

	//关闭GPIOA0~A16、A23~A31、B0~B8的复用功能，用户可自行选择关闭
	GPIO_PortAModeSet(GPIOA0, 0x0000);
	GPIO_PortAModeSet(GPIOA1, 0x0000);
	GPIO_PortAModeSet(GPIOA2, 0x0000);
	GPIO_PortAModeSet(GPIOA3, 0x0000);
	GPIO_PortAModeSet(GPIOA4, 0x0000);
	GPIO_PortAModeSet(GPIOA5, 0x0000);
	GPIO_PortAModeSet(GPIOA6, 0x0000);
	GPIO_PortAModeSet(GPIOA7, 0x0000);
	GPIO_PortAModeSet(GPIOA8, 0x0000);
	GPIO_PortAModeSet(GPIOA9, 0x0000);
	GPIO_PortAModeSet(GPIOA10, 0x0000);
	GPIO_PortAModeSet(GPIOA11, 0x0000);
	GPIO_PortAModeSet(GPIOA12, 0x0000);
	GPIO_PortAModeSet(GPIOA13, 0x0000);//A13、A14一般复用为UART0
	GPIO_PortAModeSet(GPIOA14, 0x0000);
	GPIO_PortAModeSet(GPIOA15, 0x0000);
	GPIO_PortAModeSet(GPIOA16, 0x0000);

	GPIO_PortAModeSet(GPIOA23, 0x0000);//A23、A24一般复用为PWC口
#if (CFG_PARA_WAKEUP_GPIO_IR != WAKEUP_GPIOA24)
	GPIO_PortAModeSet(GPIOA24, 0x0000);
#endif
	GPIO_PortAModeSet(GPIOA25, 0x0000);
	GPIO_PortAModeSet(GPIOA26, 0x0000);
#if (CFG_PARA_WAKEUP_GPIO_CEC != WAKEUP_GPIOA27)
	GPIO_PortAModeSet(GPIOA27, 0x0000);
#endif
	GPIO_PortAModeSet(GPIOA28, 0x0000);
	GPIO_PortAModeSet(GPIOA29, 0x0000);
	GPIO_PortAModeSet(GPIOA30, 0x0000);
	GPIO_PortAModeSet(GPIOA31, 0x0000);

//	GPIO_PortBModeSet(GPIOB0, 0x000);//B0、B1一般复用为SW下载调试口
//	GPIO_PortBModeSet(GPIOB1, 0x000);
	GPIO_PortBModeSet(GPIOB2, 0x000);//B2、B3一般复用为USB
	GPIO_PortBModeSet(GPIOB3, 0x000);
#if !defined(CFG_RES_RTC_EN)
	GPIO_PortBModeSet(GPIOB4, 0x000);
	GPIO_PortBModeSet(GPIOB5, 0x000);
#endif
	GPIO_PortBModeSet(GPIOB6, 0x000);//B6、B7一般复用为UART1
	GPIO_PortBModeSet(GPIOB7, 0x000);
	GPIO_PortBModeSet(GPIOB8, 0x000);

	SleepAgainConfig();//配置相同

	SleepMain();
#ifdef CFG_PARA_WAKEUP_SOURCE_CEC
	//if(gCECCt == NULL)
	{
	    HDMI_CEC_DeInit();
		HDMI_CEC_Init();
	}
//	WaitMs(10);
	while(!HDMI_CEC_IsReadytoDeepSleep(10));//拉低10ms，保障后续18ms没有通信和中断响应。
#endif
#ifdef CFG_PARA_WAKEUP_SOURCE_RTC
//	RTC_ClockSrcSel(RC_32K,32768);
	RTC_IntDisable();
	RTC_IntFlagClear();
	RTC_WakeupDisable();
#if defined(CFG_PARA_WAKEUP_TIME_RTC)
	SleepAlarm = CFG_PARA_WAKEUP_TIME_RTC + RTC_SecGet();
	RTC_SecAlarmSet(SleepAlarm);
#endif//defined(CFG_PARA_WAKEUP_TIME_RTC)
#endif //CFG_PARA_WAKEUP_SOURCE_RTC

#ifdef CFG_PARA_WAKEUP_SOURCE_IR
	IRNecKeyReset();
#endif
	Clock_LOSCDisable();
}

//启用多个唤醒源时，source通道配置灵活，但不可重复。
void WakeupSourceSet(void)
{
#ifdef CFG_PARA_WAKEUP_SOURCE_RTC
	SystermRTCWakeupConfig();
#endif	
#if defined(CFG_PARA_WAKEUP_GPIO_ADCKEY) //&& defined(CFG_PARA_WAKEUP_SOURCE_ADCKEY)
	SystermGPIOWakeupConfig(CFG_PARA_WAKEUP_SOURCE_ADCKEY, CFG_PARA_WAKEUP_GPIO_ADCKEY, WAKEUP_GPIONEGE);
#endif
#if defined(CFG_PARA_WAKEUP_GPIO_IR) //&& defined(CFG_PARA_WAKEUP_SOURCE_IR) 
	SystermGPIOWakeupConfig(CFG_PARA_WAKEUP_SOURCE_IR, CFG_PARA_WAKEUP_GPIO_IR, WAKEUP_GPIONEGE);
#endif	
#if defined(CFG_PARA_WAKEUP_GPIO_CEC) //&& defined(CFG_PARA_WAKEUP_SOURCE_CEC)
	SystermGPIOWakeupConfig(CFG_PARA_WAKEUP_SOURCE_CEC, CFG_PARA_WAKEUP_GPIO_CEC, WAKEUP_GPIONEGE);
#endif	
}

void DeepSleeping(void)
{
	uint32_t GpioAPU_Back,GpioAPD_Back,GpioBPU_Back,GpioBPD_Back;
	GpioAPU_Back = GPIO_RegGet(GPIO_A_PU);
	GpioAPD_Back = GPIO_RegGet(GPIO_A_PD);
	GpioBPU_Back = GPIO_RegGet(GPIO_B_PU);
	GpioBPD_Back = GPIO_RegGet(GPIO_B_PD);
	SystermDeepSleepConfig();
	WakeupSourceSet();
	Power_GotoDeepsleep();
	while(!SystermWackupSourceCheck())
	{
		SleepAgainConfig();
		Power_WakeupDisable(0xff);
		WakeupSourceSet();
		Power_GotoDeepsleep();
	}
#if 1//系统强制复位处理
    Reset_McuSystem();
#else//断点恢复处理
#ifdef CFG_PARA_WAKEUP_SOURCE_CEC
	HDMI_CEC_DeInit();
#endif
	//GPIO恢复上下拉
	GPIO_RegSet(GPIO_A_PU, GpioAPU_Back);
	GPIO_RegSet(GPIO_A_PD, GpioAPD_Back);
	GPIO_RegSet(GPIO_B_PU, GpioBPU_Back);
	GPIO_RegSet(GPIO_B_PD, GpioBPD_Back);
	WDG_Feed();
	WakeupMain();
	SysTickInit();
	WDG_Feed();
#endif
}

#include "ir_nec_key.h"
bool SystermWackupSourceCheck(void)
{
#if defined(CFG_PARA_WAKEUP_SOURCE_IR) || defined(CFG_PARA_WAKEUP_SOURCE_ADCKEY)
	uint32_t Val;
#endif
	TIMER WaitScan;
	WDG_Feed();
	Power_WakeupDisable(0xff);
#if defined(CFG_PARA_WAKEUP_SOURCE_ADCKEY)
	SarADC_Init();
	AdcKeyInit();
#endif
	//AP82系列开发板启用串口
    DebugUartInit();
	DBG("Scan:%x\n", (int)sources);

#ifdef CFG_PARA_WAKEUP_SOURCE_RTC
	if(sources & CFG_PARA_WAKEUP_SOURCE_RTC)
	{
		sources = 0;//唤醒源清零
		return TRUE;
	}
#if defined(CFG_PARA_WAKEUP_TIME_RTC)
	else if(SleepAlarm)//避免RTC唤醒事件错失
	{
		uint32_t NowTime;
		__udelay(32);//因为RTC基于32KHz时钟，所以要等待一个Cycle
		NowTime = RTC_SecGet();
		if(NowTime + 2 + CHECK_SCAN_TIME / 1000 > SleepAlarm)//如果存在多个唤醒源，rtc可以提前唤醒()，以避免丢失
		{
			sources = 0;//唤醒源清零
			return TRUE;
		}
	}
#endif //CFG_PARA_WAKEUP_TIME_RTC
#endif//CFG_PARA_WAKEUP_SOURCE_RTC
#if defined(CFG_PARA_WAKEUP_SOURCE_CEC)
	bool CecRest = FALSE;//cec状态不处于非通信状态(缺省18ms)。以免影响后续解析和唤醒。
#endif
	SysTickInit();
	TimeOutSet(&WaitScan, CHECK_SCAN_TIME);
	while(!IsTimeOut(&WaitScan)
#if defined(CFG_PARA_WAKEUP_SOURCE_CEC)
			|| !CecRest
#endif
		)
	{
#ifdef CFG_PARA_WAKEUP_SOURCE_IR
		if(sources & CFG_PARA_WAKEUP_SOURCE_IR)
	{
		Val = GetIRNecKeyIndex();
		if(Val != 0)
		{
				sources = 0;
				DBG("K:%x ", Val);
			if(Val == IR_KEY_POWER)
			{
				return TRUE;
			}
			else
			{
				SysTickDeInit();
				return FALSE;
			}
		}
	}
#endif
#ifdef CFG_PARA_WAKEUP_SOURCE_ADCKEY
		if(sources & CFG_PARA_WAKEUP_SOURCE_ADCKEY)
		{
			Val = AdcKeyGetIndexForWakeUp();
			if(Val == ADCKEYWAKEUP)
			{
				DBG("Sleep:ADCKey %x\n", (unsigned int)Val);
				sources = 0;
				return TRUE;
			}
		}
#endif
#ifdef CFG_PARA_WAKEUP_SOURCE_CEC
		HDMI_CEC_Scan();
		if(gCECCt->hdmi_poweron_flag)
		{
			DBG("CEC PowerOn\n");
			return TRUE;
		}
		if(IsTimeOut(&WaitScan))//超时之后等待下拉电平，同时保持scan。
		{
			CecRest = HDMI_CEC_IsReadytoDeepSleep(6);
		}
#endif

	}
	sources = 0;
	SysTickDeInit();
	return FALSE;
}


void SleepAgainConfig(void)
{
	GPIO_RegSet(GPIO_A_IE,0x00000000);
	GPIO_RegSet(GPIO_A_OE,0x00000000);
	GPIO_RegSet(GPIO_A_DS,0x00000000);
	GPIO_RegSet(GPIO_A_PD,0xffbfffff
#if defined(CFG_PARA_WAKEUP_GPIO_CEC)//cec端口不做上下拉配置，需要cec状态保障。
			& ~ BIT(CFG_PARA_WAKEUP_GPIO_CEC)
#endif
			);//缺省A6电路有下拉电阻
	GPIO_RegSet(GPIO_A_PU,0x00400000);//此时的flash的CS必须拉高
	GPIO_RegSet(GPIO_A_ANA_EN,0x00000000);
	GPIO_RegSet(GPIO_A_PULLDOWN,0x00000000);
	
	GPIO_RegSet(GPIO_B_IE,0x000);
	GPIO_RegSet(GPIO_B_OE,0x000);
	GPIO_RegSet(GPIO_B_DS,0x000);
#if !defined(CFG_RES_RTC_EN)
	GPIO_RegSet(GPIO_B_PD,0x1cc);//B2、B3下拉，B4,B5高阻
#else
	GPIO_RegSet(GPIO_B_PD,(GPIO_RegGet(GPIO_B_PD) & 0x30) | 0x1cc);//B2、B3下拉，B4、B5保持设置
#endif
	GPIO_RegSet(GPIO_B_PU,0x003);//B0、B1上拉
	GPIO_RegSet(GPIO_B_ANA_EN,0x000);
	GPIO_RegSet(GPIO_B_PULLDOWN,0x000);
}

inline void SleepMain(void)
{
	SpiFlashInit(80000000, MODE_1BIT, 0, 1);//rc时钟 不支持flash 4bit，系统恢复时重配。
	Clock_DeepSleepSysClkSelect(RC_CLK_MODE);
	Clock_UARTClkSelect(RC_CLK_MODE); //scan不打印时 可屏蔽
	Clock_PllClose();
#if !defined(CFG_RES_RTC_EN)
	Clock_HOSCDisable();
#endif
	Power_DeepSleepLDO12Config(TRUE);//配置LDO的电压需要调用此函数
}

//与main初始化配置保持一致性
void WakeupMain(void)
{
	Chip_Init(1);

	WDG_Enable(WDG_STEP_4S);

	SystemOscConfig();

	Clock_Module1Enable(ALL_MODULE1_CLK_SWITCH);
	Clock_Module2Enable(ALL_MODULE2_CLK_SWITCH);
//	Clock_Module1Enable(PLL_CLK1_EN |PLL_CLK2_EN |PLL_CLK3_EN | PLL_CLK4_EN | PLL_CLK5_EN | UART1_CLK_EN|EFUSE_CLK_EN |FLASH_CONTROL_CLK_EN);
//	Clock_Module2Enable(TIMER1_CLK_EN |TIMER2_CLK_EN | TIMER3_CLK_EN);
	Clock_SysClkSelect(PLL_CLK_MODE);

	Clock_DeepSleepSysClkSelect(PLL_CLK_MODE);
	SpiFlashInit(80000000, MODE_4BIT, 0, 1);

	Clock_UARTClkSelect(PLL_CLK_MODE);
	Clock_Pll5ClkDivSet(8);
	//B0B1为SW调式端口，在调试阶段若系统进入了低功耗模式时关闭了GPIO复用模式，请在此处开启
	GPIO_PortBModeSet(GPIOB0, 0x3); //B0 sw_clk(i) 
	GPIO_PortBModeSet(GPIOB1, 0x4); //B1 sw_d(io)

	DebugUartInit();

	DBG("Main:wakeup\n");
}
#endif//CFG_DEEPSLEEP_EN