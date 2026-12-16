/**
 *************************************************************************************
 * @file	key_process.h
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 key General process
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#ifndef __KEY_PROCESS_H__
#define __KEY_PROCESS_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include "hw_interface.h"

enum
{
    FUNC_ID_NULL = 0,

    //////////////////////////////////
    //The following key message IDs
    //do not follow a parameter.
    //////////////////////////////////
	//adc key
    FUNC_ID_ADC0_DIG_VOL_INC,
    FUNC_ID_ADC0_DIG_VOL_DEC,
	FUNC_ID_ADC1_DIG_VOL_INC,
	FUNC_ID_ADC1_DIG_VOL_DEC,
    FUNC_ID_DAC0_DIG_VOL_INC,
    FUNC_ID_DAC0_DIG_VOL_DEC,
	FUNC_ID_DAC1_DIG_VOL_INC,
	FUNC_ID_DAC1_DIG_VOL_DEC,
    FUNC_ID_I2S0_DIG_VOL_INC,
    FUNC_ID_I2S0_DIG_VOL_DEC,
	FUNC_ID_I2S1_DIG_VOL_INC,
	FUNC_ID_I2S1_DIG_VOL_DEC,
    FUNC_ID_USB_DIG_VOL_INC,
    FUNC_ID_USB_DIG_VOL_DEC,
    FUNC_ID_MUSIC_DIG_VOL_INC,
    FUNC_ID_MUSIC_DIG_VOL_DEC,

    FUNC_ID_MIC_ANA_VOL_INC,
    FUNC_ID_MIC_ANA_VOL_DEC,
    FUNC_ID_MIC_DIG_VOL_INC,
    FUNC_ID_MIC_DIG_VOL_DEC,
    FUNC_ID_LIN1_ANA_VOL_INC,
    FUNC_ID_LIN1_ANA_VOL_DEC,
    FUNC_ID_LIN2_ANA_VOL_INC,
    FUNC_ID_LIN2_ANA_VOL_DEC,

	FUNC_ID_NOISE_SUPPRESSOR1_SWITCH,
	FUNC_ID_NOISE_SUPPRESSOR2_SWITCH,
	FUNC_ID_ECHO_SWITCH,
	FUNC_ID_REVERB_SWITCH,
	FUNC_ID_MUSIC_DRC_SWITCH,
	FUNC_ID_REC_DRC_SWITCH,

	FUNC_ID_REVERB_GAIN_INC,
	FUNC_ID_REVERB_GAIN_DEC,
	FUNC_ID_REVERB_GAIN_SET,
	FUNC_ID_ECHO_GAIN_SET,
	FUNC_ID_MIC_VOL_SET,
	FUNC_ID_REC_VOL_SET_LEVEL,
	FUNC_ID_MIC_VOL_SET_LEVEL,
	FUNC_ID_POWER_KEY,
	FUNC_ID_DEEP_SLEEP,
	FUNC_ID_EFFECT_MODE,
	FUNC_ID_TREB_GAIN_DEC,
	FUNC_ID_TREB_GAIN_INC,
	FUNC_ID_TREB_GAIN_SET,
	FUNC_ID_BASS_GAIN_DEC,
	FUNC_ID_BASS_GAIN_INC,
	FUNC_ID_BASS_GAIN_SET,
	FUNC_ID_MID_GAIN_SET,
	FUNC_ID_LOAD_EFFECT_MODE,
	FUNC_ID_CRY,
	FUNC_ID_BURST,
	FUNC_ID_AUTO_TUNE,
	FUNC_ID_VOICE,
	FUNC_ID_MAGIC,
	FUNC_ID_SHUNNING,
	FUNC_ID_PC_VOL_UP,
	FUNC_ID_PC_VOL_DN,
	FUNC_ID_HID_IR_MENU_PICK,
	FUNC_ID_HID_IR_MENU_UP,
	FUNC_ID_HID_IR_MENU_DOWN,
	FUNC_ID_HID_IR_MENU_LEFT,
	FUNC_ID_HID_IR_MENU_RIGHT,
	FUNC_ID_NEXT,
	FUNC_ID_PREV,
	FUNC_ID_PLAY,
	FUNC_ID_EFFECT_SOUND_1,
	FUNC_ID_EFFECT_SOUND_2,
	FUNC_ID_EFFECT_SOUND_3,
	FUNC_ID_EFFECT_SOUND_4,
    FUNC_ID_EFFECT_SOUND_5,
    FUNC_ID_EFFECT_SOUND_6,
    FUNC_ID_EFFECT_SOUND_7,
    FUNC_ID_EFFECT_SOUND_8,
    FUNC_ID_EFFECT_SOUND_9,
    FUNC_ID_EFFECT_SOUND_10,
    FUNC_ID_EFFECT_SOUND_11,
    FUNC_ID_EFFECT_SOUND_12,
    FUNC_ID_EFFECT_SOUND_13,
    FUNC_ID_EFFECT_SOUND_14,
    FUNC_ID_MUTE,
    FUNC_ID_MUSIC_CHANNEL,
	FUNC_ID_EQ_MODE,
	FUNC_ID_UDISK_UPGRADE,
	FUNC_ID_EFFECT_MODE_APPLE,
	FUNC_ID_EQ_MODE_APPLE,
	
	FUNC_ID_BYPASS_VOL_VALUE	 = 0x100,
	FUNC_ID_REVERB_VOL_VALUE,
	FUNC_ID_BASS_VALUE,
	FUNC_ID_TREB_VALUE,
	FUNC_ID_AUX_GAIN,
	FUNC_ID_REC_GAIN,
	FUNC_ID_LOW_LEVEL,
	FUNC_ID_LINEIN_IN,
	FUNC_ID_LINEIN_OUT,
	FUNC_ID_EARPHONE_IN,
	FUNC_ID_EARPHONE_OUT,
	FUNC_ID_MIC_IN,
	FUNC_ID_MIC_OUT,
	FUNC_ID_MIC2_IN,
	FUNC_ID_MIC2_OUT,
	FUNC_ID_MIC_3Or4_LINE,
	FUNC_ID_REVERB_ROOM_VALUE,
	FUNC_ID_REVERB_CONFIG,
	FUNC_ID_VOICE_CUT,
	FUNC_ID_LINK_MIC,
	FUNC_ID_DELINK_MIC,

	FUNC_ID_ECHO_ATTENUATION_VALUE,
    FUNC_ID_ECHO_DELAY_VALUE,   
    FUNC_ID_PS_SEMITONE_VALUE,
    FUNC_ID_REVERB_ROOMSIZE_VALUE,
    FUNC_ID_REVERB_WET_VALUE,
    FUNC_ID_REVERB_DRY_VALUE,
    FUNC_ID_REVERB_WIDTH_VALUE,
    FUNC_ID_REVERB_DAMP_VALUE,
    FUNC_ID_VOICE_CHANGER_PITCH_VALUE,
    FUNC_ID_VOICE_CHANGER_FORMANT_VALUE,
	FUNC_ID_AUTO_TUNE_KEY_VALUE,
	FUNC_ID_AUTO_TUNE_SNAP_VALUE,
	FUNC_ID_BP_SYS_INFO,                    //掉电记忆系统信息更新
	FUNC_ID_BP_PLAYER_INFO,		            //掉电记忆媒体播放信息更新
	FUNC_ID_BP_PLAYER_INFO_2NVM,	        //掉电记忆媒体播放信息到NVM，需要记忆时间到S
	FUNC_ID_BP_RADIO_INFO,		            //掉电记忆媒体播放信息更新
	FUNC_ID_BP_ALL_INFO,			        //掉电记忆所有信息同时更新

    FUNC_ID_FIRMWARE_UPDATE      = 0x200,	
};

/*  Map ADC Channels to Pins  */

