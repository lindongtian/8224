/**
 *************************************************************************************
 * @file	key_app.c
 * @author	llh
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 for  message process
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
#include "dac.h"
#include "watchdog.h"
#include "hw_interface.h"
#include "power_management.h"
#include "key_comm.h"
#include "audio_effect_interface.h"
#include "misc.h"
#include "delay.h"
#include "gpio_key.h"
#include "sound_remind_item.h"
#include "usb_audio_interface.h"
#include "vocal_remover.h"
#if CFG_REMINDSOUND_EN
#include "sound_remind.h"
#endif
#if CFG_DEEPSLEEP_EN
#include "deepsleep.h"
#endif
#include "breakpoint.h"

const uint8_t AutoTuneKeyTabl[13] = {'a','A','b','B','C','d','D','e','E','F','g','G','X'};
const uint8_t AutoTuneSnapTabl[3] = {'n','u','l'};

typedef struct _KEY_APP_
{
	uint16_t id;
	void (*pfunc)(uint8_t *prg);
}KEY_APP;


/*************************************************
* MIC拔出处理函数
*
*
***************************************************/
void MicRemove(uint8_t *prg)
{
	  
}

/*************************************************
* MIC插入处理函数
*
*
***************************************************/
void MicIn(uint8_t *prg)
{
	  
}

/*************************************************
* 耳机拔出处理函数
*
*
***************************************************/
void EarPhoneRemove(uint8_t *prg)
{
	  
}

/*************************************************
*  耳机插入处理函数
*
*
***************************************************/
void EarPhoneIn(uint8_t *prg)
{
	  
}

/*************************************************
*  低压报警处理函数
*
*
***************************************************/
void BatteryLow(uint8_t *prg)
{
    uint8_t level;

	level = prg[3];

	DBG("Battery Lvevl : %04x",level);
}

/*************************************************
*  关机处理函数
*
*
***************************************************/
 void PowerOff(uint8_t *prg)
 {
     uint32_t msg;
	 DBG("power off\n");
	 MUTE_ON();
	 WaitMs(10);
	 #if CFG_DAC0_EN
	 AudioDAC_SoftMute(DAC0,1,1);
	 #endif
	 #if CFG_DAC1_EN
	 AudioDAC_SoftMute(DAC1,1,1);
	 #endif 			 

	 LedDisplayOff();
	 
#if CFG_FUNC_BREAKPOINT_EN
    BreakPointSave(BACKUP_SYS_INFO,0);
#endif

	 while(1)
	 {
#if CFG_WATCH_DOG_EN
		WDG_Feed();
#endif
#if CFG_LED_EN        
		POWER_LED_OFF();
#endif
		POWER_OFF();	
        //------------以下代码兼容假关机处理流程------------//
#if CFG_ADC_KEY_EN
		AdcKeyProcess();
#endif

#if CFG_UART_KEY_EN
		UartKeyProcess();
#endif
#if CFG_POWER_KEY_EN
        SystemPowerDown();
		//PowerKeyProcess();
#endif

#if CFG_GPIO_KEY_EN
		GpioKeyProcess();
#endif

		GetMessage(&msg,NULL,0);

		if(msg == FUNC_ID_POWER_KEY)
		{
			POWER_ON();
			#if CFG_LED_EN
			POWER_LED_ON(); 
			#endif
			//MUTE_OFF();
			DBG("power ON\n");
			break;
		}
	 }
}

/*************************************************
*  待机处理函数
*
*
***************************************************/
 void DeepSleep(uint8_t *prg)
 {
     uint32_t msg;
#if CFG_DEEPSLEEP_EN	 
	 DBG("DeepSleep\n");
     #if CFG_LED_EN        
	 POWER_LED_OFF();
     #endif
	 POWER_OFF();	 
	 MUTE_ON();
	 WaitMs(10);
	 #if CFG_DAC0_EN
	 AudioDAC_SoftMute(DAC0,1,1);
	 #endif
	 #if CFG_DAC1_EN
	 AudioDAC_SoftMute(DAC1,1,1);
	 #endif 			 

	 LedDisplayOff();
	 
    #if CFG_FUNC_BREAKPOINT_EN
	BreakPointSave(BACKUP_SYS_INFO,0);
    #endif
    DeepSleeping();
#endif
}

/*************************************************
*  用户音效模式循环切换处理函数
* 1. debug_effect=1时，用户音效模式对应参数由调音工具直接下载到flash中；
* 2. debug_effect=0时，用户音效模式对应参数由调音工具导出的datax.c文件编译合成到code中；
***************************************************/ 
 void AudioEffectMode(uint8_t *prg)
 {
	DBG("Curr Function : %s\n",__func__);

	if(gCtrlVars.debug_effect)
	{
		gCtrlVars.EffectMode++;

		if(gCtrlVars.EffectMode > 4 ) gCtrlVars.EffectMode = 1;

		if(gCtrlVars.EffectMode == 1)
		{
#if CFG_REMINDSOUND_EN
			//SoundRemind(SOUNDREMIND_MODE0);
			gCtrlVars.remind_type = REMIND_TYPE_KEY;
#endif
		}
		else if(gCtrlVars.EffectMode == 2)
		{
#if CFG_REMINDSOUND_EN
			//SoundRemind(SOUNDREMIND_MODE1);
			gCtrlVars.remind_type = REMIND_TYPE_KEY;
#endif 		 
		}
		else if(gCtrlVars.EffectMode == 3)
		{
#if CFG_REMINDSOUND_EN
			//SoundRemind(SOUNDREMIND_MODE2);
			gCtrlVars.remind_type = REMIND_TYPE_KEY;
#endif 		 
		}
		else if(gCtrlVars.EffectMode == 4)
		{
#if CFG_REMINDSOUND_EN
			//SoundRemind(SOUNDREMIND_ID_POP);
			gCtrlVars.remind_type = REMIND_TYPE_KEY;
#endif 		 
		}
		return;
	}
    
	if(gCtrlVars.EffectMode < EFFECT_MODE_WaWaYin)
	{
		gCtrlVars.EffectMode++;
	}
	else
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
    
    #if CFG_AUDIO_EFFECT_SWITCH_FADEOUT_FADEIN_EN
	gCtrlVars.fade_ctl = 0x81;/////MIC 音量淡入淡出，避免噪声
    #else	
	AudioEffectModeSel(gCtrlVars.EffectMode); 
	#endif
	
	#if CFG_FUNC_BREAKPOINT_EN
	BackupInfoUpdata(BACKUP_SYS_INFO);
	#endif
	
    #if CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
	AudioMusic_ChannelSet(gCtrlVars.music_channel);
    #endif
}

