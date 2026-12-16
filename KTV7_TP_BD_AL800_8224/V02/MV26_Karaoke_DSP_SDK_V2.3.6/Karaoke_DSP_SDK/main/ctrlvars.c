/**
 **************************************************************************************
 * @file    ctrlvars.c
 * @brief   Control Variables Definition
 * 
 * @author  Cecilia Wang
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#include <string.h>
#include <stdint.h>
#include "debug.h"
#include "dac.h"
#include "config.h"
#include "user_config.h"
#include "audio_effect.h"
#include "ctrlvars.h"
#include "spi_flash.h"
#include "audio_effect_interface.h"
#include "timeout.h"
#include "misc.h"
#include "gpio.h"
#include "delay.h"
#include "breakpoint.h"
#include "resampler_polyphase.h"
extern const uint32_t SupportSampleRateList[13];

uint32_t StartWriteCmd;

const AUDIO_EFF_PARAMAS EFFECT_TAB[]={
	{EFFECT_MODE_HunXiang,         HunXiang,   sizeof(HunXiang),"HunXiang"},
	{EFFECT_MODE_DianYin,          DianYin,    sizeof(DianYin),"DianYin"},
	{EFFECT_MODE_MoYin,            MoYin,      sizeof(MoYin),"MoYin"},
	{EFFECT_MODE_HanMai,           HanMai,     sizeof(HanMai),"HanMai"},
	{EFFECT_MODE_NanBianNv, 	   NanBianNv,  sizeof(NanBianNv),"NanBianNv"},
	{EFFECT_MODE_NvBianNan,		   NvBianNan,  sizeof(NvBianNan),"NvBianNan"},
	{EFFECT_MODE_WaWaYin,		   WaWaYin,    sizeof(WaWaYin),"WaWaYin"},
	{EFFECT_MODE_HunXiang2,         HunXiang2,   sizeof(HunXiang2),"HunXiang2"},
	#if CFG_NOISE_REDUCTION_MODE_EN
	{EFFECT_MODE_UsbMicNS,		   UsbMicNS,   sizeof(UsbMicNS),"UsbMicNS"},
	#endif
	//----------end--------------------------//
	{0xff,                       (uint8_t *)0xffffffff, 0,"Unknow"},
};


ControlVariablesContext gCtrlVars;

const uint8_t PlateReverbRoomTab[16]={

	0,10,11,13,14,15,20,25,30,35,40,45,48,50,52,70,

};
const uint8_t ReverbRoomTab[16]={
	
	0,5,10,15,20,25,30,35,40,45,50,55,60,65,70,80,

};
	
const int16_t EchoDlyTab_16[16] =
{
    0,		10,	    50,	    100,	120,	140,	160,	180,  
    200,	210,	220,	230,	240,	260,	280,	320,
};

const int16_t DigVolTab_16[16] =
{
	0,  	332,	460,	541,	636,	748,	880,	1035,  
	1218,	1433,	1686,	1984,	2434,	2946,	3500,	4096
};


const int16_t DigVolTab_32[32] =
{
	0,		31,		36,		42,		49,		58,		67,		78,
	91,		107,	125,	147,	173,	204,	240,	282,
	332,	391,	460,	541,	636,	748,	880,	1035,
	1218,	1433,	1686,	1984,	2434,	2946,	3500,	4096
};


const int16_t Rec_Music_DigVolTab_32[32] =
{
205/*-26DB*/,230/*-25DB*/,258/*-24DB*/,289/*-23DB*/,325/*-22DB*/,365/*-21DB*/,409/*-20DB*/,459/*-19DB*/,
515/*-18DB*/,578/*-17DB*/,649/*-16DB*/,728/*-15DB*/,817/*-14DB*/,916/*-13DB*/,1028/*-12DB*/,1154/*-11DB*/,
1295/*-10DB*/,1453/*-9DB*/,1630/*-8DB*/,1829/*-7DB*/,2052/*-6DB*/,2174/*-5.5DB*/,2303/*-5DB*/,2439/*-4.5DB*/,
2584/*-4DB*/,2899/*-3DB*/,3071/*-2.5DB*/,3253/*-2DB*/,3446/*-1.5DB*/,3650/*-1DB*/,3866/*-0.5DB*/,4096/*0DB*/,

};

const int16_t Rec_Mic_DigVolTab_32[32] =
{

649/*-16DB*/,728/*-15DB*/,771/*-14.5DB*/,817/*-14DB*/,865/*-13.5DB*/,916/*-13DB*/,971/*-12.5DB*/,1028/*-12DB*/,
1089/*-11.5DB*/,1154/*-11DB*/,1222/*-10.5DB*/,1295/*-10DB*/,1372/*-9.5DB*/,1453/*-9DB*/,1539/*-8.5DB*/,1630/*-8DB*/,
1727/*-7.5DB*/,1829/*-7DB*/,1938/*-6.5DB*/,2052/*-6DB*/,2174/*-5.5DB*/,2303/*-5DB*/,2439/*-4.5DB*/,2584/*-4DB*/,
2737/*-3.5DB*/,2899/*-3DB*/,3071/*-2.5DB*/,3253/*-2DB*/,3446/*-1.5DB*/,3650/*-1DB*/,3866/*-0.5DB*/,4096/*0DB*/,


};

const int16_t DigVolTab_64[64] =
{
      0,    3,    4,    4,    5,    5,    6,    6,    7,    8,    9,   10,   12,   13,   15,   16, 
     18,   21,   23,   26,   29,   33,   36,   41,   46,   52,   58,   65,   73,   82,   92,  103, 
    115,  129,  145,  163,  183,  205,  230,  258,  290,  325,  365,  410,  459,  516,  578,  649, 
    728,  817,  917, 1029, 1154, 1295, 1453, 1630, 1829, 2052, 2303, 2584, 2899, 3253, 3650, 4095, 
};

const uint16_t DigVolTab_256[256] =
{
    0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
    0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
    0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
    0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x001,
    0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x001, 0x002, 0x002, 0x002, 0x002, 0x002, 0x002, 0x002,
    0x002, 0x002, 0x002, 0x002, 0x002, 0x002, 0x002, 0x002, 0x003, 0x003, 0x003, 0x003, 0x003, 0x003, 0x003, 0x003,
    0x003, 0x003, 0x003, 0x003, 0x004, 0x004, 0x004, 0x004, 0x004, 0x005, 0x005, 0x005, 0x006, 0x006, 0x006, 0x007,
    0x007, 0x008, 0x008, 0x009, 0x009, 0x00A, 0x00A, 0x00B, 0x00B, 0x00C, 0x00C, 0x00D, 0x00D, 0x00E, 0x00E, 0X00F,
    0x010, 0x011, 0x012, 0x013, 0x014, 0x015, 0x016, 0x017, 0x018, 0x019, 0x01a, 0x01b, 0x01d, 0x01e, 0x01f, 0x021,
    0x022, 0x023, 0x025, 0x027, 0x028, 0x02a, 0x02c, 0x02e, 0x030, 0x032, 0x034, 0x037, 0x039, 0x03c, 0x03e, 0x041,
    0x044, 0x047, 0x04a, 0x04d, 0x051, 0x054, 0x058, 0x05c, 0x060, 0x064, 0x068, 0x06d, 0x072, 0x077, 0x07c, 0x082,
    0x087, 0x08d, 0x093, 0x09a, 0x0a1, 0x0a8, 0x0af, 0x0b7, 0x0bf, 0x0c7, 0x0d0, 0x0d9, 0x0e3, 0x0ed, 0x0f8, 0x102,
    0x10e, 0x11a, 0x126, 0x133, 0x141, 0x14f, 0x15e, 0x16d, 0x17d, 0x18e, 0x1a0, 0x1b2, 0x1c5, 0x1d9, 0x1ee, 0x204,
    0x21a, 0x232, 0x24b, 0x265, 0x280, 0x29c, 0x2ba, 0x2d8, 0x2f9, 0x31a, 0x33d, 0x362, 0x388, 0x3b0, 0x3d9, 0x405,
    0x432, 0x462, 0x493, 0x4c7, 0x4fd, 0x535, 0x570, 0x5ad, 0x5ed, 0x630, 0x676, 0x6bf, 0x70b, 0x75b, 0x7ae, 0x805,
    0x85f, 0x8be, 0x921, 0x988, 0x9f3, 0xa64, 0xad9, 0xb54, 0xbd4, 0xc59, 0xce5, 0xd76, 0xe0e, 0xead, 0xf53, 0xfff
};
const uint16_t  beep_44k[16] = {
	0x6174, 0x001A, 0x0000, 0x1740,	0x2686, 0x2cD6, 0x28E2, 0x1c21,
    0x092E, 0xf4B0, 0xe3A8, 0xd9EF, 0xd9DA, 0xe393, 0xf50B, 0x0a8D,

	//0x74, 0x61, 0x1A, 0x00, 0x00, 0x00, 0x40, 0x17,	0x86, 0x26, 0xD6, 0x2C, 0xE2, 0x28, 0x21, 0x1C,
    //0x2E, 0x09, 0xB0, 0xF4, 0xA8, 0xE3, 0xEF, 0xD9, 0xDA, 0xD9, 0x93, 0xE3, 0x0B, 0xF5, 0x8D, 0x0A
};
const uint8_t AutoTuneKeyTbl[13] = {'a','A','b','B','C','d','D','e','E','F','g','G','X'};
const uint8_t AutoTuneSnapTbl[3] = {'n','u','l'};
const int16_t DeltafTable[8] = {-7,-5,-3,7,5,3,0};
const int32_t EQ_DEFAULT_TABLE[][7] =
{
	{CFG_AUDIO_EFFECT_MUSIC_EQ_EN,  CFG_AUDIO_EFFECT_MIC_PRE_EQ_EN, CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN,  CFG_AUDIO_EFFECT_MIC_ECHO_EQ_EN,  CFG_AUDIO_EFFECT_MIC_REVERB_EQ_EN, 	CFG_AUDIO_EFFECT_MIC_OUT_EQ_EN, 	CFG_AUDIO_EFFECT_REC_EQ_EN  },
	{CFG_MUSIC_EQ_COUNT,   		  	CFG_MIC_PRE_EQ_COUNT,   		CFG_MIC_BYPASS_EQ_COUNT,   			CFG_MIC_ECHO_EQ_COUNT,   		  CFG_MIC_REVERB_EQ_COUNT,   			CFG_MIC_OUT_EQ_COUNT,   		   	CFG_REC_EQ_COUNT			},        //eq count
	{CFG_MUSIC_EQ_PREGAIN,		  	CFG_MIC_PRE_EQ_PREGAIN, 		CFG_MIC_BYPASS_EQ_PREGAIN, 			CFG_MIC_ECHO_EQ_PREGAIN, 		  CFG_MIC_REVERB_EQ_PREGAIN, 			CFG_MIC_OUT_EQ_PREGAIN, 	       	CFG_REC_EQ_PREGAIN			},        //pregain
	{CFG_MUSIC_EQ_1_F0,	  		  	CFG_MIC_PRE_EQ_1_F0,			CFG_MIC_BYPASS_EQ_1_F0,				CFG_MIC_ECHO_EQ_1_F0,    		  CFG_MIC_REVERB_EQ_1_F0,				CFG_MIC_OUT_EQ_1_F0,	  		   	CFG_REC_EQ_F0				},        //idx = 1, f0
	{CFG_MUSIC_EQ_1_Q,		  	  	CFG_MIC_PRE_EQ_1_Q,				CFG_MIC_BYPASS_EQ_1_Q,				CFG_MIC_ECHO_EQ_1_Q,	  		  CFG_MIC_REVERB_EQ_1_Q, 				CFG_MIC_OUT_EQ_1_Q, 	 		   	CFG_REC_EQ_Q				},
	{CFG_MUSIC_EQ_1_GAIN,	 	  	CFG_MIC_PRE_EQ_1_GAIN,			CFG_MIC_BYPASS_EQ_1_GAIN,			CFG_MIC_ECHO_EQ_1_GAIN,  		  CFG_MIC_REVERB_EQ_1_GAIN,  			CFG_MIC_OUT_EQ_1_GAIN,    		   	CFG_REC_EQ_GAIN				},
	{CFG_MUSIC_EQ_1_TYPE,		  	CFG_MIC_PRE_EQ_1_TYPE,			CFG_MIC_BYPASS_EQ_1_TYPE,			CFG_MIC_ECHO_EQ_1_TYPE,		      CFG_MIC_REVERB_EQ_1_TYPE,				CFG_MIC_OUT_EQ_1_TYPE,			   	CFG_REC_EQ_TYPE				},
	{CFG_MUSIC_EQ_2_F0,			  	CFG_MIC_PRE_EQ_2_F0,			CFG_MIC_BYPASS_EQ_2_F0,				CFG_MIC_ECHO_EQ_2_F0,	  		  CFG_MIC_REVERB_EQ_2_F0,				CFG_MIC_OUT_EQ_2_F0, 			   	0					    	},
	{CFG_MUSIC_EQ_2_Q,			  	CFG_MIC_PRE_EQ_2_Q,				CFG_MIC_BYPASS_EQ_2_Q,				CFG_MIC_ECHO_EQ_2_Q, 	  		  CFG_MIC_REVERB_EQ_1_Q, 				CFG_MIC_OUT_EQ_2_Q,			   		0					    	},
	{CFG_MUSIC_EQ_2_GAIN,		  	CFG_MIC_PRE_EQ_2_GAIN,			CFG_MIC_BYPASS_EQ_2_GAIN,			CFG_MIC_ECHO_EQ_2_GAIN,  		  CFG_MIC_REVERB_EQ_2_GAIN,  			CFG_MIC_OUT_EQ_2_GAIN,		   		0					    	},
	{CFG_MUSIC_EQ_2_TYPE,		  	CFG_MIC_PRE_EQ_2_TYPE,			CFG_MIC_BYPASS_EQ_2_TYPE,			CFG_MIC_ECHO_EQ_2_TYPE,  		  CFG_MIC_REVERB_EQ_2_TYPE,  			CFG_MIC_OUT_EQ_2_TYPE,		   		0					    	},
	{CFG_MUSIC_EQ_3_F0,			  0,						0,						0,	  		  				0,						0, 			   				0					    },
	{CFG_MUSIC_EQ_3_Q,			  0,						0,						0, 	  		  				0, 						0,			   				0					    },
	{CFG_MUSIC_EQ_3_GAIN,		  0,						0,						0,  		  				0,  					0,		   					0					    },
	{CFG_MUSIC_EQ_3_TYPE,		  0,						0,						0,  		  				0,  					0,		   					0					    },
	{CFG_MUSIC_EQ_4_F0,			  0,						0,						0,	  		  				0,						0, 			   				0					    },
	{CFG_MUSIC_EQ_4_Q,			  0,						0,						0, 	  		  				0, 						0,			   				0					    },
	{CFG_MUSIC_EQ_4_GAIN,		  0,						0,						0,  		  				0,  					0,		   					0					    },
	{CFG_MUSIC_EQ_4_TYPE,		  0,						0,						0,  		  				0,  					0,		   					0					    },

};

