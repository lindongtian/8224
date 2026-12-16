///////////////////////////////////////////////////////////////////////////////
//               Mountain View Silicon Tech. Inc.
//  Copyright 2012, Mountain View Silicon Tech. Inc., Shanghai, China
//                       All rights reserved.
//  Filename: power_management.c
//  maintainer: lujiangang
///////////////////////////////////////////////////////////////////////////////

#include "type.h"
#include "timeout.h"
#include "user_config.h"
#include "adc.h"
#include "clk.h"
#include "gpio.h"
#include "watchdog.h"
#include "debug.h"
#include "delay.h"
#include "power_management.h"
#include "key_comm.h"
#include "key_process.h"
#include "hw_interface.h"
#include "misc.h"
//主要用于电压状态显示的变量
TIMER BlinkTimer;
TIMER BatteryTimer;

//用于电压检测的变量
TIMER PowerMonitorTimer;
uint32_t LdoinSampleSum = 0; 
uint16_t  LdoinSampleCnt = 0;
uint32_t BatteryLevel = BatterFull;
PWR_MNT_DISP PwrMntDisp;
uint32_t LdoinLevelAverage = 0;		//当前LDOIN电压平均值
uint32_t LdoinLevelAverageBak = 0;		//当前LDOIN电压平均值
/*
****************************************************************
*
*  硬件检测PC 或充电器连接状态
*1.使能内部下拉。无PC或充电器连接时，检测口为低电平，有时检测口为高电平
****************************************************************
*/
bool IsCharge(void)
{
#if CFG_CHARGER_DETECT_EN
	static uint8_t ChargeCnt = 0;
    //设为输入，无上下拉//
	GPIO_RegOneBitClear(CHARGE_DETECT_OE, CHARGE_DETECT_PIN);
	GPIO_RegOneBitSet(CHARGE_DETECT_IE, CHARGE_DETECT_PIN);
	GPIO_RegOneBitClear(CHARGE_DETECT_PU, CHARGE_DETECT_PIN);
	GPIO_RegOneBitClear(CHARGE_DETECT_PD, CHARGE_DETECT_PIN);

	WaitUs(2);
	
	if( GPIO_RegOneBitGet(CHARGE_DETECT_IN,CHARGE_DETECT_PIN)  )
	{
		if(ChargeCnt < 10)
		{
			ChargeCnt++;

			return FALSE;
		}
		else if(ChargeCnt == 10)
		{
		    return TRUE;
		}
		else
		{
			ChargeCnt = 0;
		  
			return FALSE;
		}
	}
	else
	{
		ChargeCnt =0;

		return FALSE;
	}

#else

     return FALSE;

#endif
}
uint8_t PowerMonitorCompareJitter(uint16_t CurVal, uint16_t PreVal)
{
     uint16_t err;
	 
	//---------上下误差--------------------------------------//
	if(CurVal > PreVal)
	{
		err = CurVal -PreVal;
	}
	else
	{
		err = PreVal - CurVal;
	}		

	if(err > 20)//40*(3.3/4095) *1000 = XXxmV
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

static void PowerLdoinLevelMonitorInit(void)
{	

	uint16_t AdcVal;

	#if CFG_EXTERN_BATTERY_EN
	AdcVal = GetAdcVal(CFG_BATTERY_PORT);
	#else
	AdcVal = ADC_SingleModeDataGet(ADC_CHANNEL_VIN);
	//DBG("LDOIN VOL = %d.%d v\n", (AdcVal * 2 * 33 / 10)/ 4095, ((AdcVal * 2 * 33 / 10) % 4095)*100 / 4095);
	#endif

    LdoinSampleCnt++;

	LdoinSampleSum += (uint32_t )AdcVal;
	
    if(LdoinSampleCnt >= LDOIN_SAMPLE_COUNT)
	{
		//采样值转化为电压值		
		
		LdoinLevelAverage = LdoinSampleSum / LDOIN_SAMPLE_COUNT;
        LdoinLevelAverageBak = LdoinLevelAverage;
		LdoinSampleSum = 0;

		LdoinSampleCnt = 0;

	}
}
/*
****************************************************************
*  监测LDOIN的电压值，执行对应检测点的处理
*  
*1.PowerOnInitFlag: TRUE--第一次上电执行电源监控检测
****************************************************************
*/
static void PowerLdoinLevelMonitor(void)
{	
#if  CFG_POWER_MONITOR_EN

	uint16_t AdcVal;

	#if CFG_EXTERN_BATTERY_EN
	AdcVal = GetAdcVal(CFG_BATTERY_PORT);
	#else
	AdcVal = ADC_SingleModeDataGet(ADC_CHANNEL_VIN);
	//DBG("LDOIN VOL = %d.%d v\n", (AdcVal * 2 * 33 / 10)/ 4095, ((AdcVal * 2 * 33 / 10) % 4095)*100 / 4095);
	#endif

    LdoinSampleCnt++;

	LdoinSampleSum += (uint32_t )AdcVal;
	
    if(LdoinSampleCnt >= LDOIN_SAMPLE_COUNT)
	{
		//采样值转化为电压值		
		
		LdoinLevelAverage = LdoinSampleSum / LDOIN_SAMPLE_COUNT;

		LdoinSampleSum = 0;

		LdoinSampleCnt = 0;

	}
    if(PowerMonitorCompareJitter(LdoinLevelAverage,LdoinLevelAverageBak))
	{  
		if(LdoinLevelAverage != LdoinLevelAverageBak)/////
		{
			LdoinLevelAverageBak =  LdoinLevelAverage;
		}
	}
	if(LdoinLevelAverageBak > LDOIN_VOLTAGE_HIGH)	  
	{
		//可以显示满格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_HIGH_V);
		PwrMntDisp = PWR_MNT_DISP_HIGH_V;
		//DBG("bat full\n");
	}
	else if(LdoinLevelAverageBak > LDOIN_VOLTAGE_MID2)
	{
		//可以显示2格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_MID_V);
		PwrMntDisp = PWR_MNT_DISP_MID3_V;
	}
	else if(LdoinLevelAverageBak > LDOIN_VOLTAGE_MID1)
	{
		//可以显示2格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_MID_V);
		PwrMntDisp = PWR_MNT_DISP_MID2_V;
	}
	else if(LdoinLevelAverageBak > LDOIN_VOLTAGE_LOW)
	{
		//可以显示1格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_LOW_V);
		PwrMntDisp = PWR_MNT_DISP_MID1_V;
		//DBG("bat LOW\n");
	}
	else if(LdoinLevelAverageBak > LDOIN_VOLTAGE_EMPTY)
	{
		//可以显示1格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_LOW_V);
		PwrMntDisp = PWR_MNT_DISP_LOW_V;
		//DBG("bat LOW\n");
	}
	else if(LdoinLevelAverageBak > LDOIN_VOLTAGE_OFF)
	{
		//可以显示0格电量，请在PowerMonitorDisp中添加显示代码
		//PowerMonitorDisp(PWR_MNT_DISP_EMPTY_V);
		PwrMntDisp = PWR_MNT_DISP_EMPTY_V;
	}		
	if(IsCharge())		//充电器已经接入的处理
	{			
		if(LdoinLevelAverageBak >= LDOIN_VOLTAGE_FULL) 
		{
			//PowerMonitorDisp(PWR_MNT_DISP_HIGH_V);		//显示充电状态
			PwrMntDisp = PWR_MNT_DISP_HIGH_V;
			DBG("charger full\n");
		}
		else
		{
			//PowerMonitorDisp(PWR_MNT_DISP_CHARGE);		//显示充电状态
			PwrMntDisp = PWR_MNT_DISP_CHARGE;
			DBG("charger.....\n");
		}
	}		
#else//--------------------------------//
    PwrMntDisp = PWR_MNT_DISP_HIGH_V;
#endif	

}

/*
****************************************************************
*  电能监视初始化
*  
*1.实现系统启动过程中的低电压检测处理，以及初始化充电设备接入检测IO等
****************************************************************
*/
void PowerMonitorInit(void)
{
#if  CFG_POWER_MONITOR_EN

    uint8_t cnt;
    uint32_t msg;
    uint8_t  params[4];
	
    TimeOutSet(&BatteryTimer, LDOIN_SAMPLE_PERIOD);

	#if CFG_EXTERN_BATTERY_EN///extern
	
	AdcChannelSel(CFG_BATTERY_PORT);

	#else///inside battery

	#endif

	//开机时电压检测，如果小于开机电压，不进入设备检测和播放流程，直接关机
	for(cnt = 0; cnt < 15; cnt++)
	{
		PowerLdoinLevelMonitorInit();

		IsCharge();

		WaitMs(1);
	}		
	//为后边的LDOIN检测初始化变量
	if(IsCharge()) return;

	if(LdoinLevelAverage <= LDOIN_VOLTAGE_OFF)
	{
		//low battery ,don't power on?
		DBG("PowerMonitor, Low Voltage!\n");	
		msg = FUNC_ID_LOW_LEVEL;

		params[0]=params[1]=params[2]= 0;
		params[3]=LdoinLevelAverage;

		SendMessage(&msg,&params[0]);

		DBG("PowerMonitor, Low Voltage!!!!! Power off\n"); 
	}
		
#endif		
}

/*
****************************************************************
*  系统电源状态监控和处理
*  
*1.系统启动后如果LDOIN大于开机电压，放在系统正常运行中监测LDOIN
****************************************************************
*/
void PowerMonitor(void)
{
#if  CFG_POWER_MONITOR_EN

	 PowerLdoinLevelMonitor();

#endif	
}
/*
****************************************************************
*  电源管理消息发送处理主函数
*  
*
****************************************************************
*/
void PowerProcess(void)
{
#if  CFG_POWER_MONITOR_EN
    uint32_t msg;
    uint8_t  params[4];

    static uint16_t dly = 0;

	if(IsTimeOut(&BatteryTimer))
	{
		TimeOutSet(&BatteryTimer, LDOIN_SAMPLE_PERIOD);

		if(IsCharge()) dly = 0;
	
		if(LdoinLevelAverage <= LDOIN_VOLTAGE_OFF)
	    {
			dly++;
			if(dly > (LDOIN_SAMPLE_PERIOD *100))//key process
			{
				//low battery ,is power down?
				dly = 0;

				msg = FUNC_ID_LOW_LEVEL;

				params[0]=params[1]=params[2]= 0;
				params[3]=LdoinLevelAverage;

				SendMessage(&msg,&params[0]);

				DBG("PowerMonitor, Low Voltage!!!!! Power off\n"); 
			}
	    }	
		else
		{
	        dly = 0;
		}
	}

#endif	
}

 