/*************************************************
*	music 通道设置处理函数
*	
*
***************************************************/
void AudioMusicChannelSet(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);                                  
#if CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
	if(gCtrlVars.music_channel < MUSIC_INPUT_TYPE_USB)
	{
		gCtrlVars.music_channel++;
	}
	else
	{
		gCtrlVars.music_channel = MUSIC_INPUT_TYPE_LINEIN1;
	}
	AudioMusic_ChannelSet(gCtrlVars.music_channel);
#endif
}
#if CFG_EQ_MODE_SET_EN
/*************************************************
* eq mode处理函数
*
*
***************************************************/
void EqSet(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	if(gCtrlVars.EqMode < EQ_MODE_VOCAL_BOOST)
	{
		gCtrlVars.EqMode++;
	}
	else
	{
		gCtrlVars.EqMode = EQ_MODE_FLAT;
	}
	EqModeSet(gCtrlVars.EqMode);	
    #if CFG_FUNC_BREAKPOINT_EN
	BackupInfoUpdata(BACKUP_SYS_INFO);
	#endif
}
#endif
/*************************************************
*	按键低音加处理函数
*	
*
***************************************************/
void BassGainInc(uint8_t *prg)
{
	if(gCtrlVars.BassGain < MAX_ADCLEVL_STEP-1)
	{
		gCtrlVars.BassGain += BASS_TREB_GAIN_STEP;
		BassTrebAjust();
	}
	
	DBG("[KEY]: KEY_ID_BASS_GAIN_INC -> %d dB\n", gCtrlVars.BassGain);
}

uint8_t uart1TxBuf[4] ={0xAB,0x56,0x00,0xEF}; 
/*************************************************
*  按键低音减处理函数
*  
*
***************************************************/
void BassGainDec(uint8_t *prg)
{	
	if(gCtrlVars.BassGain)
	{
		gCtrlVars.BassGain -= BASS_TREB_GAIN_STEP;
		BassTrebAjust();
	}
    DBG("[KEY]: KEY_ID_BASS_GAIN_DEC -> %d dB\n", gCtrlVars.BassGain);	
}

/*************************************************
*  按键低音减处理函数
*  
*
***************************************************/
void BassGainSet(uint8_t *prg)
{	
	{
		BassTrebAjust();
	}
    DBG("[KEY]: KEY_ID_BASS_GAIN_DEC -> %d dB\n", gCtrlVars.BassGain);	
}

/*************************************************
*  按键高音加处理函数
* 
*
***************************************************/
void TrebGainInc(uint8_t *prg)
{
	if(gCtrlVars.TrebGain < MAX_ADCLEVL_STEP-1)
	{
		gCtrlVars.TrebGain += BASS_TREB_GAIN_STEP;
		BassTrebAjust();
				 
	}
	DBG("[KEY]: KEY_ID_TREB_GAIN_INC -> %d dB\n", gCtrlVars.TrebGain);
}

/*************************************************
*  按键高音减处理函数
*  
*
***************************************************/
void TrebGainDec(uint8_t *prg)
{	
	if(gCtrlVars.TrebGain)
	{
		gCtrlVars.TrebGain -= BASS_TREB_GAIN_STEP;	
		BassTrebAjust();
	}	
	DBG("[KEY]: KEY_ID_TREB_GAIN_INC -> %d dB\n", gCtrlVars.TrebGain);
}
/*************************************************
*  按键高音减处理函数
*  
*
***************************************************/
void TrebGainSet(uint8_t *prg)
{	
	{
		BassTrebAjust();
	}	
	DBG("[KEY]: KEY_ID_TREB_GAIN_INC -> %d dB\n", gCtrlVars.TrebGain);
}
void MidGainSet(uint8_t *prg)
{

	{
		BassTrebAjust();
	}
	DBG("[KEY]: KEY_ID_MID_GAIN_INC -> %d dB\n", gCtrlVars.MidGain);
}

/*************************************************
*  电位器调节低音处理函数
*  1.gCtrlVars.BassGainBak值由MicVolSmoothProcess函数做平滑渐变处理
*
***************************************************/
void BassToneSet(uint8_t *prg)
{
     DBG("[KEY]: bass Set: %d\n", MAX_ADCLEVL_STEP-1-prg[3]);
	 gCtrlVars.BassGainBak = MAX_ADCLEVL_STEP-1-prg[3];

	//gCtrlVars.BassGain = gCtrlVars.BassGainBak;
	//BassTrebAjust();	 
}