#define ADC_CHANNEL_NOT_MAP             0xFF

//1. ADC Keys
#define ADC_CHANNEL1                    CFG_ADC_CHANNEL1
#define ADC_CHANNEL2                    CFG_ADC_CHANNEL2

//2. ADC Levels(potentiometer key)
#define ADC_CHANNEL3                    CFG_ADC_CHANNEL3 
#define ADC_CHANNEL4                    CFG_ADC_CHANNEL4 
#define ADC_CHANNEL5                    CFG_ADC_CHANNEL5 
#define ADC_CHANNEL6                    CFG_ADC_CHANNEL6 
#define ADC_CHANNEL7                    CFG_ADC_CHANNEL7 
#define ADC_CHANNEL8                    CFG_ADC_CHANNEL8 
#define ADC_CHANNEL9                    CFG_ADC_CHANNEL9 
#define ADC_CHANNEL10                   CFG_ADC_CHANNEL10
#define ADC_CHANNEL11                   CFG_ADC_CHANNEL11

//3. CODE Keys
#define CODE_KEY1P_BANK                 CFG_CODE_KEY1P_BANK 
#define CODE_KEY1N_BANK                 CFG_CODE_KEY1N_BANK 
#define CODE_KEY1P_PIN                  CFG_CODE_KEY1P_PIN 
#define CODE_KEY1N_PIN                  CFG_CODE_KEY1N_PIN 

/*  Key type definition  */
#define ADC_CHANNEL_EMPTY               0x00

//ADC Keys
#define ADC_CHANNEL1_KEY                0x10
#define ADC_CHANNEL1_KEY00              (ADC_CHANNEL1_KEY | 0x00)
#define ADC_CHANNEL1_KEY01              (ADC_CHANNEL1_KEY | 0x01)
#define ADC_CHANNEL1_KEY02              (ADC_CHANNEL1_KEY | 0x02)
#define ADC_CHANNEL1_KEY03              (ADC_CHANNEL1_KEY | 0x03)
#define ADC_CHANNEL1_KEY04              (ADC_CHANNEL1_KEY | 0x04)
#define ADC_CHANNEL1_KEY05              (ADC_CHANNEL1_KEY | 0x05)
#define ADC_CHANNEL1_KEY06              (ADC_CHANNEL1_KEY | 0x06)
#define ADC_CHANNEL1_KEY07              (ADC_CHANNEL1_KEY | 0x07)
#define ADC_CHANNEL1_KEY08              (ADC_CHANNEL1_KEY | 0x08)
#define ADC_CHANNEL1_KEY09              (ADC_CHANNEL1_KEY | 0x09)  
        