const int32_t DRC_DEFAULT_TABLE[][3] =
{
	{CFG_AUDIO_EFFECT_MUSIC_DRC_EN,		CFG_AUDIO_EFFECT_MIC_DRC_EN,	CFG_AUDIO_EFFECT_REC_DRC_EN	},
	{CFG_MUSIC_DRC_MODE, 				CFG_MIC_DRC_MODE,				CFG_REC_DRC_MODE			},
	{CFG_MUSIC_DRC_CROSSOVER_FREQ, 		CFG_MIC_DRC_CROSSOVER_FREQ,		CFG_REC_DRC_CROSSOVER_FREQ	},
	{CFG_MUSIC_DRC_CROSSOVER_FQ1, 		CFG_MIC_DRC_CROSSOVER_FQ1,		CFG_REC_DRC_CROSSOVER_FQ1	},
	{CFG_MUSIC_DRC_CROSSOVER_FQ2, 		CFG_MIC_DRC_CROSSOVER_FQ2,		CFG_REC_DRC_CROSSOVER_FQ2	},
	{CFG_MUSIC_DRC_PREGAIN1, 			CFG_MIC_DRC_PREGAIN1,			CFG_REC_DRC_PREGAIN1		},
	{CFG_MUSIC_DRC_PREGAIN2, 			CFG_MIC_DRC_PREGAIN2,			CFG_REC_DRC_PREGAIN2		},
	{CFG_MUSIC_DRC_THRESHHOLD1, 		CFG_MIC_DRC_THRESHHOLD1,		CFG_REC_DRC_THRESHHOLD1		},
	{CFG_MUSIC_DRC_RATIO1, 				CFG_MIC_DRC_RATIO1,				CFG_REC_DRC_RATIO1			},
	{CFG_MUSIC_DRC_ATTACK_TIME1, 		CFG_MIC_DRC_ATTACK_TIME1,		CFG_REC_DRC_ATTACK_TIME1	},
	{CFG_MUSIC_DRC_RELEASE_TIME1, 		CFG_MIC_DRC_RELEASE_TIME1,		CFG_REC_DRC_RELEASE_TIME1	},
	{CFG_MUSIC_DRC_THRESHHOLD2, 		CFG_MIC_DRC_THRESHHOLD2,		CFG_REC_DRC_THRESHHOLD2		},
	{CFG_MUSIC_DRC_RATIO2, 				CFG_MIC_DRC_RATIO2,				CFG_REC_DRC_RATIO2			},
	{CFG_MUSIC_DRC_ATTACK_TIME2, 		CFG_MIC_DRC_ATTACK_TIME2,		CFG_REC_DRC_ATTACK_TIME2	},
	{CFG_MUSIC_DRC_RELEASE_TIME2,		CFG_MIC_DRC_RELEASE_TIME2,		CFG_REC_DRC_RELEASE_TIME2	},
	{CFG_MUSIC_DRC_THRESHHOLD3, 		CFG_MIC_DRC_THRESHHOLD3,		CFG_REC_DRC_THRESHHOLD3		},
	{CFG_MUSIC_DRC_RATIO3, 				CFG_MIC_DRC_RATIO3,				CFG_REC_DRC_RATIO3			},
	{CFG_MUSIC_DRC_ATTACK_TIME3, 		CFG_MIC_DRC_ATTACK_TIME3,		CFG_REC_DRC_ATTACK_TIME3	},
	{CFG_MUSIC_DRC_RELEASE_TIME3,		CFG_MIC_DRC_RELEASE_TIME3,		CFG_REC_DRC_RELEASE_TIME3	},
};

const int32_t EXPANDER_DEFAULT_TABLE[][2] =
{
	{CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN,		CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN	},
	{CFG_MUSIC_NOISE_SUPPRESSOR_THRESHOLD, 				CFG_MIC_NOISE_SUPPRESSOR_THRESHOLD			},
	{CFG_MUSIC_NOISE_SUPPRESSOR_RATIO, 					CFG_MIC_NOISE_SUPPRESSOR_RATIO				},
	{CFG_MUSIC_NOISE_SUPPRESSOR_ATTACK_TIME,			CFG_MIC_NOISE_SUPPRESSOR_ATTACK_TIME		},
	{CFG_MUSIC_NOISE_SUPPRESSOR_RELEASE_TIME,			CFG_MIC_NOISE_SUPPRESSOR_RELEASE_TIME		},
};

const int32_t GAIN_CONTROL_TABLE[][16] =
{
	{CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN, CFG_AUDIO_EFFECT_MIC_BYPASS_GAIN_CONTROL_EN, CFG_AUDIO_EFFECT_MIC_ECHO_GAIN_CONTROL_EN, CFG_AUDIO_EFFECT_MIC_REVERB_GAIN_CONTROL_EN, CFG_AUDIO_EFFECT_MIC_OUT_GAIN_CONTROL_EN, CFG_AUDIO_EFFECT_REC_BYPASS_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REC_EFFECT_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REC_AUX_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REC_REMIND_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REMIND_KEY_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_REMIND_EFFECT_GAIN_CONTROL_EN,		CFG_AUDIO_EFFECT_I2S0_IN_GAIN_CONTROL_EN,	CFG_AUDIO_EFFECT_I2S1_IN_GAIN_CONTROL_EN,		CFG_AUDIO_EFFECT_USB_IN_GAIN_CONTROL_EN,		CFG_AUDIO_EFFECT_SPDIF_IN_GAIN_CONTROL_EN},
	{CFG_AUDIO_EFFECT_AUX_PREGAIN_MUTE,    CFG_AUDIO_EFFECT_MIC_BYPASS_PREGAIN_MUTE,    CFG_AUDIO_EFFECT_MIC_ECHO_MUTE,    		   CFG_AUDIO_EFFECT_MIC_REVERB_PREGAIN_MUTE,    CFG_AUDIO_EFFECT_MIC_OUT_PREGAIN_MUTE,    CFG_AUDIO_EFFECT_REC_BYPASS_PREGAIN_MUTE, 	CFG_AUDIO_EFFECT_REC_EFFECT_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_REC_AUX_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_REC_REMIND_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_REC_OUT_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_REMIND_KEY_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_REMIND_EFFECT_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_I2S0_IN_PREGAIN_MUTE,		CFG_AUDIO_EFFECT_I2S1_IN_PREGAIN_MUTE,			CFG_AUDIO_EFFECT_USB_IN_PREGAIN_MUTE,			CFG_AUDIO_EFFECT_SPDIF_IN_PREGAIN_MUTE},
	{CFG_AUDIO_EFFECT_AUX_PREGAIN,         CFG_AUDIO_EFFECT_MIC_BYPASS_PREGAIN,         CFG_AUDIO_EFFECT_MIC_ECHO_PREGAIN,         CFG_AUDIO_EFFECT_MIC_REVERB_PREGAIN,         CFG_AUDIO_EFFECT_MIC_OUT_PREGAIN,         CFG_AUDIO_EFFECT_REC_BYPASS_PREGAIN,			CFG_AUDIO_EFFECT_REC_EFFECT_PREGAIN,			CFG_AUDIO_EFFECT_REC_AUX_PREGAIN,			CFG_AUDIO_EFFECT_REC_REMIND_PREGAIN,			CFG_AUDIO_EFFECT_REC_OUT_PREGAIN,			CFG_AUDIO_EFFECT_REMIND_KEY_PREGAIN,			CFG_AUDIO_EFFECT_REMIND_EFFECT_PREGAIN,				CFG_AUDIO_EFFECT_I2S0_IN_PREGAIN,			CFG_AUDIO_EFFECT_I2S1_IN_PREGAIN,				CFG_AUDIO_EFFECT_USB_IN_PREGAIN,				CFG_AUDIO_EFFECT_SPDIF_IN_PREGAIN},
	{CFG_AUDIO_EFFECT_AUX_CHANNEL,         CFG_AUDIO_EFFECT_MIC_BYPASS_CHANNEL,         CFG_AUDIO_EFFECT_MIC_ECHO_CHANNEL,         CFG_AUDIO_EFFECT_MIC_REVERB_CHANNEL,         CFG_AUDIO_EFFECT_MIC_OUT_CHANNEL,         CFG_AUDIO_EFFECT_REC_BYPASS_CHANNEL,			CFG_AUDIO_EFFECT_REC_EFFECT_CHANNEL,			CFG_AUDIO_EFFECT_REC_AUX_CHANNEL,			CFG_AUDIO_EFFECT_REC_REMIND_CHANNEL,			CFG_AUDIO_EFFECT_REC_OUT_CHANNEL,			CFG_AUDIO_EFFECT_REMIND_KEY_CHANNEL,			CFG_AUDIO_EFFECT_REMIND_EFFECT_CHANNEL,				CFG_AUDIO_EFFECT_I2S0_IN_CHANNEL,			CFG_AUDIO_EFFECT_I2S1_IN_CHANNEL,				CFG_AUDIO_EFFECT_USB_IN_CHANNEL,				CFG_AUDIO_EFFECT_SPDIF_IN_CHANNEL},
};

const int16_t BassTrebGainTable[MAX_ADCLEVL_STEP] =
{
	0xF100, //-15dB
	0xF200, //-14dB
	0xF300, //-13dB
	0xf400, //-12dB
	0xf500, //-11dB
	0xf600, //-10dB
	0xf700, //-9dB
	0xf800, //-8dB
	0xf900, //-7dB
	0xfa00, //-6dB
	0xfb00, //-5dB
	0xfc00, //-4dB
	0xfd00, //-3dB
	0xfe00, //-2dB
	0xff00, //-1dB
	0x0000, //+0dB

#if 0    
    0xf400, //-12dB
    0xf500, //-11dB
    0xf600, //-10dB
    0xf700, //-9dB
    0xf800, //-8dB
    0xf900, //-7dB
    0xfa00, //-6dB
    0xfb00, //-5dB
    0xfc00, //-4dB
    0xfd00, //-3dB
    0xfe00, //-2dB
    0xff00, //-1dB
    0x0000, //+0dB
    0x0100, //+1dB
    0x0200, //+2dB
    0x0300, //+3dB
    0x0400, //+4dB
    0x0500, //+5dB
    0x0600, //+6dB
    0x0700, //+7dB
    0x0800, //+8dB
    0x0900, //+9dB
    0x0a00, //+10dB
    0x0b00, //+11dB
    0x0c00, //+12dB 
#endif
};

EQUnit *eq_unit_aggregate[7] 					=  {&gCtrlVars.music_eq_unit, &gCtrlVars.mic_pre_eq_unit,  &gCtrlVars.mic_bypass_eq_unit, &gCtrlVars.mic_echo_eq_unit,
									   	   	   		&gCtrlVars.mic_reverb_eq_unit, &gCtrlVars.mic_out_eq_unit, &gCtrlVars.rec_eq_unit};
DRCUnit *drc_unit_aggregate[3]					=  {&gCtrlVars.music_drc_unit, &gCtrlVars.mic_drc_unit,	&gCtrlVars.rec_drc_unit};
ExpanderUnit *expander_unit_aggregate[2]  		=  {&gCtrlVars.music_expander_unit, &gCtrlVars.mic_expander_unit};

EQFilterParams *eq_param_aggregate[7] 			=  {eq1_filter_buf, eq2_filter_buf, eq3_filter_buf,
													eq4_filter_buf, eq5_filter_buf, eq6_filter_buf, eq7_filter_buf};

GainControlUnit *gain_unit_aggregate[16]		= {&gCtrlVars.aux_gain_control_unit, &gCtrlVars.mic_bypass_gain_control_unit, &gCtrlVars.mic_echo_control_unit,
												   &gCtrlVars.mic_reverb_gain_control_unit, &gCtrlVars.mic_out_gain_control_unit, &gCtrlVars.rec_bypass_gain_control_unit,
												   &gCtrlVars.rec_effect_gain_control_unit,	&gCtrlVars.rec_aux_gain_control_unit, &gCtrlVars.rec_remind_gain_control_unit,
												   &gCtrlVars.rec_out_gain_control_unit, &gCtrlVars.remind_key_gain_control_unit, &gCtrlVars.remind_effect_gain_control_unit,
												   &gCtrlVars.i2s0_gain_control_unit,&gCtrlVars.i2s1_gain_control_unit,&gCtrlVars.usb_gain_control_unit,&gCtrlVars.spdif_gain_control_unit};
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
EQFilterParams *eq_drc_filter_buf[2] =  {
		eq_drc_1_filter_buf,
		eq_drc_2_filter_buf,
};

EQ_DRCUnit *eq_drc_unit[2] =  {
		  &gCtrlVars.music_eq_drc_unit,
		  &gCtrlVars.rec_eq_drc_unit,
};