/*************************************************
*  电位器调节高音处理函数
*  1.gCtrlVars.TrebGainBak值由MicVolSmoothProcess函数做平滑渐变处理
*
***************************************************/
void TrebToneSet(uint8_t *prg)
{
	 DBG("[KEY]: Treb Set: %d\n", MAX_ADCLEVL_STEP-1-prg[3]);
	 gCtrlVars.TrebGainBak = MAX_ADCLEVL_STEP-1-prg[3];
	//gCtrlVars.TrebGain = gCtrlVars.TrebGainBak;

	//BassTrebAjust();
}

/*************************************************
* Music DRC开关函数
*
*
***************************************************/
void MusicDrcSwitch(uint8_t *prg)
{
	
	DBG("[KEY]: music DRC switch: %s\n", gCtrlVars.music_drc_unit.enable? "off" : "on");
	gCtrlVars.music_drc_unit.enable = 1 - gCtrlVars.music_drc_unit.enable;

}

/*************************************************
* Recordk DRC开关函数
*
*
***************************************************/
void RecDrcSwitch(uint8_t *prg)
{
	 DBG("[KEY]: rec DRC switch: %s\n", gCtrlVars.rec_drc_unit.enable? "off" : "on");
	 gCtrlVars.rec_drc_unit.enable = 1 - gCtrlVars.rec_drc_unit.enable;
}

/*************************************************
* ECHO 开关处理函数
*
*
***************************************************/
void Echowitch(uint8_t *prg)
{
	
	DBG("[KEY]: Echo switch: %s\n", gCtrlVars.echo_unit.enable? "off" : "on");
	gCtrlVars.echo_unit.enable = 1 - gCtrlVars.echo_unit.enable;

}

/*************************************************
* REVERB 开关处理函数
*
*
***************************************************/
void ReverbSwitch(uint8_t *prg)
{

	DBG("[KEY]: Reverb switch: %s\n", gCtrlVars.reverb_unit.enable? "off" : "on");
	gCtrlVars.reverb_unit.enable = 1 - gCtrlVars.reverb_unit.enable;

}

/*************************************************
*  电位器调节MIC音量处理函数
*  1.gCtrlVars.mic_vol_bak值由MicVolSmoothProcess函数做平滑渐变处理
*
***************************************************/
void MicGainSet(uint8_t *prg)
{
    DBG("[KEY]: mic vol: %d\n", MAX_ADCLEVL_STEP-1-prg[3]);
	gCtrlVars.mic_vol_bak = MAX_ADCLEVL_STEP-1-prg[3];

  // gCtrlVars.gain_control_5_unit.gain = DigVolTab_16[gCtrlVars.mic_vol];
}

/*************************************************
*  按键MIC音量调节函数
*
*
***************************************************/
void MicGainInc(uint8_t *prg)
{
	if(gCtrlVars.mic_vol < MAX_MIC_DIG_STEP) 
 	{
	 	gCtrlVars.mic_vol++;
		gCtrlVars.mic_out_gain_control_unit.gain = DigVolTab_16[gCtrlVars.mic_vol];
		DBG("[KEY]: Mic Gain ++: %d\n", gCtrlVars.mic_vol);	
		#if CFG_FUNC_BREAKPOINT_EN
		BackupInfoUpdata(BACKUP_SYS_INFO);
		#endif
 	}
}
/*************************************************
*  按键MIC音量调节函数
*
*
***************************************************/
void MicGainDec(uint8_t *prg)
{	
	//if(gCtrlVars.mic_vol) 
 	{
		gCtrlVars.mic_out_gain_control_unit.gain = DigVolTab_16[gCtrlVars.mic_vol];
		DBG("[KEY]: Mic Gain --: %d\n", gCtrlVars.mic_vol);	
		#if CFG_FUNC_BREAKPOINT_EN
		BackupInfoUpdata(BACKUP_SYS_INFO);
		#endif
 	}
}
/*************************************************
*  按键MIC音量调节函数
*
*
***************************************************/
void AudioMicVolSet(uint8_t *prg)
{	
	//if(gCtrlVars.mic_vol) 
 	{
		gCtrlVars.mic_out_gain_control_unit.gain = DigVolTab_32[gCtrlVars.mic_vol];
		gCtrlVars.user_rec_bypass_gain_control_unit.gain = DigVolTab_32[gCtrlVars.mic_vol];
		gCtrlVars.user_rec_effect_gain_control_unit.gain = DigVolTab_32[gCtrlVars.mic_vol];
		DBG("[KEY]: Mic Gain --: %d\n", gCtrlVars.mic_vol);	
		#if CFG_FUNC_BREAKPOINT_EN
		BackupInfoUpdata(BACKUP_SYS_INFO);
		#endif
 	}
}

void AudioMicVolSet_level(uint8_t *prg)
{	
	gCtrlVars.mic_vol = prg[3];
	//if(gCtrlVars.mic_vol) 
 	{
		gCtrlVars.mic_out_gain_control_unit.gain = DigVolTab_32[gCtrlVars.mic_vol];
		DBG("[KEY]: Mic Gain --: %d\n", gCtrlVars.mic_vol);	
		#if CFG_FUNC_BREAKPOINT_EN
		BackupInfoUpdata(BACKUP_SYS_INFO);
		#endif
 	}
}

void AudioRecVolSet_level(uint8_t *prg)
{
	gCtrlVars.recgain = prg[3];
	//gCtrlVars.user_rec_out_gain_control_unit.gain = Rec_DigVolTab_32[gCtrlVars.recgain];
	gCtrlVars.user_rec_music_gain_control_unit.gain = Rec_Music_DigVolTab_32[gCtrlVars.recgain];
	gCtrlVars.user_rec_mic_gain_control_unit.gain = Rec_Mic_DigVolTab_32[gCtrlVars.recgain];
	DBG("recgain = %d \n",gCtrlVars.recgain);
}

