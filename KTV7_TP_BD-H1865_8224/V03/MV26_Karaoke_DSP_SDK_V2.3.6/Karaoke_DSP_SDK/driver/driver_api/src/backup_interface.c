#include <string.h>
#include "type.h"
#include "backup.h"
#include "backup_interface.h"
#include "clk.h"
#include "debug.h"
#include "chip_info.h"

static bool BAKEUP_FirstFlag = TRUE;

void Backup_Clock(BACKUP_CLOCK Clock_Sel)
{
	if(Clock_Sel == BACKUP_CLK_32K_OSC)
	{
		BACKUP_32KEnable(OSC32K_SOURCE);
		BACKUP_32KSourceSelect(OSC32K_SOURCE);
		BACKUP_32KModeSelect(CLK_LOSC_32K_MODE);
	}
	if(Clock_Sel == BACKUP_CLK_32K_RC)
	{
		BACKUP_32KEnable(RC32K_SOURCE);
		BACKUP_32KSourceSelect(RC32K_SOURCE);
		BACKUP_32KModeSelect(CLK_LOSC_32K_MODE);
	}
}

//void Backup_PowerDown(void)
//{
//#ifdef	WAKEUP_BY_RTC
//	if(POWERKEY_MODE == POWERKEY_MODE_PUSH_BUTTON)
//	{
//		BACKUP_RTCSet(10,5);
//	}
//#endif
//
//	BACKUP_SystemPowerDown();
//}

POWERKEY_CONFIG BACKUP_GetConfig(void)
{
	if(BACKUP_IsPowerKeyEnable())
	{
		//DBG("powerkey enable\n");
		if(BACKUP_PowerKeyModeGet() == SOFT_MODE)
		{
			//DBG("soft mode\n");
			return POWERKEY_MODE_PUSH_BUTTON;
		}
		else
		{
			//DBG("hard mode\n");
			if(BACKUP_PowerKeyHardModeGet() == LEVEL_TRIGGER)
			{
				//DBG("level:");
				if(BACKUP_PowerKeyActiveLevelGet() == LOW_INDICATE_POWERON)
				{
					//DBG("low run \n");
					return POWERKEY_MODE_SLIDE_SWITCH_HPD;
				}
				else
				{
					//DBG("high run \n");
					return POWERKEY_MODE_SLIDE_SWITCH_LPD;
				}
			}
		}
	}

	return POWERKEY_MODE_BYPASS;
}

//CountTime: 0(30us) -- 2000ms. step: 8ms
void SystemPowerKeyInit(POWERKEY_CONFIG Mode, uint16_t CountTime)
{
	BAKEUP_FirstFlag = BACKUP_FristPowerOnFlagGet();
	if(Chip_Version() == CHIP_VERSION_ECO1)
	{
		DBG("ECO1 chip, no powerkey!!!!!!\n");
		Mode = POWERKEY_MODE_BYPASS;
	}
	switch(Mode)
	{
	case POWERKEY_MODE_BYPASS:
		//DBG("\npowerkey bypass mode!\n");
		BACKUP_PowerKeyDisable();
		break;

	case POWERKEY_MODE_PUSH_BUTTON:
		//if(TRUE == BAKEUP_FirstFlag)
		{
			CountTime /= 8;
			BACKUP_PowerKeyDisable();
			BACKUP_PowerKeyModeSet(SOFT_MODE);
			BACKUP_PowerKeyTrigMaxCntSet((uint8_t)CountTime);
			BACKUP_PowerKeyStateClear();
			BACKUP_FastPowerDownEnable();
			BACKUP_PowerKeyEnable();
			if(TRUE == BAKEUP_FirstFlag)
			{
				DBG("first power on\n");
				while(1)
				{
					//如果系统上电同时按住PowerKey，则系统上电
					if(TRUE == BACKUP_PowerKeyTrigStateGet())
					{
						DBG("1212");
						break;
					}
					if(FALSE == BACKUP_PowerKeyPinStateGet())
					{
						DBG("Powen Down\n");
						//Backup_PowerDown();
						BACKUP_SystemPowerDown();
					}
				}
			}
		}
		//DBG("power on\n");
		//DBG("1:%d\n",BACKUP_PowerKeyTrigStateGet());
		BACKUP_PowerKeyStateClear();
		//DBG("2:%d\n",BACKUP_PowerKeyTrigStateGet());
		break;

	case POWERKEY_MODE_SLIDE_SWITCH_HPD:
	case POWERKEY_MODE_SLIDE_SWITCH_LPD:
		//if(TRUE == BAKEUP_FirstFlag)
		{
			CountTime /= 8;
			BACKUP_PowerKeyDisable();
			BACKUP_PowerKeyModeSet(HARD_MODE);
			BACKUP_PowerKeyHardModeSet(LEVEL_TRIGGER);//LEVEL_TRIGGER = 0

			if(Mode == POWERKEY_MODE_SLIDE_SWITCH_LPD)
			{
				BACKUP_PowerKeyActiveLevelSet(HIGH_INDICATE_POWERON);
			}
			else if(Mode == POWERKEY_MODE_SLIDE_SWITCH_HPD)
			{
				BACKUP_PowerKeyActiveLevelSet(LOW_INDICATE_POWERON);
			}
			BACKUP_PowerKeyTrigMaxCntSet((uint8_t)CountTime);
			//BACKUP_FastPowerDownEnable();
			BACKUP_PowerKeyEnable();
			BACKUP_PowerKeyStateClear();
			//DBG("1:%d\n",BACKUP_PowerKeyTrigStateGet());

			if(TRUE == BAKEUP_FirstFlag)
			{
				//DBG("first power on\n");
				if(Mode == POWERKEY_MODE_SLIDE_SWITCH_LPD)
				{
					if(FALSE == BACKUP_PowerKeyPinStateGet())
					{
						//DBG("Powen Down\n");
						//Backup_PowerDown();
						BACKUP_SystemPowerDown();
					}
				}
				else if(Mode == POWERKEY_MODE_SLIDE_SWITCH_HPD)
				{
					if(TRUE == BACKUP_PowerKeyPinStateGet())
					{
						//DBG("Powen Down\n");
						//Backup_PowerDown();
						BACKUP_SystemPowerDown();
					}
				}
			}
		}
		BACKUP_PowerKeyStateClear();
		//DBG("2:%d\n",BACKUP_PowerKeyTrigStateGet());
		//DBG("power on\n");
		break;
	default:
		break;
	}
}