#define ADC_CHANNEL2_KEY                0x20
#define ADC_CHANNEL2_KEY00              (ADC_CHANNEL2_KEY | 0x00)
#define ADC_CHANNEL2_KEY01              (ADC_CHANNEL2_KEY | 0x01)
#define ADC_CHANNEL2_KEY02              (ADC_CHANNEL2_KEY | 0x02)
#define ADC_CHANNEL2_KEY03              (ADC_CHANNEL2_KEY | 0x03)
#define ADC_CHANNEL2_KEY04              (ADC_CHANNEL2_KEY | 0x04)
#define ADC_CHANNEL2_KEY05              (ADC_CHANNEL2_KEY | 0x05)
#define ADC_CHANNEL2_KEY06              (ADC_CHANNEL2_KEY | 0x06)
#define ADC_CHANNEL2_KEY07              (ADC_CHANNEL2_KEY | 0x07)
#define ADC_CHANNEL2_KEY08              (ADC_CHANNEL2_KEY | 0x08)
#define ADC_CHANNEL2_KEY09              (ADC_CHANNEL2_KEY | 0x09)  
    
//ADC Levels(potentiometer keys)
#define ADC_CHANNEL3_LEVEL              0x30
#define ADC_CHANNEL3_LEVEL_FULL_VAL     4000  //The maximum sampling level value is determined by the hardware circuit
    
#define ADC_CHANNEL4_LEVEL              0x40
#define ADC_CHANNEL4_LEVEL_FULL_VAL     1500
    
#define ADC_CHANNEL5_LEVEL              0x50
#define ADC_CHANNEL5_LEVEL_FULL_VAL     4000
    
#define ADC_CHANNEL6_LEVEL              0x60
#define ADC_CHANNEL6_LEVEL_FULL_VAL     4000
    
#define ADC_CHANNEL7_LEVEL              0x70
#define ADC_CHANNEL7_LEVEL_FULL_VAL     1500
    
#define ADC_CHANNEL8_LEVEL              0x80
#define ADC_CHANNEL8_LEVEL_FULL_VAL     1500
    
#define ADC_CHANNEL9_LEVEL              0x90
#define ADC_CHANNEL9_LEVEL_FULL_VAL     1500
    
#define ADC_CHANNEL10_LEVEL             0xA0
#define ADC_CHANNEL10_LEVEL_FULL_VAL    1500

//UART Keys
#define    UART_KEY                     0xB0

//CODE Keys
#define    CODE_KEY1                    0xC0

#define    GPIO_KEY                     0xD0

#define GPIO_KEY00                      (GPIO_KEY | 0x00)
#define GPIO_KEY01                      (GPIO_KEY | 0x01)

#define  NO_KEY	0xffff

#define ADC_000V    00*4096/330
#define ADC_010V    10*4096/330
#define ADC_020V    20*4096/330
#define ADC_030V    30*4096/330
#define ADC_040V    40*4096/330
#define ADC_050V    50*4096/330
#define ADC_060V    60*4096/330
#define ADC_070V    70*4096/330
#define ADC_080V    80*4096/330
#define ADC_085V    85*4096/330
#define ADC_090V    90*4096/330
#define ADC_100V    100*4096/330
#define ADC_110V    110*4096/330
#define ADC_120V    120*4096/330
#define ADC_130V    130*4096/330
#define ADC_140V    140*4096/330
#define ADC_150V    150*4096/330
#define ADC_160V    160*4096/330
#define ADC_165V    165*4096/330
#define ADC_170V    170*4096/330
#define ADC_180V    180*4096/330
#define ADC_190V    190*4096/330

#define ADC_200V    200*4096/330
#define ADC_210V    210*4096/330
#define ADC_220V    220*4096/330
#define ADC_230V    230*4096/330
#define ADC_240V    240*4096/330
#define ADC_250V    250*4096/330
#define ADC_260V    260*4096/330
#define ADC_270V    270*4096/330
#define ADC_280V    280*4096/330
#define ADC_290V    290*4096/330


#define ADC_300V    300*4096/330
#define ADC_310V    310*4096/330
#define ADC_320V    320*4096/330
#define ADC_330V    330*4096/330
#define ADC_340V    340*4096/330
#define ADC_350V    350*4096/330
#define ADC_360V    360*4096/330
#define ADC_370V    370*4096/330
#define ADC_380V    380*4096/330
#define ADC_390V    390*4096/330

#define ADC_400V    400*4096/330
#define ADC_410V    410*4096/330
#define ADC_420V    420*4096/330
#define ADC_430V    430*4096/330
#define ADC_440V    440*4096/330
#define ADC_450V    450*4096/330
#define ADC_460V    460*4096/330
#define ADC_470V    470*4096/330
#define ADC_480V    480*4096/330
#define ADC_490V    490*4096/330

void KeyInit(void);

void KeyProcess(void);

void SoftPowerInit(void);

void WaitSoftKey(void);


#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__KEY_PROCESS_H__