void AudioGuitarVolSet(uint8_t *prg)
{

	gCtrlVars.guitargain = prg[3];
	gCtrlVars.user_guitar_gain_control_unit.gain = DigVolTab_32[gCtrlVars.guitargain];
	DBG("guitargain = %d \n",gCtrlVars.guitargain);
}	

/*************************************************
*  按键MUSIC音量调节函数
*
*
***************************************************/
void MusicGainInc(uint8_t *prg)
{
	if(gCtrlVars.music_vol < MAX_MUSIC_DIG_STEP) 
 	{
	 	gCtrlVars.music_vol++;
		gCtrlVars.spdif_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		gCtrlVars.aux_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		gCtrlVars.usb_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		DBG("[KEY]: Music Gain ++: %d\n", gCtrlVars.music_vol);	
 	}
}
/*************************************************
*  按键MUSIC音量调节函数
*
*
***************************************************/
void MusicGainDec(uint8_t *prg)
{	  
	if(gCtrlVars.music_vol) 
 	{
	 	gCtrlVars.music_vol--;
		gCtrlVars.spdif_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		gCtrlVars.aux_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		gCtrlVars.usb_gain_control_unit.gain = DigVolTab_16[gCtrlVars.music_vol];
		DBG("[KEY]: Music Gain --: %d\n", gCtrlVars.music_vol);	
 	}
}
/*************************************************
*  系统MUTE开关函数
*
*
***************************************************/
void AudioMute(uint8_t *prg)
{
    if(gCtrlVars.mute_on)
	{
		gCtrlVars.mute_on = 0;
		#if CFG_DAC0_EN
		AudioDAC_VolSet(DAC0, gCtrlVars.dac0_dig_l_vol, gCtrlVars.dac0_dig_r_vol);
		#endif
		#if CFG_DAC1_EN	
		AudioDAC_VolSet(DAC1, gCtrlVars.dac1_dig_vol, gCtrlVars.dac1_dig_vol);
    	#endif
	}
	else
	{
		gCtrlVars.mute_on = 1;
		#if CFG_DAC0_EN
		AudioDAC_VolSet(DAC0, 0, 0);
		#endif
		#if CFG_DAC1_EN	
		AudioDAC_VolSet(DAC1, 0, 0);
    	#endif
	}
	DBG("[KEY]: mute: %d\n", gCtrlVars.mute_on);	
}

 /*************************************************
 *  混响大小调节函数
 *
 *
 ***************************************************/
void ReverbGainInc(uint8_t *prg)
{
	uint16_t step,r;
	uint32_t msg;
	
	DBG("ReverbGain ++\n");

	if(gCtrlVars.ReverbRoom < (MAX_ADCLEVL_STEP-1)) gCtrlVars.ReverbRoom++;
    step = gCtrlVars.max_chorus_wet / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.max_chorus_wet;
	}
	else
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.ReverbRoom * step;
	}
	step = gCtrlVars.max_plate_reverb_roomsize / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.max_plate_reverb_roomsize;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.ReverbRoom * step;
	}
	//DBG("mic_wetdrymix   = %d\n",gCtrlVars.max_plate_reverb_wetdrymix);
	step = gCtrlVars.max_plate_reverb_wetdrymix / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.max_plate_reverb_wetdrymix;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.ReverbRoom * step;
	}			

    step = gCtrlVars.max_reverb_wet_scale/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.max_reverb_wet_scale;
	}
	else
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.ReverbRoom * step;
	}
    step = gCtrlVars.max_reverb_roomsize/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.max_reverb_roomsize;
	}
	else
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.ReverbRoom * step;
	}

	//+0  ~~~ -70
    r = abs(gCtrlVars.max_reverb_pro_wet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.wet = -70;
	}


    r = abs(gCtrlVars.max_reverb_pro_erwet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.erwet = -70;

	}
	msg = FUNC_ID_REVERB_CONFIG;

	SendMessage(&msg,NULL);
	#if CFG_FUNC_BREAKPOINT_EN
	BackupInfoUpdata(BACKUP_SYS_INFO);
	#endif
}
/*************************************************
 *  混响大小调节函数
 *
 *
 ***************************************************/
void ReverbGainDec(uint8_t *prg)
{
	uint16_t step,r;
	uint32_t msg;
	
	DBG("ReverbGain --\n");		 

	if(gCtrlVars.ReverbRoom) gCtrlVars.ReverbRoom--;
	step = gCtrlVars.max_chorus_wet / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.max_chorus_wet;
	}
	else
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.ReverbRoom * step;
	}
	step = gCtrlVars.max_plate_reverb_roomsize / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.max_plate_reverb_roomsize;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.ReverbRoom * step;
	}
	//DBG("mic_wetdrymix   = %d\n",gCtrlVars.max_plate_reverb_wetdrymix);
	step = gCtrlVars.max_plate_reverb_wetdrymix / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.max_plate_reverb_wetdrymix;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.ReverbRoom * step;
	}			

    step = gCtrlVars.max_reverb_wet_scale/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.max_reverb_wet_scale;
	}
	else
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.ReverbRoom * step;
	}
    step = gCtrlVars.max_reverb_roomsize/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.max_reverb_roomsize;
	}
	else
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.ReverbRoom * step;
	}

	//+0  ~~~ -70
    r = abs(gCtrlVars.max_reverb_pro_wet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.wet = -70;
	}

    r = abs(gCtrlVars.max_reverb_pro_erwet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.erwet = -70;

	}
	
	msg = FUNC_ID_REVERB_CONFIG;

	SendMessage(&msg,NULL);
    #if CFG_FUNC_BREAKPOINT_EN
	BackupInfoUpdata(BACKUP_SYS_INFO);
	#endif	
}
 /*************************************************
 *  混响大小调节函数
 *
 *
 ***************************************************/