bool SystemPowerKeyDetect(void)
{
	bool IsPowerKeyTrig = FALSE;
	switch(BACKUP_GetConfig())
	{
	case POWERKEY_MODE_BYPASS:
		break;
	case POWERKEY_MODE_PUSH_BUTTON:
		if(TRUE == BACKUP_PowerKeyPinStateGet())
		{
			if(TRUE == BACKUP_PowerKeyTrigStateGet())
			{
				//return TRUE;
				IsPowerKeyTrig = TRUE;
			}
		}
		break;
	case POWERKEY_MODE_SLIDE_SWITCH_LPD:
	case POWERKEY_MODE_SLIDE_SWITCH_HPD:
		//if(BACKUP_PowerKeyTrigStateGet() == TRUE)
		{
			if(((BACKUP_PowerKeyPinStateGet() == FALSE)&& (BACKUP_PowerKeyActiveLevelGet() == HIGH_INDICATE_POWERON))
			|| ((BACKUP_PowerKeyPinStateGet() == TRUE)&& (BACKUP_PowerKeyActiveLevelGet() == LOW_INDICATE_POWERON)))
			{
				//DBG("\npowerdown:\n");
				//DBG("powerkey trig state:%d\n",BACKUP_PowerKeyTrigStateGet());
				BACKUP_PowerKeyStateClear();
				//DBG("powerkey trig state:%d\n",BACKUP_PowerKeyTrigStateGet());
				//return TRUE;
				IsPowerKeyTrig = TRUE;
			}
			//BACKUP_PowerKeyStateClear();
		}
		break;
	default:
		break;
	}
	//DBG("IsPowerKeyTrig = %d\n", IsPowerKeyTrig);
	return IsPowerKeyTrig;
}

void SystemPowerDown(void)
{
	switch(BACKUP_GetConfig())
	{
	case POWERKEY_MODE_BYPASS:
		break;

	case POWERKEY_MODE_PUSH_BUTTON:
		DBG("Push Button\n");
		DBG("do something ..., breakpoint\n");
		DBG("System goto PowerDown\n");
		//Backup_PowerDown();
		BACKUP_SystemPowerDown();
		break;
	case POWERKEY_MODE_SLIDE_SWITCH_LPD:
	case POWERKEY_MODE_SLIDE_SWITCH_HPD:
		//do something
		DBG("System goto PowerDown\n");
		//Backup_PowerDown();
		BACKUP_SystemPowerDown();
		break;
	default:
		break;
	}
}

void PowerKeyModeGet(void)
{
	switch (BACKUP_GetConfig())
	{
	case POWERKEY_MODE_BYPASS:
		DBG("powerkey bypass\n");
		break;
	case POWERKEY_MODE_PUSH_BUTTON:
		DBG("powerkey soft mode\n");
		break;
	case POWERKEY_MODE_SLIDE_SWITCH_LPD:
		DBG("powerkey level high active\n");
		break;
	case POWERKEY_MODE_SLIDE_SWITCH_HPD:
		DBG("powerkey level low active\n");
		break;
	default:
		DBG("unknow mode\n");
		break;
	}
}

