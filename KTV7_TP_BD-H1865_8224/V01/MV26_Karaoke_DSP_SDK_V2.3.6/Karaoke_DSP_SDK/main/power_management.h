///////////////////////////////////////////////////////////////////////////////
//               Mountain View Silicon Tech. Inc.
//  Copyright 2012, Mountain View Silicon Tech. Inc., Shanghai, China
//                       All rights reserved.
//  Filename: power_management.h
//  maintainer: lujiangang
///////////////////////////////////////////////////////////////////////////////

#ifndef __POWER_MANAGEMENT_H__
#define __POWER_MANAGEMENT_H__

#ifdef __cplusplus
extern "C" {
#endif//__cplusplus


#define LDOIN_SAMPLE_COUNT			8		//获取LDOIN幅度时用来平均的采样次数
#define LDOIN_SAMPLE_PERIOD			20		//获取LDOIN幅度时获取采样值的间隔(ms)
#define LOW_POWEROFF_TIME			10000		//低电检测关机连续检测时间(ms)

#define LDOIN_VOLTAGE_FULL			2578//4.15v
#define LDOIN_VOLTAGE_HIGH			2359//3.8v
#define LDOIN_VOLTAGE_MID2			2281//3.7v
#define LDOIN_VOLTAGE_MID1			2214//3.6v
#define LDOIN_VOLTAGE_LOW			2135//3.5v
#define LDOIN_VOLTAGE_EMPTY			2074//3.4v
#define LDOIN_VOLTAGE_OFF			2053//3.3v低于此电压值进入关机powerdown状态

//电压检测时不同的显示处理
typedef enum _PWR_MNT_DISP
{
	PWR_MNT_DISP_NONE = 0,
	PWR_MNT_DISP_CHARGE,		 
	PWR_MNT_DISP_HIGH_V, 
	PWR_MNT_DISP_MID3_V, 
	PWR_MNT_DISP_MID2_V, 
	PWR_MNT_DISP_MID1_V,
	PWR_MNT_DISP_LOW_V, 
	PWR_MNT_DISP_EMPTY_V, 
	PWR_MNT_DISP_SYS_OFF
	 
} PWR_MNT_DISP;

//以下定义不同的电压检测事件的触发电压(单位mV)，用户根据自身系统电池的特点来配置
//--------适用外部电池，如果电压不是4.2V可以手动修改服合要求----------------------------------------------------------------------//
#define BatterySampleBit      4095/////12bit
#define BatteryRefVol         33//////3.3v

#define BatteryFullVol        40////4.0V
#define BatteryMid3Vol        37////3.7V
#define BatteryMid2Vol        36////3.6V
#define BatteryMid1Vol        35////3.5V
#define BatteryLowVol         34////3.4V
#define BatteryEmptyVol       33////3.3V
#define BatteryOffVol         32////3.2V

#define BatterFull            (BatteryFullVol * BatterySampleBit / BatteryRefVol)
#define BatterMid3            (BatteryMid3Vol * BatterySampleBit / BatteryRefVol)
#define BatterMid2            (BatteryMid2Vol * BatterySampleBit / BatteryRefVol)
#define BatterMid1            (BatteryMid1Vol * BatterySampleBit / BatteryRefVol)
#define BatterLow             (BatteryLowVol  * BatterySampleBit / BatteryRefVol)
#define BatterEmpty           (BatteryEmptyVol* BatterySampleBit / BatteryRefVol)
#define BatterOff             (BatteryOffVol  * BatterySampleBit / BatteryRefVol)

extern PWR_MNT_DISP PwrMntDisp;
extern TIMER BlinkTimer;

void PowerMonitorInit(void);
void PowerMonitor(void);
void PowerProcess(void);

#ifdef __cplusplus
}
#endif//__cplusplus

#endif