void ReverbStepSet()
{
	uint16_t step,r;
	uint32_t msg;
	
	DBG("ReverbGain ++\n");

    step = gCtrlVars.max_chorus_wet / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.max_chorus_wet;
	}
	else
	{
		gCtrlVars.chorus_unit.wet = gCtrlVars.ReverbRoom * step;
	}
	step = gCtrlVars.max_plate_reverb_roomsize / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.max_plate_reverb_roomsize;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.decay = gCtrlVars.ReverbRoom * step;
	}
	//DBG("mic_wetdrymix   = %d\n",gCtrlVars.max_plate_reverb_wetdrymix);
	step = gCtrlVars.max_plate_reverb_wetdrymix / MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.max_plate_reverb_wetdrymix;
	}
	else
	{
		gCtrlVars.plate_reverb_unit.wetdrymix = gCtrlVars.ReverbRoom * step;
	}			
    step = gCtrlVars.max_reverb_wet_scale/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.max_reverb_wet_scale;
	}
	else
	{
		gCtrlVars.reverb_unit.wet_scale = gCtrlVars.ReverbRoom * step;
	}
    step = gCtrlVars.max_reverb_roomsize/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.max_reverb_roomsize;
	}
	else
	{
		gCtrlVars.reverb_unit.roomsize_scale = gCtrlVars.ReverbRoom * step;
	}

	//+0  ~~~ -70
    r = abs(gCtrlVars.max_reverb_pro_wet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.wet = gCtrlVars.max_reverb_pro_wet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.wet = -70;
	}


    r = abs(gCtrlVars.max_reverb_pro_erwet);
    r = 70-r;
    step = r / MAX_ADCLEVL_STEP;

	if(gCtrlVars.ReverbRoom >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet;
	}
	else
	{
		r = MAX_ADCLEVL_STEP - 1 - gCtrlVars.ReverbRoom;

		r*= step;

		gCtrlVars.reverb_pro_unit.erwet = gCtrlVars.max_reverb_pro_erwet - r;

		if(gCtrlVars.ReverbRoom == 0) gCtrlVars.reverb_pro_unit.erwet = -70;

	}
	msg = FUNC_ID_REVERB_CONFIG;

	SendMessage(&msg,NULL);
	#if CFG_FUNC_BREAKPOINT_EN
	BackupInfoUpdata(BACKUP_SYS_INFO);
	#endif
}
 /*************************************************
 *  延时大小调节函数
 *
 *
 ***************************************************/
void MicEchoStep()
{
	uint16_t step,r;
	uint32_t msg;

	step = gCtrlVars.max_echo_depth/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.EchoStep >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.echo_unit.delay_samples = gCtrlVars.max_echo_delay;
	}
	else
	{
		gCtrlVars.echo_unit.delay_samples = gCtrlVars.EchoStep * step;
	}
	step = gCtrlVars.max_echo_depth/ MAX_ADCLEVL_STEP;
	if(gCtrlVars.EchoStep >= (MAX_ADCLEVL_STEP-1))
	{
		gCtrlVars.echo_unit.attenuation= gCtrlVars.max_echo_depth;
	}
	else
	{
		gCtrlVars.echo_unit.attenuation = gCtrlVars.EchoStep * step;
	}

	msg = FUNC_ID_REVERB_CONFIG;

	SendMessage(&msg,NULL);
}


/*************************************************
*  电位器调节MIC混响大小处理函数
*  1.gCtrlVars.ReverbRoomBak值由MicVolSmoothProcess函数做平滑渐变处理
*
***************************************************/
void ReverbRoomSet(uint8_t *prg)
{
	DBG("[KEY]: rever room: %d\n", MAX_ADCLEVL_STEP-1-prg[3]);
	gCtrlVars.ReverbRoomBak = MAX_ADCLEVL_STEP-1-prg[3];
  // gCtrlVars.reverb_unit.roomsize_scale = ReverbRoomTab[gCtrlVars.ReverbRoom];

}

/*************************************************
* REVERB参数配置函数
* 1.此函数由MicVolSmoothProcess函数中MIC混响调节发送的消息来处理
*
***************************************************/
void ReverbConfig(uint8_t *prg)
{
     DBG("[KEY]: reverb config\n");
     AudioEffectReverbConfig(&gCtrlVars.reverb_unit);
     AudioEffectPlateReverbConfig(&gCtrlVars.plate_reverb_unit);

     #if CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN
     AudioEffectReverProbConfig(&gCtrlVars.reverb_pro_unit,gCtrlVars.sample_rate);
     #endif

}

/*************************************************
*  加载并更新调音参数处理函数
* 1.此函数作用：调音工具调音时，可直接下载并更新调音参数到DSP内存中
*
***************************************************/
void LoadEffectCfg(uint8_t *prg)
{
     uint8_t mode;
     DBG("[KEY]: load effect mode\n");

	 mode = prg[3];
	 
	 AudioEffectModeSel(mode); 

}

/*************************************************
* 闪避功能开关函数
*
*
***************************************************/
void ShunningMode(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	if(gCtrlVars.ShunningMode  == TRUE)
	{
		gCtrlVars.ShunningMode  =  FALSE;
	}
	else
	{
		gCtrlVars.ShunningMode  =  TRUE;
	}
}