#endif
/*
****************************************************************
* 系统变量初始化
*
*
****************************************************************
*/
void CtrlVarsInit(void)
{
    uint32_t i, j;
	#if CFG_FUNC_BREAKPOINT_EN
	BP_SYS_INFO *pBpSysInfo;
	#endif
	
    memset(&gCtrlVars,  0, sizeof(gCtrlVars));

    DBG("[SYS]: Loading control vars as default\n");

	DefaultParamgsInit();

    gCtrlVars.SyncWord                  = CTRL_VARS_SYNC_WORD;
    gCtrlVars.Version                   = CFG_SDK_MAJOR_VERSION << 24 | CFG_SDK_MINOR_VERSION << 16 | CFG_SDK_PATCH_VERSION << 8;
    gCtrlVars.VarsSize                  = sizeof(ControlVariablesContext);
    gCtrlVars.CrcValue                  = 0;
    gCtrlVars.SamplesPerFrame           = CFG_MIN_SAMPLES_PER_FRAME;
	
    gCtrlVars.RemindSoundAddr           = 0;
    gCtrlVars.RemindSoundSize           = 0;
    gCtrlVars.remind_dig_vol            = CFG_REMIND_VOLUME;
	
    //samples and  clk
    gCtrlVars.sample_rate				= CFG_SAMPLE_RATE;
    gCtrlVars.mclk_source				= CFG_MCLK_MODE_SEL;

	//adc channel number
    gCtrlVars.adc_line_channel_num		= CFG_ADC_LINE_CHANNEL_NUM;
    gCtrlVars.adc_mic_channel_num	    = CFG_ADC_MIC_CHANNEL_NUM;

    //audio effect
    gCtrlVars.music_delay_unit.ct			 	 = NULL;
	gCtrlVars.music_delay_unit.s_buf			 = NULL;
    gCtrlVars.music_delay_unit.enable     		 = CFG_AUDIO_EFFECT_MUSIC_DELAY_EN;
	gCtrlVars.music_delay_unit.delay		     = CFG_MUSIC_PCM_DELAY;
	gCtrlVars.music_delay_unit.delay_samples 	 = gCtrlVars.music_delay_unit.delay*gCtrlVars.sample_rate/1000;
	gCtrlVars.music_delay_unit.max_delay		 = CFG_MUSIC_PCM_DELAY;
	gCtrlVars.music_delay_unit.max_delay_samples = gCtrlVars.music_delay_unit.max_delay*gCtrlVars.sample_rate/1000;
	gCtrlVars.music_delay_unit.high_quality 	 =  0;

    #if CFG_AUDIO_EFFECT_MIC_AEC_EN
	gCtrlVars.mic_aec_unit.ct          			 = NULL;
	gCtrlVars.mic_aec_unit.enable      			 = CFG_AUDIO_EFFECT_MIC_AEC_EN;
	gCtrlVars.mic_aec_unit.es_level    			 = CFG_MIC_AEC_ES_LEVEL;
	gCtrlVars.mic_aec_unit.ns_level     		 = CFG_MIC_AEC_NS_LEVEL;
	#endif
	
	gCtrlVars.music_exciter_unit.ct				 = NULL;
	gCtrlVars.music_exciter_unit.enable 		 = CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN;
	gCtrlVars.music_exciter_unit.f_cut  		 = CFG_MUSIC_EXCITER_FCUT;
	gCtrlVars.music_exciter_unit.dry    		 = CFG_MUSIC_EXCITER_DRY;
	gCtrlVars.music_exciter_unit.wet    		 = CFG_MUSIC_EXCITER_WET;
	
	gCtrlVars.auto_tune_unit.ct					 = NULL;
	gCtrlVars.auto_tune_unit.enable				 = CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN;
	gCtrlVars.auto_tune_unit.key				 = CFG_MIC_AUTO_TUNE_KEY > 12? AutoTuneKeyTbl[12] : AutoTuneKeyTbl[CFG_MIC_AUTO_TUNE_KEY];
	gCtrlVars.auto_tune_unit.snap_mode  		 = CFG_MIC_AUTO_TUNE_SNAP > 2? AutoTuneSnapTbl[2] : AutoTuneSnapTbl[CFG_MIC_AUTO_TUNE_SNAP];
    gCtrlVars.auto_tune_unit.pitch_accuracy      = 0;
	
	gCtrlVars.echo_unit.ct						 = NULL;
	gCtrlVars.echo_unit.enable					 = CFG_AUDIO_EFFECT_MIC_ECHO_EN;
	gCtrlVars.echo_unit.attenuation     		 = CFG_MIC_ECHO_ATTENUATION;
	gCtrlVars.echo_unit.delay			         = CFG_MIC_ECHO_DELAY;
	gCtrlVars.echo_unit.max_delay			     = 1000;
	gCtrlVars.echo_unit.delay_samples 		     = gCtrlVars.echo_unit.delay * gCtrlVars.sample_rate / 1000;
	gCtrlVars.echo_unit.max_delay_samples        = gCtrlVars.echo_unit.max_delay*gCtrlVars.sample_rate/1000;
	gCtrlVars.echo_unit.direct_sound 			 = CFG_MIC_ECHO_DIRECT_SND_EN;
	gCtrlVars.echo_unit.fc 						 = CFG_MIC_ECHO_CUTOFF_FREQ;
	gCtrlVars.echo_unit.s_buf					 = NULL;

	gCtrlVars.pitch_shifter_unit.ct		         = NULL;
	gCtrlVars.pitch_shifter_unit.enable          = CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN;	
	gCtrlVars.pitch_shifter_unit.semitone_steps  = CFG_MIC_PITCH_SHIFTER_SEMITONE_STEP;

	gCtrlVars.pitch_shifter_pro_unit.ct		     = NULL;
	gCtrlVars.pitch_shifter_pro_unit.enable      = CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN;	
	gCtrlVars.pitch_shifter_pro_unit.semitone_steps = CFG_MUSIC_PITCH_SHIFTER_PRO_SEMITONE_STEP;
	
	gCtrlVars.voice_changer_unit.ct		         = NULL;
	gCtrlVars.voice_changer_unit.enable          = CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN;
	gCtrlVars.voice_changer_unit.formant_ratio 	 = CFG_MIC_VOICE_CHANGER_FORMANT_RATIO;
	gCtrlVars.voice_changer_unit.pitch_ratio	 = CFG_MIC_VOICE_CHANGER_PITCH_RATIO;

	gCtrlVars.voice_changer_pro_unit.ct	         = NULL;
	gCtrlVars.voice_changer_pro_unit.enable      = CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN;
	gCtrlVars.voice_changer_pro_unit.formant_ratio = CFG_MIC_VOICE_CHANGER_PRO_FORMANT_RATIO;
	gCtrlVars.voice_changer_pro_unit.pitch_ratio = CFG_MIC_VOICE_CHANGER_PRO_PITCH_RATIO;
	
	gCtrlVars.reverb_unit.ct					 = NULL;
	gCtrlVars.reverb_unit.enable 				 = CFG_AUDIO_EFFECT_MIC_REVERB_EN;
	gCtrlVars.reverb_unit.damping_scale 		 = CFG_MIC_REVERB_DAMPING;
	gCtrlVars.reverb_unit.dry_scale				 = CFG_MIC_REVERB_DRY_SCALE;
	gCtrlVars.reverb_unit.roomsize_scale		 = CFG_MIC_REVERB_ROOM_SIZE;
	gCtrlVars.reverb_unit.wet_scale 			 = CFG_MIC_REVERB_WET_SCALE;
	gCtrlVars.reverb_unit.width_scale 			 = CFG_MIC_REVERB_WIDTH_SCALE;

    gCtrlVars.plate_reverb_unit.ct      		 = NULL;
	gCtrlVars.plate_reverb_unit.enable  		 = CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN;
	gCtrlVars.plate_reverb_unit.highcut_freq 	 = CFG_MIC_PLATEREVERB_HIGHCUT_FREQ;
	gCtrlVars.plate_reverb_unit.modulation_en    = CFG_MIC_PLATEREVERB_MODULATION_EN;
	gCtrlVars.plate_reverb_unit.predelay         = CFG_MIC_PLATEREVERB_PREDELAY;
	gCtrlVars.plate_reverb_unit.diffusion        = CFG_MIC_PLATEREVERB_DIFFUSION;
	gCtrlVars.plate_reverb_unit.decay            = CFG_MIC_PLATEREVERB_DECAY;
	gCtrlVars.plate_reverb_unit.damping          = CFG_MIC_PLATEREVERB_DAMPING;
	gCtrlVars.plate_reverb_unit.wetdrymix        = CFG_MIC_PLATEREVERB_WETDRYMIX;
	
	gCtrlVars.reverb_pro_unit.enable	  		 =  1;
	gCtrlVars.reverb_pro_unit.dry		 		 = -10;
	gCtrlVars.reverb_pro_unit.wet		 		 =  0;
	gCtrlVars.reverb_pro_unit.erwet 	  		 = -9;
	gCtrlVars.reverb_pro_unit.erfactor	   		 =  160;
	gCtrlVars.reverb_pro_unit.erwidth	 	     =  70;
	gCtrlVars.reverb_pro_unit.ertolate	  		 =  40;
	gCtrlVars.reverb_pro_unit.rt60		  		 =  3200;
	gCtrlVars.reverb_pro_unit.delay 	   		 =  20;
	gCtrlVars.reverb_pro_unit.width 	   		 =  100;
	gCtrlVars.reverb_pro_unit.wander	   		 =  35;
	gCtrlVars.reverb_pro_unit.spin		   		 =  70;
	gCtrlVars.reverb_pro_unit.inputlpf	   		 =  17000;
	gCtrlVars.reverb_pro_unit.damplpf	   		 =  7000;
	gCtrlVars.reverb_pro_unit.basslpf	   		 =  500;
	gCtrlVars.reverb_pro_unit.bassb 	   		 =  15;
	gCtrlVars.reverb_pro_unit.outputlpf    		 =  10000;
     
    gCtrlVars.freq_shifter_unit.ct       		 = NULL;
	gCtrlVars.freq_shifter_unit.enable   		 = CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN;
	gCtrlVars.freq_shifter_unit.deltaf   		 = CFG_FREQ_SHIFT_HZ;
    #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	gCtrlVars.freq_shifter_fine_unit.enable          = 0;
    gCtrlVars.freq_shifter_fine_unit.ct       		 = NULL;
	gCtrlVars.freq_shifter_fine_unit.deltaf   		 = 666;
    #endif
	gCtrlVars.freq_shifter_unit.fade_step 		 = 0;
	gCtrlVars.freq_shifter_unit.auto_on_flag 	 = 0;

	gCtrlVars.howling_dector_unit.ct             = NULL;
	gCtrlVars.howling_dector_unit.enable         = CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN;
	gCtrlVars.howling_dector_unit.suppression_mode = CFG_HOWLING_MODE;

	gCtrlVars.howling_dector_fine_unit.ct             = NULL;
	gCtrlVars.howling_dector_fine_unit.enable         = 0;
	gCtrlVars.howling_dector_fine_unit.q_min          = 256;
	gCtrlVars.howling_dector_fine_unit.q_max          = 256;

	gCtrlVars.vocal_cut_unit.ct          		 = NULL;
	gCtrlVars.vocal_cut_unit.enable      		 = CFG_AUDIO_EFFECT_VOCAL_CUT_EN;
	gCtrlVars.vocal_cut_unit.wetdrymix   		 = CFG_MUSIC_VOCALCUT_WETDRYMIX;
	gCtrlVars.vocal_cut_unit.vocal_cut_en        = 1;

	gCtrlVars.vocal_remove_unit.ct               = NULL;
	gCtrlVars.vocal_remove_unit.enable           = CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN;
	gCtrlVars.vocal_remove_unit.lower_freq       = CFG_MUSIC_VOCALREMOVE_LOW_FREQ;
	gCtrlVars.vocal_remove_unit.higher_freq      = CFG_MUSIC_VOCALREMOVE_HIGH_FREQ;
	gCtrlVars.vocal_remove_unit.step_size        = CFG_MUSIC_VOCALREMOVE_STEP_SIZE;
	gCtrlVars.vocal_remove_unit.vocal_remove_en  = 1;
	
    gCtrlVars.music_threed_unit.ct               = NULL;
	gCtrlVars.music_threed_unit.enable           = CFG_AUDIO_EFFECT_MUSIC_3D_EN;
	gCtrlVars.music_threed_unit.intensity        = CFG_MUSIC_PARAM_3D_DEPTH;
	gCtrlVars.music_threed_unit.three_d_en       = 1;

	gCtrlVars.music_vb_unit.enable               = CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN;
	gCtrlVars.music_vb_unit.enhanced             = CFG_MUSIC_PARAM_VB_ENHANCED;
	gCtrlVars.music_vb_unit.intensity            = CFG_MUSIC_PARAM_VB_INTENSITY;
    gCtrlVars.music_vb_unit.f_cut                = CFG_MUSIC_PARAM_VB_CUTOFF_FREQ;
	gCtrlVars.music_vb_unit.vb_en                = 1;

	gCtrlVars.music_vb_classic_unit.enable       = CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN;
	gCtrlVars.music_vb_classic_unit.intensity    = CFG_MUSIC_PARAM_VB_CLASSIC_INTENSITY;
    gCtrlVars.music_vb_classic_unit.f_cut        = CFG_MUSIC_PARAM_VB_CLASSIC_CUTOFF_FREQ;
	gCtrlVars.music_vb_classic_unit.vb_en        = 1;

	gCtrlVars.chorus_unit.enable                 = CFG_AUDIO_EFFECT_CHORUS_EN;
	gCtrlVars.chorus_unit.delay_length           = CFG_CHORUS_DELAY_LENGTH;
	gCtrlVars.chorus_unit.mod_depth              = CFG_CHORUS_MODULATION_DEPTH;
	gCtrlVars.chorus_unit.mod_rate               = CFG_CHORUS_MODULATION_RATE;
	gCtrlVars.chorus_unit.feedback               = CFG_CHORUS_FEEDBACK;
	gCtrlVars.chorus_unit.dry                    = CFG_CHORUS_DRY;
	gCtrlVars.chorus_unit.wet                    = CFG_CHORUS_WET;
	
    #if CFG_AUDIO_EFFECT_NS_2MIC_EN
	gCtrlVars.ns_2mic_unit.enable				 = 1;
	gCtrlVars.ns_2mic_unit.ns_level				 = CFG_NS_2MIC_NS_LEVEL;
	gCtrlVars.ns_2mic_unit.es_level				 = CFG_NS_2MIC_ES_LEVEL;
	gCtrlVars.ns_2mic_unit.mic_num				 = CFG_NS_2MIC_MIC_NUM;
    #endif
	
	#if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN
	gCtrlVars.mic_blue_ns_unit.ct_128=NULL;
	gCtrlVars.mic_blue_ns_unit.ct_256=NULL;
	gCtrlVars.mic_blue_ns_unit.ct_512=NULL;
	gCtrlVars.mic_blue_ns_unit.block_size = 128;
	gCtrlVars.mic_blue_ns_unit.enable = 0;
	gCtrlVars.mic_blue_ns_unit.ns_level = 5;
	#endif
	#if CFG_AUDIO_EFFECT_PINGPONG_EN
	gCtrlVars.ping_pong_unit.enable	  		    =  0;
	gCtrlVars.ping_pong_unit.attenuation        =  8192;
	gCtrlVars.ping_pong_unit.delay		        =  1000;
	gCtrlVars.ping_pong_unit.delay_samples      =  gCtrlVars.ping_pong_unit.delay*gCtrlVars.sample_rate/1000;
	gCtrlVars.ping_pong_unit.high_quality 	    =  0;
	gCtrlVars.ping_pong_unit.wetdrymix	   		=  50;//0-100
	gCtrlVars.ping_pong_unit.max_delay		    =  1000;
	gCtrlVars.ping_pong_unit.max_delay_samples  =  gCtrlVars.ping_pong_unit.max_delay*gCtrlVars.sample_rate/1000;///1000MS = 1000*44.1	
    #endif
	
	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
    gCtrlVars.auto_wah_unit.ct                  = NULL;
	gCtrlVars.auto_wah_unit.enable	  	        =  0;
	gCtrlVars.auto_wah_unit.modulation_rate     =  1;
	gCtrlVars.auto_wah_unit.min_frequency       =  100;
	gCtrlVars.auto_wah_unit.max_frequency       =  1000;
	gCtrlVars.auto_wah_unit.depth	   		    =  50;//0-100
	gCtrlVars.auto_wah_unit.dry                 =  50;
	gCtrlVars.auto_wah_unit.wet                 =  50;
    #endif

	gCtrlVars.phase_control_unit.enable          = CFG_AUDIO_EFFECT_PHASE_EN;
    gCtrlVars.phase_control_unit.phase_difference = 0;
	gCtrlVars.phase_control_unit.channel         = 1;

	
	for(i = 0; i < sizeof(expander_unit_aggregate)/sizeof(expander_unit_aggregate[0]); i++)
	{
		expander_unit_aggregate[i]->ct			= NULL;
		expander_unit_aggregate[i]->enable 		= EXPANDER_DEFAULT_TABLE[0][i];
		expander_unit_aggregate[i]->attack_time = EXPANDER_DEFAULT_TABLE[3][i];
		expander_unit_aggregate[i]->ratio		= EXPANDER_DEFAULT_TABLE[2][i];
		expander_unit_aggregate[i]->release_time= EXPANDER_DEFAULT_TABLE[4][i];
		expander_unit_aggregate[i]->threshold   = EXPANDER_DEFAULT_TABLE[1][i];
	}

	for(i = 0; i < sizeof(drc_unit_aggregate)/sizeof(drc_unit_aggregate[0]); i++)
	{
		drc_unit_aggregate[i]->ct			= NULL;

		drc_unit_aggregate[i]->enable		= DRC_DEFAULT_TABLE[0][i];
		drc_unit_aggregate[i]->mode         = 0;//full
		drc_unit_aggregate[i]->cf_type      = 1;//b1
		drc_unit_aggregate[i]->q_l          = 724;//
		drc_unit_aggregate[i]->q_h          = 724;//
		drc_unit_aggregate[i]->fc[0]        = 300;//
		drc_unit_aggregate[i]->fc[1]        = 2000;//
		drc_unit_aggregate[i]->threshold[0] = 0;
		drc_unit_aggregate[i]->threshold[1] = 0;
		drc_unit_aggregate[i]->threshold[2] = 0;
		drc_unit_aggregate[i]->threshold[3] = 0;
		drc_unit_aggregate[i]->ratio[0]     = 100;
		drc_unit_aggregate[i]->ratio[1]     = 100;
		drc_unit_aggregate[i]->ratio[2]     = 100;
		drc_unit_aggregate[i]->ratio[3]     = 100;
		drc_unit_aggregate[i]->attack[0]    = 100;
		drc_unit_aggregate[i]->attack[1]    = 100;
		drc_unit_aggregate[i]->attack[2]    = 100;
		drc_unit_aggregate[i]->attack[3]    = 100;
		drc_unit_aggregate[i]->release[0]   = 1;
		drc_unit_aggregate[i]->release[1]   = 1;
		drc_unit_aggregate[i]->release[2]   = 1;
		drc_unit_aggregate[i]->release[3]   = 1;
		drc_unit_aggregate[i]->pregain[0]   = 4096;
		drc_unit_aggregate[i]->pregain[1]   = 4096;
		drc_unit_aggregate[i]->pregain[2]   = 4096;
		drc_unit_aggregate[i]->pregain[3]   = 4096;

	}

	for(i = 0; i < sizeof(eq_unit_aggregate)/sizeof(eq_unit_aggregate[0]); i++)
	{
		eq_unit_aggregate[i]->ct			= NULL;
		eq_unit_aggregate[i]->enable		= EQ_DEFAULT_TABLE[0][i];
		eq_unit_aggregate[i]->filter_count  = EQ_DEFAULT_TABLE[1][i];
		eq_unit_aggregate[i]->pregain		= EQ_DEFAULT_TABLE[2][i];
		eq_unit_aggregate[i]->filter_params = eq_param_aggregate[i];

		for(j = 0; j < eq_unit_aggregate[i]->filter_count; j++)
		{
			eq_unit_aggregate[i]->eq_params[j].enable			= 1;
			eq_unit_aggregate[i]->eq_params[j].f0				= EQ_DEFAULT_TABLE[3 + j *4][i];
			eq_unit_aggregate[i]->eq_params[j].Q				= EQ_DEFAULT_TABLE[4 + j *4][i];
			eq_unit_aggregate[i]->eq_params[j].gain				= EQ_DEFAULT_TABLE[5 + j *4][i];
			eq_unit_aggregate[i]->eq_params[j].type				= EQ_DEFAULT_TABLE[6 + j *4][i];

			(eq_unit_aggregate[i]->filter_params + j)->f0		= EQ_DEFAULT_TABLE[3 + j *4][i];
			(eq_unit_aggregate[i]->filter_params + j)->Q		= EQ_DEFAULT_TABLE[4 + j *4][i];
			(eq_unit_aggregate[i]->filter_params + j)->gain		= EQ_DEFAULT_TABLE[5 + j *4][i];
			(eq_unit_aggregate[i]->filter_params + j)->type		= EQ_DEFAULT_TABLE[6 + j *4][i];
		}
	}


	//gain control
	for(i = 0; i < sizeof(gain_unit_aggregate)/sizeof(gain_unit_aggregate[0]); i++)
	{
		gain_unit_aggregate[i]->enable				= GAIN_CONTROL_TABLE[0][i];
		gain_unit_aggregate[i]->mute				= GAIN_CONTROL_TABLE[1][i];
		gain_unit_aggregate[i]->gain				= GAIN_CONTROL_TABLE[2][i];
		gain_unit_aggregate[i]->channel				= GAIN_CONTROL_TABLE[3][i];
	}		

		gCtrlVars.user_rec_out_gain_control_unit.enable = 1;
		gCtrlVars.user_rec_out_gain_control_unit.mute = 0;
		gCtrlVars.user_rec_out_gain_control_unit.channel = 1;

		gCtrlVars.user_rec_bypass_gain_control_unit.enable = 1;
		gCtrlVars.user_rec_bypass_gain_control_unit.mute = 0;
		gCtrlVars.user_rec_bypass_gain_control_unit.channel = 2;

		gCtrlVars.user_rec_effect_gain_control_unit.enable = 1;
		gCtrlVars.user_rec_effect_gain_control_unit.mute = 0;
		gCtrlVars.user_rec_effect_gain_control_unit.channel = 2;

		gCtrlVars.user_rec_mic_gain_control_unit.enable = 1;
		gCtrlVars.user_rec_mic_gain_control_unit.mute = 0;
		gCtrlVars.user_rec_mic_gain_control_unit.channel = 2;

		gCtrlVars.user_rec_music_gain_control_unit.enable = 1;
		gCtrlVars.user_rec_music_gain_control_unit.mute = 0;
		gCtrlVars.user_rec_music_gain_control_unit.channel = 2;


    #if CFG_REMINDSOUND_EN 
    #if CFG_REMINDSOUND_VOLUME
    gCtrlVars.remind_key_gain_control_unit.enable   = 1;
    gCtrlVars.remind_key_gain_control_unit.mute	    = 0;
    gCtrlVars.remind_key_gain_control_unit.gain	    = DigVolTab_32[CFG_REMINDSOUND_VOLUME];
    #endif
	#endif

	#if CFG_SHUNNING_EN
	gCtrlVars.aux_out_dyn_gain 		= gCtrlVars.aux_gain_control_unit.gain;
	#if CFG_REMINDSOUND_EN
	gCtrlVars.remind_out_dyn_gain 	= gCtrlVars.remind_effect_gain_control_unit.gain;
	#endif
    #endif
	
    //user var 
    gCtrlVars.mic_vol               = MAX_MIC_DIG_STEP;
	gCtrlVars.aux_gain              = MAX_MIC_DIG_STEP;
	gCtrlVars.rec_gain              = MAX_MIC_DIG_STEP;
	#if CFG_NOISE_REDUCTION_MODE_EN
	gCtrlVars.EffectMode            = EFFECT_MODE_UsbMicNS;
	#else
	gCtrlVars.EffectMode            = EFFECT_MODE_HunXiang;
	#endif
    gCtrlVars.crypto_en             = CFG_COMMUNICATION_CRYPTO;//////通讯加密允许?????
	gCtrlVars.password              = CFG_COMMUNICATION_PASSWORD;

	gCtrlVars.debug_effect          = CFG_DEBUG_EFFECT_EN;
	if(gCtrlVars.debug_effect)      gCtrlVars.EffectMode = 0;/////调试用
	gCtrlVars.ShunningMode          = TRUE;
	gCtrlVars.MicOnlin              = TRUE;
    gCtrlVars.Mic2Onlin             = TRUE;
	gCtrlVars.Mic3Onlin             = FALSE;
	gCtrlVars.MicSegment            = 0;////default 0 line
    gCtrlVars.EarPhoneOnlin         = FALSE;
	gCtrlVars.LineInOnlin 			= TRUE;
	gCtrlVars.EarReturn             = FALSE;//////耳返功能标志
	gCtrlVars.UsbRevTimerout        = 0;
	gCtrlVars.RemaindTimerout       = 0;
	gCtrlVars.play_sound_f          = 0;
	gCtrlVars.init_param            = 0;
	gCtrlVars.music_ana_channel     = MUSIC_ANA_CHAN_LINE1;
	gCtrlVars.ReverbRoom            = MAX_ADCLEVL_STEP-1;
	gCtrlVars.BassGain 		        = 7;
	gCtrlVars.TrebGain 		        = 7;
	gCtrlVars.MidGain				= 7;
    gCtrlVars.AutoTuneStep          = 0;
    gCtrlVars.init_one_digital      = 1;
    gCtrlVars.fade_ctl              = 0x00;/////MIC 音量淡入淡出，避免噪声
    gCtrlVars.Fade_gain_control_unit.enable = 0;
    gCtrlVars.Fade_gain_control_unit.mute   = 0;
    #if !CFG_INT_MODE_EN
	gCtrlVars.CodeKey = 0; 
	#endif	
	gCtrlVars.music_channel   		= MUSIC_INPUT_TYPE_LINEIN3;
	#if CFG_HDMI_IN_EN
	gCtrlVars.hdmi_sleep_flag 		= 1;
	gCtrlVars.music_channel   		= MUSIC_INPUT_TYPE_HDMI;
	#endif
	gCtrlVars.music_vol       		= MAX_MUSIC_DIG_STEP;		
	gCtrlVars.mute_on         		= 0;
	#if CFG_EQ_MODE_SET_EN
	gCtrlVars.EqMode                = EQ_MODE_FLAT;
	#endif
	
	#if CFG_FUNC_BREAKPOINT_EN
	BP_LoadInfo();
	pBpSysInfo = (BP_SYS_INFO *)BP_GetInfo(BP_SYS_INFO_TYPE);
	gCtrlVars.EffectMode = pBpSysInfo->EffectMode;
	if((gCtrlVars.EffectMode > EFFECT_MODE_NvBianNan) || (gCtrlVars.EffectMode <= 10))
	{
		gCtrlVars.EffectMode = EFFECT_MODE_HunXiang;
	}
	gCtrlVars.mic_vol = pBpSysInfo->mic_vol;
	if((gCtrlVars.mic_vol > MAX_MIC_DIG_STEP) || (gCtrlVars.mic_vol <= 0))
	{
		gCtrlVars.mic_vol = MAX_MIC_DIG_STEP;
	}
    #if CFG_EQ_MODE_SET_EN
	gCtrlVars.EqMode = pBpSysInfo->EqMode;
	if(gCtrlVars.EqMode > EQ_MODE_VOCAL_BOOST)
	{
		gCtrlVars.EqMode = EQ_MODE_FLAT;
	}
	#endif
	gCtrlVars.ReverbRoom = pBpSysInfo->ReverbRoom;
    if((gCtrlVars.ReverbRoom > MAX_MIC_DIG_STEP) || (gCtrlVars.ReverbRoom <= 0))
	{
		gCtrlVars.ReverbRoom = MAX_MIC_DIG_STEP;
	}
    gCtrlVars.BassGain = pBpSysInfo->BassGain;
    if((gCtrlVars.BassGain > MAX_MIC_DIG_STEP) || (gCtrlVars.BassGain <= 0))
	{
		gCtrlVars.BassGain = 7;
	}
    gCtrlVars.TrebGain = pBpSysInfo->TrebGain;
    if((gCtrlVars.TrebGain > MAX_MIC_DIG_STEP) || (gCtrlVars.TrebGain <= 0))
	{
		gCtrlVars.TrebGain = 7;
	}
	#endif
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN

	for(i = 0; i < sizeof(eq_drc_unit)/sizeof(eq_drc_unit[0]); i++)
	{
		eq_drc_unit[i]->ct          = NULL;
	    eq_drc_unit[i]->enable		= 0;
	    eq_drc_unit[i]->channel     = 0;

	    eq_drc_unit[i]->filter_params = eq_drc_filter_buf[i];

	    for(j =0;j < 10;j++)
	      {
	    	eq_drc_unit[i]->eq_params[j].f0	     = 2000;//EQ_DEFAULT_TABLE[3 + j *4][i];
	    	eq_drc_unit[i]->eq_params[j].Q		 = 754;//EQ_DEFAULT_TABLE[4 + j *4][i];
	    	eq_drc_unit[i]->eq_params[j].gain	 = 4096;//EQ_DEFAULT_TABLE[5 + j *4][i];
	    	eq_drc_unit[i]->eq_params[j].type	 = 0;//EQ_DEFAULT_TABLE[6 + j *4][i];

	    	eq_drc_unit[i]->filter_params[j].f0	 = 2000;//EQ_DEFAULT_TABLE[3 + j *4][i];
	    	eq_drc_unit[i]->filter_params[j].Q	 = 754;//EQ_DEFAULT_TABLE[4 + j *4][i];
	    	eq_drc_unit[i]->filter_params[j].gain	 = 4096;//EQ_DEFAULT_TABLE[5 + j *4][i];
	    	eq_drc_unit[i]->filter_params[j].type	 = 0;//EQ_DEFAULT_TABLE[6 + j *4][i];
	      }
	//---------------------//
		eq_drc_unit[i]->drc_mode = 0;
		eq_drc_unit[i]->cf_type  = 0;
		eq_drc_unit[i]->q_h      = 2000;
		eq_drc_unit[i]->q_l      = 100;
		eq_drc_unit[i]->fc[0]       = 2000;
		eq_drc_unit[i]->fc[1]       = 2000;
		eq_drc_unit[i]->release_tc[0] = 10;
		eq_drc_unit[i]->release_tc[1] = 10;
		eq_drc_unit[i]->release_tc[2] = 10;
		eq_drc_unit[i]->release_tc[3] = 10;
		eq_drc_unit[i]->ratio[0]      = 1;
		eq_drc_unit[i]->ratio[1]      = 1;
		eq_drc_unit[i]->ratio[2]      = 1;
		eq_drc_unit[i]->ratio[3]      = 1;
		eq_drc_unit[i]->threshold[0]  = 100;
		eq_drc_unit[i]->threshold[1]  = 100;
		eq_drc_unit[i]->threshold[2]  = 100;
		eq_drc_unit[i]->threshold[3]  = 100;
		eq_drc_unit[i]->attack_tc[0]  = 100;
		eq_drc_unit[i]->attack_tc[1]  = 100;
		eq_drc_unit[i]->attack_tc[2]  = 100;
		eq_drc_unit[i]->attack_tc[3]  = 100;
		eq_drc_unit[i]->pregain[0]    = 4096;
		eq_drc_unit[i]->pregain[1]    = 4096;
		eq_drc_unit[i]->pregain[2]    = 4096;
		eq_drc_unit[i]->pregain[3]    = 4096;
    }
#endif

#if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
	AudioEffectPitchDetecorParameterInit();
#endif

#if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	gCtrlVars.overdrive_unit.ct = NULL;
    gCtrlVars.overdrive_unit.enable = 0;
    gCtrlVars.overdrive_unit.threshold_compression = 10923;
#endif

#if CFG_AUDIO_EFFECT_DISTORTION_EN
    gCtrlVars.distortion_unit.ct = NULL;
    gCtrlVars.distortion_unit.enable = 0;
    gCtrlVars.distortion_unit.dry = 0;
    gCtrlVars.distortion_unit.wet = 100;
    gCtrlVars.distortion_unit.gain = 18;
#endif

#if CFG_AUDIO_EFFECT_FLANGER_EN
	gCtrlVars.flanger_uint.enable	  	  =  0;
	gCtrlVars.flanger_uint.delay_length   =  1;
	gCtrlVars.flanger_uint.mod_depth	  =  1;
	gCtrlVars.flanger_uint.mod_rate       =  100;
	gCtrlVars.flanger_uint.feedback 	  =  70;
	gCtrlVars.flanger_uint.dry	   		  =  59;//0-100
	gCtrlVars.flanger_uint.wet		      =  100;
#endif

#if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
	gCtrlVars.beat_tracker_unit.ct = NULL;
	gCtrlVars.beat_tracker_unit.enable = 0;
	gCtrlVars.beat_tracker_unit.silence_threshold = 4096;
#endif
	#if CFG_AUDIO_EFFECT_COMPANDER_EN
	gCtrlVars.mic_compander_unit.ct           = NULL;
	gCtrlVars.mic_compander_unit.enable       = 0;
	gCtrlVars.mic_compander_unit.threshold    = -4000;
	gCtrlVars.mic_compander_unit.ratio_below  = 100;
	gCtrlVars.mic_compander_unit.ratio_above  = 100;
	gCtrlVars.mic_compander_unit.attack_time  = 5;
	gCtrlVars.mic_compander_unit.release_time = 100;
	gCtrlVars.mic_compander_unit.pregain      = 0;
	gCtrlVars.mic_compander_unit.channel      = 0;
	#endif

	gCtrlVars.SamplesPerFrameBak	= 0;
	
    AudioAna_ChannelSet();
    AudioEffectsAllDisable();
	#if CFG_NOISE_REDUCTION_MODE_EN
	gCtrlVars.mic_expander_unit.enable = 1;
	#endif
    AudioEffectsInit();
	
	gCtrlVars.cpu_mips                  = 0;
	gCtrlVars.CpuMaxFreq                = 240;
    gCtrlVars.remind_type 				= REMIND_TYPE_KEY;
    gCtrlVars.vb71                      = 0;
}
/*
****************************************************************
*
*mic_ch 表明选择哪个MIC通道，En表明是禁止或允许此通道
*并且此函数是在ADC通道选好后(AudioADC_ChannelSel)，才可以调用的。
*仅做全局的标志，未做实际的切换，如要用，需自行增加相关通道操作
****************************************************************
*/
void Mic_Enable(AUDIO_ADC_INPUT mic_ch,bool En)
{
	static uint32_t ch;

	if( (gCtrlVars.mic_hw_channel & BIT(mic_ch)) == 0)//////硬件已决定的通道才可选
	{
	   return;
	}

    ch = mic_ch;

    if(mic_ch == INPUT_MIC1)
	{
		if(En)
		{
			gCtrlVars.pga1_r_channel = mic_ch;
		}
		else
		{
			gCtrlVars.pga1_r_channel = INPUT_NONE;
		}
	}
    else if(mic_ch == INPUT_MIC2)
	{
		if(En)
		{
			gCtrlVars.pga1_l_channel = mic_ch;
		}
		else
		{
			gCtrlVars.pga1_l_channel = INPUT_NONE;
		}
	}	
    else if(mic_ch == INPUT_MIC3)
	{
		if(En)
		{
			gCtrlVars.pga0_r_channel = mic_ch;
		}
		else
		{
			gCtrlVars.pga0_r_channel = INPUT_NONE;
		}
	}		
    else if(mic_ch == INPUT_MIC4)
	{
		if(En)
		{
			gCtrlVars.pga0_l_channel = mic_ch;
		}
		else
		{
			gCtrlVars.pga0_l_channel = INPUT_NONE;
		}
	}		

	if(En)
	{
		gCtrlVars.mic_channel |=  BIT(ch);
	}
	else
	{
		gCtrlVars.mic_channel &= ~BIT(ch);
	}
}