/*************************************************
*  消原音开关函数
*
*
***************************************************/ 
 void AudioEffectVocalCut(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
    #if CFG_AUDIO_EFFECT_VOCAL_CUT_EN //普通消人声算法

	if(gCtrlVars.vocal_cut_unit.vocal_cut_en)
	{
		gCtrlVars.vocal_cut_unit.vocal_cut_en = 0;
	}
	else
	{
		gCtrlVars.vocal_cut_unit.vocal_cut_en = 1;
	}
    #endif 

	
    #if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN //专业消人声算法

	if(gCtrlVars.vocal_remove_unit.vocal_remove_en)
	{
		gCtrlVars.vocal_remove_unit.vocal_remove_en = 0;
	}
	else
	{
		gCtrlVars.vocal_remove_unit.vocal_remove_en = 1;
	}
    #endif 
 
}

/*************************************************
* 音效1提示音处理函数
*
*
***************************************************/
void EffectSound_1(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_HUAN_HU);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}

/*************************************************
* 音效2提示音处理函数
*
*
***************************************************/
void EffectSound_2(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);	
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_GAN_GA);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}

/*************************************************
* 音效3提示音处理函数
*
*
***************************************************/
void EffectSound_3(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_QIANG);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}

/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_4(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_BI_SHI);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_5(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_KAICHANG);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_6(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_FEIWEN);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_7(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_XIAO);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_8(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_ZHANGSHE);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_9(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_GUANZHU);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_10(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_MEMEDA);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_11(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);

	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_ZEILALA);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_12(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);

	#if CFG_REMINDSOUND_EN	
	SoundRemind(SOUND_REMIND_FEICHENG);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_13(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);

	#if CFG_REMINDSOUND_EN	
	//SoundRemind(EffectSound_tab[13]);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}
/*************************************************
* 音效4提示音处理函数
*
*
***************************************************/
void EffectSound_14(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);

	#if CFG_REMINDSOUND_EN	
	//SoundRemind(EffectSound_tab[14]);
	gCtrlVars.remind_type = REMIND_TYPE_BACKGROUND;
    #endif
}

/*************************************************
* 喊麦音效处理函数
*
*
***************************************************/
void CrySound(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	if(gCtrlVars.EffectMode != EFFECT_MODE_HanMai)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HanMai;
	}
	else
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	AudioEffectModeSel(gCtrlVars.EffectMode); 
	#if CFG_REMINDSOUND_EN	
	//SoundRemind(SOUNDREMIND_ID_FEMALE);
    #endif
}

/*************************************************
* 电音音效处理函数
*
*
***************************************************/
void AutoTuneSound(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
    if(gCtrlVars.EffectMode != EFFECT_MODE_DianYin)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_DianYin;
		#if CFG_REMINDSOUND_EN	
		//SoundRemind(SOUND_REMIND_DIANYIN);
		gCtrlVars.remind_type = REMIND_TYPE_KEY;
	    #endif
		AudioEffectModeSel(gCtrlVars.EffectMode); 
	}
	else
	{
	    if(gCtrlVars.AutoTuneStep < MAX_AUTOTUNE_STEP)
		{
			gCtrlVars.AutoTuneStep++;						
		}
		else
		{
			gCtrlVars.AutoTuneStep = 0;
		}	
		gCtrlVars.auto_tune_unit.key		 = AutoTuneKeyTbl[gCtrlVars.AutoTuneStep];
		#if CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN
		AudioEffectAutoTuneInit(&gCtrlVars.auto_tune_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
		#endif		
		switch(gCtrlVars.AutoTuneStep)
		{
			case 0:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_A_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 1:					
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_S_A_DATI);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 2:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_B_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 3:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_C_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 4:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_S_C_DADI);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 5:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_D_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 6:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_S_D_DADI);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 7:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_E_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 8:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_F_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 9:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_S_F_DADI);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 10:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_G_DATIAO);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
			case 11:
				#if CFG_REMINDSOUND_EN	
				//SoundRemind(SOUND_REMIND_S_G_DADI);
				gCtrlVars.remind_type = REMIND_TYPE_KEY;
			    #endif
				break;
		}
		//gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	
	#if CFG_REMINDSOUND_EN	
	//SoundRemind(SOUNDREMIND_ID_AUTO_TUNE);
    #endif
}
/*************************************************
* 魔音音效处理函数
*
*
***************************************************/
void MagicSound(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
    if(gCtrlVars.EffectMode != EFFECT_MODE_MoYin)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_MoYin;
	}
	else
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	AudioEffectModeSel(gCtrlVars.EffectMode); 
	#if CFG_REMINDSOUND_EN	
	//SoundRemind(SOUNDREMIND_ID_AUTO_TUNE);
    #endif
}
/*************************************************
* 爆音音效处理函数
*
*
***************************************************/
void BurstSound(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
    if(gCtrlVars.EffectMode != EFFECT_MODE_BaoYin)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_BaoYin;
	}
	else
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	AudioEffectModeSel(gCtrlVars.EffectMode); 
	#if CFG_REMINDSOUND_EN	
	//SoundRemind(SOUNDREMIND_ID_AUTO_TUNE);
    #endif
}
/*************************************************
* 变音音效处理函数
*
*
***************************************************/
void VoiceChangeSound(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
    if(gCtrlVars.EffectMode == EFFECT_MODE_NanBianNv)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_NvBianNan;
	}
	else if(gCtrlVars.EffectMode == EFFECT_MODE_NvBianNan)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_WaWaYin;
	}
	else if(gCtrlVars.EffectMode == EFFECT_MODE_WaWaYin)
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	else
	{
		gCtrlVars.EffectMode = EFFECT_MODE_NanBianNv;
	}
	AudioEffectModeSel(gCtrlVars.EffectMode); 
	#if CFG_REMINDSOUND_EN	
	//SoundRemind(SOUNDREMIND_ID_AUTO_TUNE);
    #endif
}

/*************************************************
* ECHO DELAY处理函数
*
*
***************************************************/
void EchoDelay(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	gCtrlVars.mic_echo_delay_bak = prg[3];
	//gCtrlVars.echo_unit.delay_samples	= CFG_ECHO_1_DELAY;

}
/*************************************************
* REC GAIN处理函数
*
*
***************************************************/
void RecGainSet(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	gCtrlVars.rec_gain_bak = prg[3];
	//gCtrlVars.rec_out_gain_control_unit.gain = 0;

}
/*************************************************
* aux GAIN处理函数
*
*
***************************************************/
void AuxGainSet(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	gCtrlVars.aux_gain_bak = prg[3];
	//gCtrlVars.aux_gain_control_unit.gain = 0;

}
/*************************************************
*  PC VOL处理函数
*
*
***************************************************/
void PcVolAdd(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	PCAudioVolUp();
	#endif
}
/*************************************************
*  PC VOL处理函数
*
*
***************************************************/
void PcVolSub(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	PCAudioVolDn();
	#endif

}
/*************************************************
*  PC NEXT处理函数
*
*
***************************************************/
void PcNextSong(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	PCAudioNext();
    #endif
}
/*************************************************
*  PC PREV处理函数
*
*
***************************************************/
void PcPrevSong(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	PCAudioPrev();
    #endif
}
/*************************************************
* PC PLAY/PAUSE处理函数
*
*
***************************************************/
void PcPP(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	PCAudioPP();
    #endif
}
/*************************************************
* HID IR Menu Pick处理函数
*
*
***************************************************/
void HidIrMenuPick(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	hid_remote_send_data(HID_IR_Menu_Pick);
    #endif
}
/*************************************************
* HID IR Menu Up处理函数
*
*
***************************************************/
void HidIrMenuUp(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	hid_remote_send_data(HID_IR_Menu_Up);
    #endif
}
/*************************************************
* HID IR Menu Down处理函数
*
*
***************************************************/
void HidIrMenuDown(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	hid_remote_send_data(HID_IR_Menu_Down);
    #endif
}
/*************************************************
* HID IR Menu Left处理函数
*
*
***************************************************/
void HidIrMenuLeft(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	hid_remote_send_data(HID_IR_Menu_Left);
    #endif
}
/*************************************************
* HID IR Menu Right处理函数
*
*
***************************************************/
void HidIrMenuRight(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_USB_EN
	hid_remote_send_data(HID_IR_Menu_Right);
    #endif
}

/*************************************************
* Udisk升级处理函数
*
*
***************************************************/
void UdiskUpgrade(uint8_t *prg)
{
	DBG("Curr Function : %s\n",__func__);
	#if CFG_UPGRADE_UDISK_EN
	extern void start_up_grate(void );
	start_up_grate();
    #endif
}


void EFFECT_MODE_APPLE()
{

	DBG("EFFECT_MODE_APPLE \n");
	AudioEffectModeSel(gCtrlVars.EffectMode);

	EqModeSet(gCtrlVars.EqMode);

	BassTrebAjust();

	ReverbStepSet();

	MicEchoStep();

}

void EQ_MODE_APPLE()
{
	DBG("EQ_MODE_APPLE \n");
	EqModeSet(gCtrlVars.EqMode);
	BassTrebAjust();

	ReverbStepSet();

	MicEchoStep();
}

void Mic_Link()
{

	DBG("Mic_Link \n");
	gCtrlVars.Mic_Link_Flag = 1;
	gCtrlVars.MicOnlin = 1;
	gCtrlVars.Mic2Onlin = 1;

}