/*
****************************************************************
*
*line_ch 表明选择哪个Line通道，En表明是禁止或允许此通道
*仅做全局的标志，未做实际的切换，如要用，需自行增加相关通道操作
****************************************************************
*/
void Line_Enable(AUDIO_ADC_INPUT line_ch,bool En)
{
	static uint32_t ch;

	#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
	if( (gCtrlVars.line_hw_channel & BIT(line_ch)) == 0)//////硬件已决定的通道才可选
	{
	   return;
	}

	ch = line_ch;

	if(line_ch == INPUT_LINEIN1_LEFT)
	{
		if(En)
		{
			gCtrlVars.pga0_l_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga0_l_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_LINEIN1_RIGHT)
	{
		if(En)
		{
			gCtrlVars.pga0_r_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga0_r_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_LINEIN2_LEFT)///ADC0 OR ADC1
	{
		if(En)
		{
			if(gCtrlVars.line2_adc_l_channel==0)  gCtrlVars.pga0_l_channel = line_ch;
			if(gCtrlVars.line2_adc_l_channel==1)  gCtrlVars.pga1_l_channel = line_ch;
		}
		else
		{
			if(gCtrlVars.line2_adc_l_channel==0)  gCtrlVars.pga0_l_channel = INPUT_NONE;
			if(gCtrlVars.line2_adc_l_channel==1)  gCtrlVars.pga1_l_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_LINEIN2_RIGHT)///ADC0 OR ADC1
	{
		if(En)
		{
			if(gCtrlVars.line2_adc_r_channel==0)  gCtrlVars.pga0_r_channel = line_ch;
			if(gCtrlVars.line2_adc_r_channel==1)  gCtrlVars.pga1_r_channel = line_ch;
		}
		else
		{
			if(gCtrlVars.line2_adc_r_channel==0)  gCtrlVars.pga0_r_channel = INPUT_NONE;
			if(gCtrlVars.line2_adc_r_channel==1)  gCtrlVars.pga1_r_channel = INPUT_NONE;
		}
	}	
    else if(line_ch == INPUT_LINEIN3_LEFT)
	{
		if(En)
		{
			gCtrlVars.pga1_l_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga1_l_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_LINEIN3_RIGHT)
	{
		if(En)
		{
			gCtrlVars.pga1_r_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga1_r_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_FMIN_LEFT)
	{
		if(En)
		{
			gCtrlVars.pga1_l_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga1_l_channel = INPUT_NONE;
		}
	}
    else if(line_ch == INPUT_FMIN_RIGHT)
	{
		if(En)
		{
			gCtrlVars.pga1_r_channel = line_ch;
		}
		else
		{
			gCtrlVars.pga1_r_channel = INPUT_NONE;
		}
	}
	
	if(En)
	{
		gCtrlVars.line_channel |=  BIT(ch);
	}
	else
	{
		gCtrlVars.line_channel &= ~BIT(ch);
	}
	#endif
}
/*
****************************************************************
*  DEBUG串口配置函数接口

*  uart 0  GPIOA13-TX GPIOA14-RX number 0  GPIOA15-RTS GPIOA16-CTS  
*	
*  uart 1  GPIOB0-TX GPIOB1-RX	 number 0  GPIOA31-RTS GPIOA30-CTS  
*  uart 1  GPIOB2-TX GPIOB3-RX	 number 1
*  uart 1  GPIOB7-TX GPIOB6-RX	 number 2
*
*
****************************************************************
*/
void DebugUartInit(void)
{

#if CFG_DEBUG_EN

    #define UART0      0
	#define UART1      1
	#define SW_UART    5
	
	GPIO_PortA  tx_port;
	
	GPIO_PortA  rx_port;

	uint8_t     tx_en;

	uint8_t     rx_en;

	uint32_t    BaudRate;

	int         port;

    BaudRate = DBG_UART_BANDRATE;

    #if (DBG_UART_IO == UART0_N0)

	rx_port  = GPIOA14;////1=rx   0 = GPIO

	tx_port  = GPIOA13;////2=tx   0 = GPIO

	rx_en    =  1;
	tx_en    =  2;	

	port     =   UART0;

    #elif (DBG_UART_IO == UART1_N0)
	
	rx_port = GPIOB1;////1=rx   0 = GPIO
	
	tx_port = GPIOB0;////4=tx   0 = GPIO
	
	rx_en	=  1;
		
	tx_en	=  4;	

	port   =   UART1;
		
    #elif (DBG_UART_IO == UART1_N1)
		
	rx_port = GPIOB3;////1=rx   	0 = GPIO
		
    tx_port = GPIOB2;////3=tx  	0 = GPIO
		
	rx_en	=  1;
			
	tx_en	=  3;
	
	port   =   UART1;
	
    #elif (DBG_UART_IO == UART1_N2)
			
    rx_port = GPIOB6;////1=rx		0 = GPIO
			
    tx_port = GPIOB7;////3=tx	     0 = GPIO
			
    rx_en	=  1;
				
    tx_en	=  3;

	port   =   UART1;

   #elif (DBG_UART_IO == UART_SW_N0)
				
	rx_port = GPIOB6;////1=rx		0 = GPIO
			
	tx_port = GPIOB7;////3=tx		 0 = GPIO
			
	rx_en	=  0;
				
	tx_en	=  0;

	port   =   SW_UART;

    #else		
    			
    #error  debug uart error

    #endif
	
	if(port == UART0)
	{
		GPIO_PortAModeSet(tx_port, tx_en); //  TX
		GPIO_PortAModeSet(rx_port, rx_en); //  RX
	}
	if(port == UART1)
	{	
		GPIO_PortBModeSet(tx_port, tx_en); // TX
		GPIO_PortBModeSet(rx_port, rx_en); // RX
	}
	
    DbgUartInit(port, BaudRate, 8, 0, 1);

#endif /// end of CFG_DEBUG_EN	
}

/*
****************************************************************
* 模拟输入通道选择
*
*
****************************************************************
*/
void AudioAna_ChannelSet(void)
{	
    uint8_t adc0_l,adc0_r;
	uint8_t adc1_l,adc1_r;
	
    gCtrlVars.pga0_att                = ANA_INPUT_TYPE_NONE;
	gCtrlVars.pga1_att                = ANA_INPUT_TYPE_NONE;
	
    gCtrlVars.pga0_l_channel	      = INPUT_NONE;///
    gCtrlVars.pga0_r_channel	      = INPUT_NONE;///
    
    gCtrlVars.pga1_l_channel	      = INPUT_NONE;///
    gCtrlVars.pga1_r_channel	      = INPUT_NONE;///

	gCtrlVars.line2_adc_l_channel       = 0xff;
	gCtrlVars.line2_adc_r_channel       = 0xff;
	
	adc0_l = 0xff;
	adc0_r = 0xff;
	
	adc1_l = 0xff;
	adc1_r = 0xff;
	//--only  MIC1,MIC2,MIC1+MIC2,MIC3,MIC4,MI3+MIC4,MIC1+MIC2+MIC3+MIC4 valid------//
    //-----------MIC1,2只能和ADC1连接---------------------------//
    gCtrlVars.mic_channel			  = AUDIO_CH_MIC;    
	if(gCtrlVars.mic_channel & BIT(INPUT_MIC1))
	{
		gCtrlVars.pga1_r_channel	  = INPUT_MIC1;///line3->l
		gCtrlVars.pga1_att            = ANA_INPUT_TYPE_MIC;
		adc1_r = 0x01;
		adc1_l = 0x01;
		DBG("MIC1 En \n");
	}    
    if(gCtrlVars.mic_channel & BIT(INPUT_MIC2))
	{
		gCtrlVars.pga1_l_channel	  = INPUT_MIC2;///line3->r
		gCtrlVars.pga1_att            = ANA_INPUT_TYPE_MIC;
		adc1_r = 0x01;
		adc1_l = 0x01;
		DBG("MIC2 En \n");
	}	
	
    //----------MIC3,4只能和ADC0连接-------------------------------------------//
    if(gCtrlVars.mic_channel & BIT(INPUT_MIC3))
	{
		gCtrlVars.pga0_r_channel	  = INPUT_MIC3;///line1 ->r
		gCtrlVars.pga0_att            = ANA_INPUT_TYPE_MIC;
		adc0_r = 0x01;
		adc0_l = 0x01;
		DBG("MIC3 En \n");
	}    
    if(gCtrlVars.mic_channel & BIT(INPUT_MIC4))
	{
		gCtrlVars.pga0_l_channel	  = INPUT_MIC4;///line1 ->l
		gCtrlVars.pga0_att            = ANA_INPUT_TYPE_MIC;
		adc0_r = 0x01;
		adc0_l = 0x01;
		DBG("MIC4 En \n");
	}
	
	//-----line1 input--只能和ADC0连接 ------------------------------//
	gCtrlVars.line_channel 		  = AUDIO_CH_LINEIN;     
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN1_LEFT))
	{
		if(adc0_l == 0xff)
		{
			adc0_l = 1;
			gCtrlVars.pga0_l_channel	  = INPUT_LINEIN1_LEFT;///line1
			gCtrlVars.pga0_att            = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN1_LEFT En \n");
		}
		else
		{
			DBG("ADC0 is select, LINEIN1_LEFT is disable\n");
		}
	}   
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN1_RIGHT))
	{
		if(adc0_r == 0xff)
		{	
			adc0_r = 1;
			gCtrlVars.pga0_r_channel	  = INPUT_LINEIN1_RIGHT;///
			gCtrlVars.pga0_att            = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN1_RIGHT En \n");
		}
		else
		{
			DBG("ADC0 is select, INPUT_LINEIN1_RIGHT is disable\n");
		}		
	}
	
    //-----line2 input--可以和  ADC0,ADC1  连接------------------------------//
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_LEFT))
	{
		if(adc0_l == 0xff)
		{
		    adc0_l = 0x01;
			gCtrlVars.pga0_l_channel      = INPUT_LINEIN2_LEFT;///
			gCtrlVars.pga0_att            = ANA_INPUT_TYPE_LINEIN;
			gCtrlVars.line2_adc_l_channel = 0;
			DBG("INPUT_LINEIN2_LEFT En \n");
		}
		else
		{
			if(adc1_l == 0xff)
			{
				adc1_l = 0x01;
				gCtrlVars.pga1_l_channel       = INPUT_LINEIN2_LEFT;///
				gCtrlVars.pga1_att             = ANA_INPUT_TYPE_LINEIN;
				gCtrlVars.line2_adc_l_channel  = 1;
				DBG("INPUT_LINEIN2_LEFT En \n");
			}
			else
			{
				DBG("INPUT_LINEIN2_LEFT is disable\n");
			}
		}
		
	}    	
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_RIGHT))
	{
		if(adc0_r == 0xff)
		{
		    adc0_r = 0x01;
			gCtrlVars.pga0_r_channel	    = INPUT_LINEIN2_RIGHT;///
			gCtrlVars.pga0_att 		        = ANA_INPUT_TYPE_LINEIN;
			gCtrlVars.line2_adc_r_channel   = 0;
			DBG("INPUT_LINEIN2_RIGHT En \n");
		}
		else
		{
			if(adc1_r == 0xff)
			{
				adc1_r = 0x01;
				gCtrlVars.pga1_r_channel	    = INPUT_LINEIN2_RIGHT;///
				gCtrlVars.pga1_att 		        = ANA_INPUT_TYPE_LINEIN;
				gCtrlVars.line2_adc_r_channel   = 1;
				DBG("INPUT_LINEIN2_RIGHT En \n");
			}
			else
			{
				DBG("INPUT_LINEIN2_RIGHT is disable\n");
			}		
		}
	}
    //-----line3 input--只能和  ADC1	连接------------------------------//
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN3_LEFT))
	{
		if(adc1_l == 0xff)/////
		{
			adc1_l = 1;
			gCtrlVars.pga1_l_channel	 = INPUT_LINEIN3_LEFT;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN3_LEFT En \n");
		}
		else
		{
			DBG("INPUT_LINEIN3_LEFT is disable\n");
		}
	}
	if(gCtrlVars.line_channel & BIT(INPUT_LINEIN3_RIGHT))
	{
		if(adc1_r == 0xff)/////
		{	
			adc1_r = 1;
			gCtrlVars.pga1_r_channel	 = INPUT_LINEIN3_RIGHT;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN3_RIGHT En \n");
		}
		else
		{
			DBG("INPUT_LINEIN3_RIGHT is disable\n");
		}		
	}
	if(gCtrlVars.line_channel & BIT(INPUT_MIC2))
	{
		if(adc1_l == 0xff)/////
		{
			adc1_l = 1;
			gCtrlVars.pga1_l_channel	 = INPUT_MIC2;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN3_LEFT En \n");
		}
		else
		{
			DBG("INPUT_LINEIN3_LEFT is disable\n");
		}
	}
	if(gCtrlVars.line_channel & BIT(INPUT_MIC1))
	{
		if(adc1_r == 0xff)/////
		{	
			adc1_r = 1;
			gCtrlVars.pga1_r_channel	 = INPUT_MIC1;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("LINEIN3_RIGHT En \n");
		}
		else
		{
			DBG("INPUT_LINEIN3_RIGHT is disable\n");
		}		
	}
	
    ////-----fm input--只能和  ADC1	连接------------------------------//
    if(gCtrlVars.line_channel & BIT(INPUT_FMIN_LEFT))
	{
		if(adc1_l == 0xff)/////
		{	
			adc1_l = 1;
			gCtrlVars.pga1_l_channel	 = INPUT_FMIN_LEFT;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("FM_LEFT En \n");
		}
		else
		{
			DBG("FM_LEFT is disable\n");
		}		
	}	
    if(gCtrlVars.line_channel & BIT(INPUT_FMIN_RIGHT))
	{
		if(adc1_r == 0xff)/////
		{	
			adc1_r = 1;
			gCtrlVars.pga1_r_channel	 = INPUT_FMIN_RIGHT;///line1
			gCtrlVars.pga1_att           = ANA_INPUT_TYPE_LINEIN;
			DBG("FM_RIGHT En \n");
		}
		else
		{
			DBG("FM_RIGHT is disable\n");
		}	
	}	
	gCtrlVars.mic_hw_channel               = gCtrlVars.mic_channel;
	gCtrlVars.line_hw_channel              = gCtrlVars.line_channel;	

	gCtrlVars.pga0_l_gain				   = 63;
	gCtrlVars.pga0_r_gain				   = 63;
	gCtrlVars.pga1_l_gain				   = 63;
	gCtrlVars.pga1_r_gain				   = 63;	
	if(gCtrlVars.pga0_att == ANA_INPUT_TYPE_LINEIN)
	{
		gCtrlVars.pga0_l_gain			   = 63 - CFG_LINE_GAIN;
		gCtrlVars.pga0_r_gain			   = 63 -  CFG_LINE_GAIN;
	}
	if(gCtrlVars.pga0_att == ANA_INPUT_TYPE_MIC)
	{
		gCtrlVars.pga0_l_gain			   = 63 -  CFG_MIC_GAIN;
		gCtrlVars.pga0_r_gain			   = 63 -  CFG_MIC_GAIN;
	}
	if(gCtrlVars.pga1_att == ANA_INPUT_TYPE_LINEIN)
	{
		gCtrlVars.pga1_l_gain			   = 63 -  CFG_LINE_GAIN;
		gCtrlVars.pga1_r_gain			   = 63 -  CFG_LINE_GAIN;
	}
	if(gCtrlVars.pga1_att == ANA_INPUT_TYPE_MIC)
	{
		gCtrlVars.pga1_l_gain			   = 63 -  CFG_MIC_GAIN;
		gCtrlVars.pga1_r_gain			   = 63 -  CFG_MIC_GAIN;
	}

    //----判断模拟通道是否冲突------------------------------------------------------------//
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN1_LEFT))	== BIT(INPUT_LINEIN1_LEFT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC4))	== BIT(INPUT_MIC4)))
	{
		DBG("Because INPUT_LINEIN1_LEFT and INPUT_MIC4 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN1_RIGHT))	== BIT(INPUT_LINEIN1_RIGHT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC3))	== BIT(INPUT_MIC3)))
	{
		DBG("Because INPUT_LINEIN1_RIGHT and INPUT_MIC3 is  same pin\n");
		PrintAnaInputError();
	}	
	if(((gCtrlVars.line_channel & BIT(INPUT_FMIN_LEFT))	== BIT(INPUT_FMIN_LEFT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1)))
	{
		DBG("Because INPUT_FMIN_LEFT and INPUT_MIC2 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_FMIN_RIGHT)) == BIT(INPUT_FMIN_RIGHT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
	{
		DBG("Because INPUT_LINEIN1_RIGHT and INPUT_MIC3 is  same pin\n");
		PrintAnaInputError();
	}	
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN3_LEFT)) == BIT(INPUT_LINEIN3_LEFT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
	{
		DBG("Because INPUT_LINEIN3_LEFT and INPUT_MIC2 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN3_RIGHT)) == BIT(INPUT_LINEIN3_RIGHT)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1)))
	{
		DBG("Because INPUT_LINEIN3_RIGHT and INPUT_MIC3 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN3_LEFT)) == BIT(INPUT_LINEIN3_LEFT)) && ((gCtrlVars.mic_channel & BIT(INPUT_FMIN_LEFT))	== BIT(INPUT_FMIN_LEFT)))
	{
		DBG("Because INPUT_FMIN_LEFT and INPUT_LINEIN3_LEFT is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_LINEIN3_RIGHT)) == BIT(INPUT_LINEIN3_RIGHT)) && ((gCtrlVars.mic_channel & BIT(INPUT_FMIN_RIGHT))	== BIT(INPUT_FMIN_RIGHT)))
	{
		DBG("Because INPUT_LINEIN1_RIGHT and INPUT_FMIN_RIGHT is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_MIC2)) == BIT(INPUT_MIC2)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
	{
		DBG("Because INPUT_LINEIN3_MIC2 and INPUT_MIC2 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_MIC1)) == BIT(INPUT_MIC1)) && ((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1)))
	{
		DBG("Because INPUT_LINEIN3_MIC1 and INPUT_MIC3 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_MIC2)) == BIT(INPUT_MIC2)) && ((gCtrlVars.mic_channel & BIT(INPUT_FMIN_LEFT))	== BIT(INPUT_FMIN_LEFT)))
	{
		DBG("Because INPUT_FMIN_LEFT and INPUT_LINEIN3_MIC2 is  same pin\n");
		PrintAnaInputError();
	}
	if(((gCtrlVars.line_channel & BIT(INPUT_MIC1)) == BIT(INPUT_MIC1)) && ((gCtrlVars.mic_channel & BIT(INPUT_FMIN_RIGHT))	== BIT(INPUT_FMIN_RIGHT)))
	{
		DBG("Because INPUT_LINEIN3_MIC1 and INPUT_FMIN_RIGHT is  same pin\n");
		PrintAnaInputError();
	}
}
/*
****************************************************************
* 各个模块采样率设置函数
*
*
****************************************************************
*/
void GlobalSampeRateSet(void)
{
	uint16_t i;

	if(gCtrlVars.sys_sample_rate_en)
	{
		for(i = 0; i < sizeof(SupportSampleRateList)/sizeof(SupportSampleRateList[0]); i++)
		{
			if(gCtrlVars.sample_rate == SupportSampleRateList[i])
			{
			    gCtrlVars.sys_sample_rate = i;
			    if(gCtrlVars.adc0_sample_rate < 9 )
		    	{
					gCtrlVars.adc0_sample_rate = i;
		    	}
				if(gCtrlVars.adc1_sample_rate < 9 )
				{
					gCtrlVars.adc1_sample_rate = i;
				}
				if(gCtrlVars.dac0_sample_rate < 9 )
				{
	                gCtrlVars.dac0_sample_rate = i;
				}
				if(gCtrlVars.dac1_sample_rate < 9 )
				{
					gCtrlVars.dac1_sample_rate = i;
				}
				if(gCtrlVars.i2s0_sample_rate < 12 )
				{
					gCtrlVars.i2s0_sample_rate = i;
				}
				if(gCtrlVars.i2s1_sample_rate < 12 )
				{
				    gCtrlVars.i2s1_sample_rate = i;
				}
				if(gCtrlVars.spdif_sample_rate < 12 )
				{
					gCtrlVars.spdif_sample_rate = i;
				}

				break;
			}
		}
	}
}
/*
****************************************************************
* 各个模块采样率设置函数
*
*
****************************************************************
*/
void PrivateSampeRateSet(void)
{
	uint16_t i;
	{
		for(i = 0; i < sizeof(SupportSampleRateList)/sizeof(SupportSampleRateList[0]); i++)
		{
			if(gCtrlVars.sample_rate == SupportSampleRateList[i])
			{
			    gCtrlVars.sys_sample_rate = i;

			    if(gCtrlVars.adc0_sample_rate < 9 )
		    	{
					gCtrlVars.adc0_sample_rate = i;
		    	}
				if(gCtrlVars.adc1_sample_rate < 9 )
				{
					gCtrlVars.adc1_sample_rate = i;
				}
				if(gCtrlVars.dac0_sample_rate < 9 )
				{
	                gCtrlVars.dac0_sample_rate = i;
				}
				if(gCtrlVars.dac1_sample_rate < 9 )
				{
					gCtrlVars.dac1_sample_rate = i;
				}
				if(gCtrlVars.i2s0_sample_rate < 12 )
				{
					gCtrlVars.i2s0_sample_rate = i;
				}
				if(gCtrlVars.i2s1_sample_rate < 12 )
				{
				    gCtrlVars.i2s1_sample_rate = i;
				}
				if(gCtrlVars.spdif_sample_rate < 12 )
				{
                   #if CFG_SPDIF_OUT_EN
                   gCtrlVars.spdif_sample_rate = i;
                   #endif
				}

				break;

			}
		}
	}
}
/*
****************************************************************
* 各个模块MCLK设置函数
*
*
****************************************************************
*/
void GlobalMclkSet(void)
{
	if(gCtrlVars.sys_mclk_src_en)
	{
		gCtrlVars.adc0_mclk_src      = gCtrlVars.mclk_source;
		gCtrlVars.adc1_mclk_src      = gCtrlVars.mclk_source;
		gCtrlVars.dac0_mclk_src      = gCtrlVars.mclk_source;
		gCtrlVars.dac1_mclk_src      = gCtrlVars.mclk_source;
		gCtrlVars.i2s0_mclk_src      = gCtrlVars.mclk_source;
		gCtrlVars.i2s1_mclk_src      = gCtrlVars.mclk_source;
	}
	if((gCtrlVars.sample_rate == 16000) || (gCtrlVars.sample_rate == 32000) || (gCtrlVars.sample_rate == 48000))
	{
	    //若Clock_AudioPllClockSet中使用了PLL_CLK_USER_DEF，此处需要根据配置的时钟源来选择PLL_CLOCK1或者是PLL_CLOCK2!!
	    #if !CFG_USB_HW_MICRO_ADJUST
	    if(gCtrlVars.adc0_mclk_src == PLL_CLOCK1)
    	{
			gCtrlVars.adc0_mclk_src = PLL_CLOCK2;
    	}
		if(gCtrlVars.adc1_mclk_src == PLL_CLOCK1)
		{
			gCtrlVars.adc1_mclk_src = PLL_CLOCK2;
		}
		if(gCtrlVars.dac0_mclk_src == PLL_CLOCK1)
		{
			gCtrlVars.dac0_mclk_src = PLL_CLOCK2;
		}
		if(gCtrlVars.dac1_mclk_src == PLL_CLOCK1)
		{
			gCtrlVars.dac1_mclk_src = PLL_CLOCK2;
		}
		#endif
		if(gCtrlVars.i2s0_mclk_src == PLL_CLOCK1)
		{
			gCtrlVars.i2s0_mclk_src = PLL_CLOCK2;
		}
		if(gCtrlVars.i2s1_mclk_src == PLL_CLOCK1)
		{
			gCtrlVars.i2s1_mclk_src = PLL_CLOCK2;
		}		
	}
	//////如果I2S采用了采样率微调，注释掉以下代码///////////////////////////
	if(gCtrlVars.i2s0_work_mode == 1)/////slave
	{
		//gCtrlVars.i2s0_mclk_src  = GPIO_IN0;
	}
	if(gCtrlVars.i2s1_work_mode == 1)/////slave
	{
		//gCtrlVars.i2s1_mclk_src  = GPIO_IN1;
	}   
}
/*
****************************************************************
* 各个模块MCLK设置函数
*
*
****************************************************************
*/
void PrivateMclkSet(void)
{

	gCtrlVars.adc0_mclk_src      = CFG_ADC0_MCLK_SRC;
	gCtrlVars.adc1_mclk_src      = CFG_ADC1_MCLK_SRC;
	gCtrlVars.dac0_mclk_src      = CFG_DAC0_MCLK_SRC;
	gCtrlVars.dac1_mclk_src      = CFG_DAC1_MCLK_SRC;
	gCtrlVars.i2s0_mclk_src      = CFG_I2S0_MCLK_SRC;
	gCtrlVars.i2s1_mclk_src      = CFG_I2S1_MCLK_SRC;

	//////如果I2S采用了采样率微调，注释掉以下代码///////////////////////////
	if(gCtrlVars.i2s0_work_mode == 1)/////slave
	{
		gCtrlVars.i2s0_mclk_src  = GPIO_IN0;
	}
	if(gCtrlVars.i2s1_work_mode == 1)/////slave
	{
		gCtrlVars.i2s1_mclk_src  = GPIO_IN1;
	}
}
/*
****************************************************************
* 各个模块默认参数设置函数
*
*
****************************************************************
*/
void DefaultParamgsInit(void)
{
	
	//-system -------------------------------------------------------------------//
	gCtrlVars.SamplesPerFrame             = CFG_MIN_SAMPLES_PER_FRAME;
    gCtrlVars.pll_clk_source              = CFG_SYS_PLL_CLK_SRC;
	gCtrlVars.sys_mode                    = CFG_SYS_MODE;
	gCtrlVars.sys_reset                   = CFG_SYS_RESET;
	gCtrlVars.sys_sample_rate_en          = CFG_SYS_SAMPLE_RATE_EN;
	gCtrlVars.sample_rate				  = CFG_SAMPLE_RATE;
	gCtrlVars.sys_sample_rate			  = CFG_SYS_SAMPLE_RATE;
	gCtrlVars.sys_mclk_src_en             = CFG_SYS_MCLK_SRC_EN;
	gCtrlVars.mclk_source				  = CFG_MCLK_MODE_SEL;
	 
	//for ADC0 PGA      0x03
	gCtrlVars.pga0_l_channel              = 0;
	gCtrlVars.pga0_r_channel              = 0;
	gCtrlVars.pga0_l_gain				  = CFG_PGA0_LEFT_GAIN;
	gCtrlVars.pga0_r_gain				  = CFG_PGA0_RIGHT_GAIN;
	gCtrlVars.pga0_r_boost                = CFG_MIC_BOOST;
	gCtrlVars.pga0_l_boost                = CFG_MIC_BOOST;
	gCtrlVars.pga0_zero_cross             = CFG_PGA0_ZERO_CROSS;
	gCtrlVars.pga0_diff_en                = CFG_MICIN_DIFF_EN;
	gCtrlVars.pga0_diff_mode              = CFG_PGA0_DIFF_MODE;
	gCtrlVars.pga0_diff_l_gain            = CFG_PGA0_DIFF_LEFT_GAIN;
	gCtrlVars.pga0_diff_r_gain            = CFG_PGA0_DIFF_RIGHT_GAIN;
	gCtrlVars.pga0_l_mute                 = CFG_PGA0_LEFT_MUTE;
	gCtrlVars.pga0_r_mute                 = CFG_PGA0_RIGHT_MUTE;

	gCtrlVars.line1_l_gain				  = CFG_LINE_GAIN;
	gCtrlVars.line1_r_gain				  = CFG_LINE_GAIN;
	gCtrlVars.line2_0_l_gain			  = CFG_LINE_GAIN;///PGA0 for line2
	gCtrlVars.line2_0_r_gain			  = CFG_LINE_GAIN;///PGA0 for line2
	gCtrlVars.mic4_l_gain				  = CFG_MIC_GAIN;
	gCtrlVars.mic3_r_gain				  = CFG_MIC_GAIN;	 
	gCtrlVars.mic4_l_boost				  = CFG_MIC4_BOOST;
	gCtrlVars.mic3_r_boost				  = CFG_MIC3_BOOST;

	//for ADC0 DIGITAL  0x04
	gCtrlVars.adc0_sample_rate            = CFG_ADC0_SAMPLE_RATE;
	gCtrlVars.adc0_dig_channel_en         = CFG_ADC0_LR_CHANNEL_EN;
	gCtrlVars.adc0_dig_mute               = CFG_ADC0_DIG_MUTE_EN;
	gCtrlVars.adc0_dig_l_mute             = CFG_ADC0_DIG_MUTE_EN;
	gCtrlVars.adc0_dig_r_mute             = CFG_ADC0_DIG_MUTE_EN;
	gCtrlVars.adc0_dig_l_vol              = CFG_ADC0_LEFT_DIG_VOLUME;
	gCtrlVars.adc0_dig_r_vol              = CFG_ADC0_RIGHT_DIG_VOLUME;
	gCtrlVars.adc0_lr_swap                = CFG_ADC0_LEFT_RIGHT_SWAP;
	gCtrlVars.adc0_dc_blocker             = CFG_ADC0_HPC;
	gCtrlVars.adc0_fade_time              = CFG_ADC0_FADE_TIME;
	gCtrlVars.adc0_mclk_src               = CFG_ADC0_MCLK_SRC;
	
	//for AGC0 ADC0     0x05
	gCtrlVars.agc0_mode                   = CFG_ADC0_AGC_MODE;
	gCtrlVars.agc0_max_level              = CFG_ADC0_AGC_MAX_LEVEL;
	gCtrlVars.agc0_target_level           = CFG_ADC0_AGC_TARGET_LEVEL;
	gCtrlVars.agc0_max_gain               = CFG_ADC0_AGC_MAX_GAIN;
	gCtrlVars.agc0_min_gain               = CFG_ADC0_AGC_MIN_GAIN;
	gCtrlVars.agc0_gainoffset             = CFG_ADC0_AGC_OFFSET;
	gCtrlVars.agc0_fram_time              = CFG_ADC0_AGC_FRAM_TIME;
	gCtrlVars.agc0_hold_time              = CFG_ADC0_AGC_HOLD_TIME;
	gCtrlVars.agc0_attack_time            = CFG_ADC0_AGC_ATTACK_TIME;
	gCtrlVars.agc0_decay_time             = CFG_ADC0_AGC_DECAY_TIME;
	gCtrlVars.agc0_noise_gate_en          = CFG_ADC0_AGC_NOISE_GATE_EN;
	gCtrlVars.agc0_noise_threshold        = CFG_ADC0_AGC_NOISE_THRESHOLD;
	gCtrlVars.agc0_noise_gate_mode        = CFG_ADC0_AGC_NOISE_GATE_MODE;
	gCtrlVars.agc0_noise_time             = CFG_ADC0_AGC_NOISE_GATE_HOLD_TIME;
	
	//for ADC1 PGA      0x06
	gCtrlVars.pga1_l_channel              = 0;
	gCtrlVars.pga1_r_channel              = 0;
	gCtrlVars.pga1_l_gain				  = CFG_PGA1_LEFT_GAIN;
	gCtrlVars.pga1_r_gain				  = CFG_PGA1_RIGHT_GAIN;
	gCtrlVars.pga1_r_boost                = CFG_MIC_BOOST;
	gCtrlVars.pga1_l_boost                = CFG_MIC_BOOST;
	gCtrlVars.pga1_zero_cross             = CFG_PGA1_ZERO_CROSS;
	gCtrlVars.pga1_l_mute                 = CFG_PGA1_LEFT_MUTE;
	gCtrlVars.pga1_r_mute                 = CFG_PGA1_RIGHT_MUTE;
	 
	gCtrlVars.line3_l_gain				  = CFG_LINE_GAIN;
	gCtrlVars.line3_r_gain				  = CFG_LINE_GAIN;
	gCtrlVars.line2_1_l_gain			  = CFG_LINE_GAIN;///PGA1 for line2
	gCtrlVars.line2_1_r_gain			  = CFG_LINE_GAIN;///PGA1 for line2
	gCtrlVars.fm_l_gain				      = CFG_LINE_GAIN;
	gCtrlVars.fm_r_gain				      = CFG_LINE_GAIN;
	gCtrlVars.mic2_l_gain				  = CFG_MIC_GAIN;
	gCtrlVars.mic1_r_gain				  = CFG_MIC_GAIN; 
	gCtrlVars.mic2_l_boost                = CFG_MIC2_BOOST;
	gCtrlVars.mic1_r_boost                = CFG_MIC1_BOOST; 

	//for ADC1 DIGITAL  0x07
	gCtrlVars.adc1_sample_rate            = CFG_ADC1_SAMPLE_RATE;
	gCtrlVars.adc1_dig_channel_en         = CFG_ADC1_LR_CHANNEL_EN;
	gCtrlVars.adc1_dig_mute               = CFG_ADC1_DIG_MUTE_EN;
	gCtrlVars.adc1_dig_l_mute             = CFG_ADC1_DIG_MUTE_EN;
	gCtrlVars.adc1_dig_r_mute             = CFG_ADC1_DIG_MUTE_EN;	
	gCtrlVars.adc1_dig_l_vol              = CFG_ADC1_LEFT_DIG_VOLUME;
	gCtrlVars.adc1_dig_r_vol              = CFG_ADC1_RIGHT_DIG_VOLUME;
	gCtrlVars.adc1_lr_swap                = CFG_ADC1_LEFT_RIGHT_SWAP;
	gCtrlVars.adc0_dc_blocker             = CFG_ADC1_HPC;
	gCtrlVars.adc1_fade_time              = CFG_ADC1_FADE_TIME;
	gCtrlVars.adc1_mclk_src               = CFG_ADC1_MCLK_SRC;
	
	//for AGC1 ADC1     0x08
	gCtrlVars.agc1_mode                   = CFG_ADC1_AGC_MODE;
	gCtrlVars.agc1_max_level              = CFG_ADC1_AGC_MAX_LEVEL;
	gCtrlVars.agc1_target_level           = CFG_ADC1_AGC_TARGET_LEVEL;
	gCtrlVars.agc1_max_gain               = CFG_ADC1_AGC_MAX_GAIN;
	gCtrlVars.agc1_min_gain               = CFG_ADC1_AGC_MIN_GAIN;
	gCtrlVars.agc1_gainoffset             = CFG_ADC1_AGC_OFFSET;
	gCtrlVars.agc1_fram_time              = CFG_ADC1_AGC_FRAM_TIME;
	gCtrlVars.agc1_hold_time              = CFG_ADC1_AGC_HOLD_TIME;
	gCtrlVars.agc1_attack_time            = CFG_ADC1_AGC_ATTACK_TIME;
	gCtrlVars.agc1_decay_time             = CFG_ADC1_AGC_DECAY_TIME;
	gCtrlVars.agc1_noise_gate_en          = CFG_ADC1_AGC_NOISE_GATE_EN;
	gCtrlVars.agc1_noise_threshold        = CFG_ADC1_AGC_NOISE_THRESHOLD;
	gCtrlVars.agc1_noise_gate_mode        = CFG_ADC1_AGC_NOISE_GATE_MODE;
	gCtrlVars.agc1_noise_time             = CFG_ADC1_AGC_NOISE_GATE_HOLD_TIME;

	//for DAC0          0x09
	gCtrlVars.dac0_en                     = CFG_DAC0_MODULE_EN;
	gCtrlVars.dac0_sample_rate            = CFG_DAC0_SAMPLE_RATE;
	gCtrlVars.dac0_dig_mute               = CFG_DAC0_DIG_MUTE_EN;
	gCtrlVars.dac0_dig_l_mute             = CFG_DAC0_DIG_MUTE_EN;
	gCtrlVars.dac0_dig_r_mute             = CFG_DAC0_DIG_MUTE_EN;
	gCtrlVars.dac0_dig_l_vol              = CFG_DAC0_LEFT_DIG_VOLUME;
	gCtrlVars.dac0_dig_r_vol              = CFG_DAC0_RIGHT_DIG_VOLUME;
	gCtrlVars.dac0_dither                 = CFG_DAC0_DITHER_EN;
	gCtrlVars.dac0_scramble               = CFG_DAC0_SCRAMBLE_EN;
	gCtrlVars.dac0_out_mode               = CFG_DAC0_OUT_MODE;
	gCtrlVars.dac0_pause_en               = CFG_DAC0_PAUSE_EN;
	gCtrlVars.dac0_sample_mode            = CFG_DAC0_SAMPLE_EDGE_MODE;
	gCtrlVars.dac0_scf_mute               = CFG_DAC0_SCF_MUTE_MODE; 
	gCtrlVars.dac0_fade_time              = CFG_DAC0_FADE_TIME;
	gCtrlVars.dac0_zeros_number           = CFG_DAC0_ZERO_NUM;
	gCtrlVars.dac0_mclk_src               = CFG_DAC0_MCLK_SRC;
			
	//for DAC1          0x0a
	gCtrlVars.dac1_en                     = CFG_DAC1_MODULE_EN;
	gCtrlVars.dac1_sample_rate            = CFG_DAC1_SAMPLE_RATE;
	gCtrlVars.dac1_dig_mute               = CFG_DAC1_DIG_MUTE_EN;
	gCtrlVars.dac1_dig_vol                = CFG_DAC1_LEFT_DIG_VOLUME;
	gCtrlVars.dac1_dither                 = CFG_DAC1_DITHER_EN;
	gCtrlVars.dac1_scramble               = CFG_DAC1_SCRAMBLE_EN;
	gCtrlVars.dac1_out_mode               = CFG_DAC1_OUT_MODE;
	gCtrlVars.dac1_pause_en               = CFG_DAC1_PAUSE_EN;
	gCtrlVars.dac1_sample_mode            = CFG_DAC1_SAMPLE_EDGE_MODE;
	gCtrlVars.dac1_scf_mute               = CFG_DAC1_SCF_MUTE_MODE; 
	gCtrlVars.dac1_fade_time              = CFG_DAC1_FADE_TIME;
	gCtrlVars.dac1_zeros_number           = CFG_DAC1_ZERO_NUM;
	gCtrlVars.dac1_mclk_src               = CFG_DAC1_MCLK_SRC;

	//for i2s0          0x0b
	gCtrlVars.i2s0_dig_vol                = CFG_I2S0_DIG_VOLUME;
	gCtrlVars.i2s0_tx_en                  = CFG_I2S0_OUT_EN;
	gCtrlVars.i2s0_rx_en                  = CFG_I2S0_IN_EN;
	gCtrlVars.i2s0_sample_rate            = CFG_I2S0_SAMPLE_RATE;
	gCtrlVars.i2s0_mclk_src               = CFG_I2S0_MCLK_SRC;
	gCtrlVars.i2s0_work_mode              = CFG_I2S0_WORK_MODE;
	gCtrlVars.i2s0_word_len               = CFG_I2S0_WORD_LEN;
	gCtrlVars.i2s0_mono                   = CFG_I2S0_MONO_EN;
	gCtrlVars.i2s0_fade_time              = CFG_I2S0_FADE_TIME;
	gCtrlVars.i2s0_format                 = CFG_I2S0_FORMAT;
	gCtrlVars.i2s0_bclk_invert_en         = CFG_I2S0_BCLK_INVERT_EN;
	gCtrlVars.i2s0_lrclk_invert_en        = CFG_I2S0_LRCLK_INVERT_EN;
	#if CFG_I2S0_IN_EN || CFG_I2S0_OUT_EN
	gCtrlVars.i2s0_work_mode              = CFG_I2S0_SLAVE_MODE;
	#endif	


	//for i2s1          0x0c
	gCtrlVars.i2s1_dig_vol                = CFG_I2S1_DIG_VOLUME;
	gCtrlVars.i2s1_tx_en                  = CFG_I2S1_OUT_EN;
	gCtrlVars.i2s1_rx_en                  = CFG_I2S1_IN_EN;
	gCtrlVars.i2s1_sample_rate            = CFG_I2S1_SAMPLE_RATE;
	gCtrlVars.i2s1_mclk_src               = CFG_I2S1_MCLK_SRC;
	gCtrlVars.i2s1_work_mode              = CFG_I2S1_WORK_MODE;
	gCtrlVars.i2s1_word_len               = CFG_I2S1_WORD_LEN;
	gCtrlVars.i2s1_mono                   = CFG_I2S1_MONO_EN;
	gCtrlVars.i2s1_fade_time              = CFG_I2S1_FADE_TIME;
	gCtrlVars.i2s1_format                 = CFG_I2S1_FORMAT;
	gCtrlVars.i2s1_bclk_invert_en         = CFG_I2S1_BCLK_INVERT_EN;
	gCtrlVars.i2s1_lrclk_invert_en        = CFG_I2S1_LRCLK_INVERT_EN;
    #if CFG_I2S1_IN_EN || CFG_I2S1_OUT_EN
	gCtrlVars.i2s1_work_mode              = CFG_I2S1_SLAVE_MODE;
    #endif

	//for spdif          0x0d
	gCtrlVars.spdif_en                    = 0;
    #if CFG_SPDIF_IN_EN
	gCtrlVars.spdif_en = 1;
    #endif
    #if CFG_SPDIF_OUT_EN
    gCtrlVars.spdif_en = 2;
    #endif
	gCtrlVars.spdif_sample_rate           = CFG_SPDIF_SAMPLE_RATE;
	gCtrlVars.spdif_channel_mode          = CFG_SPDIF_CHANNEL_MODE;
	gCtrlVars.spdif_in_gpio               = CFG_SPDIF_IO_DEFAULT;	  
	
	PrivateSampeRateSet();
	PrivateMclkSet();
	GlobalSampeRateSet();
	GlobalMclkSet();

	gCtrlVars.max_dac0_dig_l_vol  = gCtrlVars.dac0_dig_l_vol;
	gCtrlVars.max_dac0_dig_r_vol  = gCtrlVars.dac0_dig_r_vol;
	gCtrlVars.max_dac1_dig_vol	  = gCtrlVars.dac1_dig_vol;  

}

void CpuVerification(void)
{
    uint32_t ClockVal;
    ClockVal = Clock_PllFreqGet();
    DBG("pll Freq = %d\n", ClockVal);
	ClockVal = Clock_CoreClockFreqGet();
    DBG("core Freq = %d\n", ClockVal);
	if(ClockVal == 300000000)
	{
		gCtrlVars.CpuMaxFreq = 300;//超频版IC主频是300M
	}
	//ClockVal = Clock_Pll5ClkDivGet();
}

#if CFG_BEEP_EN
static uint16_t beep_buff[CFG_MAX_SAMPLES_PER_FRAME];

void Beep(uint8_t *Buf, uint16_t n)
{
    extern const unsigned char BEEP_TAB[7008];
    uint32_t s;
	int32_t Data_L;
	int32_t Data_R;
	int16_t beep_pcm;

	if(gCtrlVars.beep_en)
	{
		memcpy(beep_buff, gCtrlVars.beepAddr, n*2);

		for(s = 0; s < n; s++)
		{
			beep_pcm =  beep_buff[s];

			Data_L = (int32_t)Buf[2*s+0] + (int32_t)beep_pcm;///
			Data_R = (int32_t)Buf[2*s+1] + (int32_t)beep_pcm;///

			Buf[2 * s + 0] = __nds32__clips(Data_L , 16-1);
			Buf[2 * s + 1] = __nds32__clips(Data_R , 16-1);
		}

		gCtrlVars.beepAddr += n*2;
		gCtrlVars.beepSize -= n*2;
		if(gCtrlVars.beepSize  < n*4)
		{
			gCtrlVars.beepSize = sizeof(BEEP_TAB);
			gCtrlVars.beepAddr = (uint8_t *)&BEEP_TAB[0];
			gCtrlVars.beep_en  = 0;
		}
	}
	else
	{
		gCtrlVars.beepSize = sizeof(BEEP_TAB);
		gCtrlVars.beepAddr = (uint8_t *)&BEEP_TAB[0];
	}
}
#endif
static const int32_t SamplerRatio[][3] =
{
	//orz   44.1K                                   48K
	{8000,  RESAMPLER_POLYPHASE_SRC_RATIO_441_80,	RESAMPLER_POLYPHASE_SRC_RATIO_6_1},
	{11025, RESAMPLER_POLYPHASE_SRC_RATIO_4_1,		RESAMPLER_POLYPHASE_SRC_RATIO_640_147},
	{12000, RESAMPLER_POLYPHASE_SRC_RATIO_147_40,	RESAMPLER_POLYPHASE_SRC_RATIO_4_1},
	{16000, RESAMPLER_POLYPHASE_SRC_RATIO_441_160,	RESAMPLER_POLYPHASE_SRC_RATIO_3_1},
	{22050, RESAMPLER_POLYPHASE_SRC_RATIO_2_1,		RESAMPLER_POLYPHASE_SRC_RATIO_320_147},
	{24000, RESAMPLER_POLYPHASE_SRC_RATIO_147_80,	RESAMPLER_POLYPHASE_SRC_RATIO_2_1},
	{32000, RESAMPLER_POLYPHASE_SRC_RATIO_441_320, 	RESAMPLER_POLYPHASE_SRC_RATIO_3_2},
	{44100, 0,										RESAMPLER_POLYPHASE_SRC_RATIO_160_147},
	{48000, RESAMPLER_POLYPHASE_SRC_RATIO_147_160,	0},
	{88200, RESAMPLER_POLYPHASE_SRC_RATIO_1_2,		RESAMPLER_POLYPHASE_SRC_RATIO_80_147},
	{96000, RESAMPLER_POLYPHASE_SRC_RATIO_147_320,	RESAMPLER_POLYPHASE_SRC_RATIO_1_2},
	{176400,RESAMPLER_POLYPHASE_SRC_RATIO_1_4,		RESAMPLER_POLYPHASE_SRC_RATIO_40_147},
	{192000,RESAMPLER_POLYPHASE_SRC_RATIO_147_640,	RESAMPLER_POLYPHASE_SRC_RATIO_1_4},
	{33075, RESAMPLER_POLYPHASE_SRC_RATIO_4_3,		RESAMPLER_POLYPHASE_SRC_RATIO_4_3},
};

int32_t Get_Resampler_Polyphase(uint32_t SourceSampleRate,uint32_t TargetSampleRate)
{
	int32_t res = 0;
	uint32_t i;
	for(i=0; i<14; i++)
	{
		if(SamplerRatio[i][0] == SourceSampleRate)
		{
			if(TargetSampleRate == 44100)
			{
				res = SamplerRatio[i][1];
				break;
			}
			else if(TargetSampleRate == 48000)
			{
				res = SamplerRatio[i][2];
				break;
			}
			else
			{
				res = 0;
			}
		}
	}
	//APP_DBG("res = %d\n", res);
	return res;
}