void Mic_DeLink()
{
	DBG("Mic_DeLink \n");
	gCtrlVars.Mic_Link_Flag = 0;
	gCtrlVars.MicOnlin = 0;
	gCtrlVars.Mic2Onlin = 0;
}
/*************************************************
* 用户应用消息事件统一处理函数列表
*
*
***************************************************/
const KEY_APP KeyAppTab[]={
    {FUNC_ID_MIC_IN,            MicIn},
		
    {FUNC_ID_MIC_OUT,           MicRemove},
    
    {FUNC_ID_EARPHONE_IN,       EarPhoneIn},
    
    {FUNC_ID_EARPHONE_OUT,      EarPhoneRemove},
    
    {FUNC_ID_LOW_LEVEL,         BatteryLow},
    
    {FUNC_ID_POWER_KEY,         PowerOff},

	{FUNC_ID_DEEP_SLEEP,        DeepSleep},   
    
    {FUNC_ID_EFFECT_MODE,       AudioEffectMode},

    {FUNC_ID_MUSIC_CHANNEL,     AudioMusicChannelSet},
    
    {FUNC_ID_REVERB_GAIN_INC,   ReverbGainInc},
    
    {FUNC_ID_REVERB_GAIN_DEC,   ReverbGainDec},
    
    {FUNC_ID_BASS_GAIN_INC,     BassGainInc},
    
    {FUNC_ID_BASS_GAIN_DEC,     BassGainDec},
    
    {FUNC_ID_TREB_GAIN_INC,     TrebGainInc},
    
    {FUNC_ID_TREB_GAIN_DEC,     TrebGainDec},

    {FUNC_ID_MIC_DIG_VOL_INC,   MicGainInc},
    
    {FUNC_ID_MIC_DIG_VOL_DEC,   MicGainDec},

    {FUNC_ID_MUSIC_DIG_VOL_INC, MusicGainInc},

	{FUNC_ID_MUSIC_DIG_VOL_DEC, MusicGainDec},	

    {FUNC_ID_MUTE,              AudioMute},		
	
	{FUNC_ID_MUSIC_DRC_SWITCH, 	MusicDrcSwitch},
	
	{FUNC_ID_REC_DRC_SWITCH, 	RecDrcSwitch},
	    
    {FUNC_ID_BASS_VALUE,        BassToneSet},
    
    {FUNC_ID_TREB_VALUE,        TrebToneSet},
    
    {FUNC_ID_ECHO_SWITCH,       Echowitch},
    
    {FUNC_ID_REVERB_SWITCH,     ReverbSwitch},
    
    {FUNC_ID_BYPASS_VOL_VALUE,  MicGainSet},

	{FUNC_ID_REVERB_ROOM_VALUE, ReverbRoomSet},

	{FUNC_ID_REVERB_CONFIG,     ReverbConfig},
	
	{FUNC_ID_LOAD_EFFECT_MODE,  LoadEffectCfg},

    {FUNC_ID_SHUNNING,          ShunningMode},

	{FUNC_ID_EFFECT_SOUND_1,    EffectSound_1},

	{FUNC_ID_EFFECT_SOUND_2,    EffectSound_2},

	{FUNC_ID_EFFECT_SOUND_3,    EffectSound_3},

	{FUNC_ID_EFFECT_SOUND_4,    EffectSound_4},
		
	{FUNC_ID_EFFECT_SOUND_5,	EffectSound_5},
	
	{FUNC_ID_EFFECT_SOUND_6,	EffectSound_6},
	
	{FUNC_ID_EFFECT_SOUND_7,	EffectSound_7},
	
	{FUNC_ID_EFFECT_SOUND_8,	EffectSound_8},

	{FUNC_ID_EFFECT_SOUND_9,    EffectSound_9},

	{FUNC_ID_EFFECT_SOUND_10,    EffectSound_10},

	{FUNC_ID_EFFECT_SOUND_11,    EffectSound_11},

	{FUNC_ID_EFFECT_SOUND_12,    EffectSound_12},
	
	{FUNC_ID_EFFECT_SOUND_13,    EffectSound_13},

	{FUNC_ID_EFFECT_SOUND_14,    EffectSound_14},

	{FUNC_ID_BURST,             BurstSound},

	{FUNC_ID_MAGIC,             MagicSound},

	{FUNC_ID_CRY,               CrySound},

	{FUNC_ID_AUTO_TUNE,         AutoTuneSound},

	{FUNC_ID_VOICE,             VoiceChangeSound},
	
	{FUNC_ID_ECHO_DELAY_VALUE,  EchoDelay},

	{FUNC_ID_AUX_GAIN,          AuxGainSet},
	
	{FUNC_ID_REC_GAIN,          RecGainSet},
	
	{FUNC_ID_VOICE_CUT,         AudioEffectVocalCut},
	
	{FUNC_ID_PC_VOL_UP,         PcVolAdd},

	{FUNC_ID_PC_VOL_DN,         PcVolSub},

    {FUNC_ID_NEXT,              PcNextSong},

    {FUNC_ID_PREV,              PcPrevSong},

    {FUNC_ID_PLAY,              PcPP},

	{FUNC_ID_HID_IR_MENU_PICK,  HidIrMenuPick},

	{FUNC_ID_HID_IR_MENU_UP,    HidIrMenuUp},

	{FUNC_ID_HID_IR_MENU_DOWN,  HidIrMenuDown},

	{FUNC_ID_HID_IR_MENU_LEFT,  HidIrMenuLeft},

	{FUNC_ID_HID_IR_MENU_RIGHT, HidIrMenuRight},
	
    #if CFG_EQ_MODE_SET_EN
	{FUNC_ID_EQ_MODE,           EqSet},    
    #endif
	
	#if CFG_UPGRADE_UDISK_EN
	{FUNC_ID_UDISK_UPGRADE,     UdiskUpgrade},    
	#endif

	{FUNC_ID_BASS_GAIN_SET, 	BassGainSet},

	{FUNC_ID_TREB_GAIN_SET, 	TrebGainSet},
	
	{FUNC_ID_REVERB_GAIN_SET, 	ReverbStepSet},

	{FUNC_ID_ECHO_GAIN_SET, 	MicEchoStep},

	{FUNC_ID_MIC_VOL_SET,		AudioMicVolSet},

	{FUNC_ID_REC_VOL_SET_LEVEL,		AudioRecVolSet_level},

	{FUNC_ID_MIC_VOL_SET_LEVEL,		AudioMicVolSet_level},

	{FUNC_ID_MID_GAIN_SET,		MidGainSet},
	
	{FUNC_ID_EFFECT_MODE_APPLE,	EFFECT_MODE_APPLE},
	
	{FUNC_ID_EQ_MODE_APPLE,		EQ_MODE_APPLE},

	{FUNC_ID_LINK_MIC,			Mic_Link},

	{FUNC_ID_DELINK_MIC,		Mic_DeLink},

};

#define KEY_APP_TOTAL  sizeof(KeyAppTab)/sizeof(KeyAppTab[0])

/*************************************************
* 用户应用消息事件统一处理主函数
*
*
***************************************************/
void KeyAppProcess(uint16_t KeyId, uint8_t *prg)
{ 
	uint8_t i;

	const KEY_APP *app;

	app = KeyAppTab;

	for(i = 0 ; i < KEY_APP_TOTAL; i++)
	{
		if(app->id == KeyId)
		{
			(app->pfunc)(prg);
			break;
		}

		app++;
	}			
}
