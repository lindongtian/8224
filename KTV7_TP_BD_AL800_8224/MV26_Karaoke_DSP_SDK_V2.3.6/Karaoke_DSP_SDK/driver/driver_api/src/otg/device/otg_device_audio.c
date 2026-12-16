/**
 *****************************************************************************
 * @file     otg_device_audio.c
 * @author   Owen
 * @version  V1.0.0
 * @date     7-September-2015
 * @brief    device audio module driver interface
 *****************************************************************************
 * @attention
 *
 * <h2><center>&copy; COPYRIGHT 2013 MVSilicon </center></h2>
 */

#include <string.h>
#include "type.h"
#include "otg_device_hcd.h"
#include "debug.h"
#include "otg_device_standard_request.h"
#include "audio_adc.h"
#include "dac.h"
#include "clk.h"
#include "adc_interface.h"
#include "dac_interface.h"
#include "mcu_circular_buf.h"
#include "user_config.h"
#include "otg_device_audio.h"
#include "ctrlvars.h"
#include "usb_audio_interface.h"
#include "sys_gpio.h"

#if CFG_USB_EN

void HandleOnDeviceAudioSendIsoPacket(void);
void HandleOnDeviceAudioRcvIsoPacket(void);
void OTG_DAC_Init(void);
void OTG_ADC_Init(void);
extern void OTG_DeviceSendResp(uint16_t Resp, uint8_t n);

extern uint8_t Setup[];
extern uint8_t Request[];
extern uint8_t UsbAudioSourceNum(void);

UsbAudioSpeaker_ UsbAudioSpeaker;
UsbAudioSpeaker_ UsbAudioMic;

#if CFG_USB_IN_EN
//uint8_t iso_dac_buf[256];
uint8_t iso_dac_buf[256*4];
uint8_t iso_dac_tmp[256*4];
#endif
#if CFG_USB_OUT_EN
uint8_t iso_adc_buf[256];
#endif

MCU_CIRCULAR_CONTEXT SpeakerCircularBuf;

#define AUDIO_MAX_VOLUME	999
/**
 * @brief  USB声卡模式下，发送反向控制命令
 * @param  Cmd 反向控制命令
 * @return 1-成功，0-失败
 */
#define AUDIO_STOP        BIT(7) 
#define AUDIO_PP          BIT(6) 

#define AUDIO_MUTE        BIT(4)

#define AUDIO_NEXT        BIT(2) 
#define AUDIO_PREV        BIT(3) 

#define AUDIO_VOL_UP      BIT(0) 
#define AUDIO_VOL_DN      BIT(1)

void PCAudioStop(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_STOP);
}
void PCAudioPP(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_PP);
}
void PCAudioNext(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_NEXT);
}
void PCAudioPrev(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_PREV);
}

void PCAudioVolUp(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_VOL_UP);
}

void PCAudioVolDn(void)
{
	OTG_DeviceAudioSendPcCmd(AUDIO_VOL_DN);
}

bool OTG_DeviceAudioSendPcCmd(uint8_t Cmd)
{
	OTG_DeviceInterruptSend(0x01,&Cmd, 1,20);
	Cmd = 0;
	OTG_DeviceInterruptSend(0x01,&Cmd, 1,20);
	return TRUE;
}

//转采样直接在中断中处理，转采样时间大约是180us。
//注意一下需要4字节对齐
void OnDeviceAudioRcvIsoPacket(void)
{
	HandleOnDeviceAudioRcvIsoPacket();
}


void OnDeviceAudioSendIsoPacket(void)
{
	HandleOnDeviceAudioSendIsoPacket();
}

//声卡Speaker音量控制接口

uint32_t SpeakerSampleRateGet()
{
	return gCtrlVars.UsbAudioSampleRate;
}

uint32_t SpeakerSampleRateSet(uint32_t SampleRate)
{
	gCtrlVars.UsbAudioSampleRate = SampleRate;

    OTG_DAC_Init();

	return SampleRate;
}

uint32_t SpeakerMuteGet()
{
	return gCtrlVars.UsbAudioMute;
}

uint32_t SpeakerMuteSet(uint32_t Mute)
{
	gCtrlVars.UsbAudioMute = Mute;
	return Mute;
}

uint32_t SpeakerLeftVolumeGet()
{
	uint16_t l,r;
	l = 0;
	r = 0;
	l = gCtrlVars.UsbAudioVolume*(AUDIO_MAX_VOLUME/63);
	if(l > AUDIO_MAX_VOLUME) l = AUDIO_MAX_VOLUME;
	return l;
}

uint32_t SpeakerRightVolumeGet()
{
	uint16_t l,r;
	l = 0;
	r = 0;
	r = gCtrlVars.UsbAudioVolume*(AUDIO_MAX_VOLUME/63);
	if(r > AUDIO_MAX_VOLUME) r = AUDIO_MAX_VOLUME;
	return r;
}


uint32_t SpeakerLeftVolumeSet(uint32_t Vol)
{
	uint16_t l,r;
	l = 0;
	r = 0;
	l = (Vol*0xFFF)/AUDIO_MAX_VOLUME;
	gCtrlVars.UsbAudioVolume =  Vol /(AUDIO_MAX_VOLUME/63); // (Vol*63)/AUDIO_MAX_VOLUME/(63-1) + 1;
	if(gCtrlVars.UsbAudioVolume > 63) gCtrlVars.UsbAudioVolume =  63;
	return 0;
}


uint32_t SpeakerRigthVolumeSet(uint32_t Vol)
{
	uint16_t l,r;
	l = 0;
	r = 0;
	r = (Vol*0xFFF)/AUDIO_MAX_VOLUME;
    return 0;
}

uint32_t MicSampleRateGet()
{
	 return gCtrlVars.UsbMicSampleRate;
}

uint32_t MicSampleRateSet(uint32_t SampleRate)
{
	gCtrlVars.UsbMicSampleRate = SampleRate;

	OTG_ADC_Init();

	return SampleRate;
}

uint32_t MicMuteGet()
{
	return gCtrlVars.UsbMicMute;
}

uint32_t MicMuteSet(uint32_t mute)
{
	gCtrlVars.UsbMicMute = mute;
	return mute;
}

uint32_t MicLeftVolumeGet()
{
	uint16_t l,r;
	l=0;
	r=0;
	l = gCtrlVars.UsbMicVolume*AUDIO_MAX_VOLUME/(63+1);
	return l;
}

uint32_t MicRightVolumeGet()
{
	uint16_t l,r;
	l=0;
	r=0;
	r =gCtrlVars.UsbMicVolume * (AUDIO_MAX_VOLUME/63);
	if(r > AUDIO_MAX_VOLUME)  r = AUDIO_MAX_VOLUME;
	return r;
}

uint32_t MicLeftVolumeSet(uint32_t Vol)
{
	gCtrlVars.UsbMicVolume = Vol /(AUDIO_MAX_VOLUME/63);
	if(gCtrlVars.UsbMicVolume > 63)  gCtrlVars.UsbMicVolume = 63;
	return 0;
}

uint32_t MicRigthVolumeSet(uint32_t Vol)
{
	uint16_t l,r;
	l = 0;
	r = 0;
	r = (Vol*0xFFF)/AUDIO_MAX_VOLUME;
    return 0;
}

uint32_t MicToSpeakerLeftVolumeGet()
{
	uint16_t l,r;
	l=0;
	r=0;
	l = gCtrlVars.UsbMicToSpeakerVolume*AUDIO_MAX_VOLUME/63;
	if(l > AUDIO_MAX_VOLUME)  l = AUDIO_MAX_VOLUME;
	return l;
}

uint32_t MicToSpeakerRightVolumeGet()
{
	uint16_t l,r;
	l=0;
	r=0;
	r =gCtrlVars.UsbMicToSpeakerVolume * (AUDIO_MAX_VOLUME/63);
	if(r > AUDIO_MAX_VOLUME)  r = AUDIO_MAX_VOLUME;
	return r;
}

uint32_t MicToSpeakerLeftVolumeSet(uint32_t Vol)
{
	gCtrlVars.UsbMicToSpeakerVolume = Vol /(AUDIO_MAX_VOLUME/63);
	if(gCtrlVars.UsbMicToSpeakerVolume > 63)  gCtrlVars.UsbMicToSpeakerVolume = 63;
	return 0;
}

uint32_t MicToSpeakerRigthVolumeSet(uint32_t Vol)
{
	uint16_t l,r;
	l = 0;
	r = 0;
	r = (Vol*0xFFF)/AUDIO_MAX_VOLUME;
    return 0;
}

void OTG_DeviceAudioInit()
{
	UsbAudioSpeaker.FuncLeftVolSet = SpeakerLeftVolumeSet;
	UsbAudioSpeaker.FuncLeftVolGet = SpeakerLeftVolumeGet;
	UsbAudioSpeaker.FuncRightVolSet = SpeakerRigthVolumeSet;
	UsbAudioSpeaker.FuncRightVolGet = SpeakerRightVolumeGet;
	UsbAudioSpeaker.FuncMuteGet = SpeakerMuteGet;
	UsbAudioSpeaker.FuncMuteSet = SpeakerMuteSet;
	UsbAudioSpeaker.FuncSampleRateGet = SpeakerSampleRateGet;
	UsbAudioSpeaker.FuncSampleRateSet = SpeakerSampleRateSet;


	UsbAudioMic.FuncLeftVolSet = MicLeftVolumeSet;
	UsbAudioMic.FuncLeftVolGet = MicLeftVolumeGet;
	UsbAudioMic.FuncRightVolSet = MicRigthVolumeSet;
	UsbAudioMic.FuncRightVolGet = MicRightVolumeGet;
	UsbAudioMic.FuncMuteGet = MicMuteGet;
	UsbAudioMic.FuncMuteSet = MicMuteSet;
	UsbAudioMic.FuncSampleRateGet = MicSampleRateGet;
	UsbAudioMic.FuncSampleRateSet = MicSampleRateSet;

    UsbAudioSpeaker.AltSet = 0;
}

void OTG_DeviceAudioRequest(void)
{
	//AUDIO控制接口组件ID号定义（必须与device_stor_audio_request.c中的定义保持一致！）
	#define AUDIO_SPEAKER_IT_ID		1
	#define AUDIO_SPEAKER_FU_ID		2	//控制MUTE、VOLUME
	#define AUDIO_SPEAKER_OT_ID		3
	#define AUDIO_MIC_IT_ID			4
	#define AUDIO_MIC_FU_ID			5
	#define AUDIO_MIC_SL_ID			6
    #define AUDIO_MIC_OT_ID			7
    #define AUDIO_MIX_ID			8
    #define AUDIO_MIX_FU_ID			9

	
	#define AudioCmd	((Setup[0] << 8) | Setup[1])
	#define Channel		Setup[2]
	#define Control		Setup[3]
	#define Entity		Setup[5]
	
	#define SET_CUR		0x2101
	#define SET_IDLE	0x210A
	#define GET_CUR		0xA181
	#define GET_MIN		0xA182
	#define GET_MAX		0xA183
	#define GET_RES		0xA184
	
	#define SET_CUR_EP	0x2201
	#define GET_CUR_EP	0xA281
	
	//AUDIO类请求处理
	if(AudioCmd == SET_CUR_EP)
	{
		OTG_DBG("Set samplerate\n");
		if(Setup[4] == 0x84)
		{
			UsbAudioMic.FuncSampleRateSet(Request[1]*256 + Request[0]);
		}
		else
		{
			UsbAudioSpeaker.FuncSampleRateSet(Request[1]*256 + Request[0]);
		}
		return;
	}
	if(AudioCmd == GET_CUR_EP)
	{
		uint32_t Temp = 0;
		OTG_DBG("Get samplerate\n");
		if(Setup[4] == 0x84)
		{
			Temp = UsbAudioMic.FuncSampleRateGet();
		}
		else
		{
			Temp =UsbAudioSpeaker.FuncSampleRateGet();
		}
		Setup[0] = (Temp>>0 ) & 0x000000FF;
		Setup[1] = (Temp>>8 ) & 0x000000FF;
		Setup[2] = (Temp>>16) & 0x000000FF;
		OTG_DeviceControlSend(Setup,3,3);
		return;
	}

	if((Entity == AUDIO_SPEAKER_FU_ID) && (Control == 0x01))
	{
		//Speaker mute的操作
		if(AudioCmd == GET_CUR)
		{
			Setup[0] = UsbAudioSpeaker.FuncMuteGet();
			OTG_DeviceControlSend(Setup,1,3);
		}
		else if(AudioCmd == SET_CUR)
		{
			OTG_DBG("Set speaker mute: %d\n", Request[0]);
			UsbAudioSpeaker.FuncMuteSet(Request[0]);
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if((Entity == AUDIO_SPEAKER_FU_ID) && (Control == 0x02))
	{
		//Speaker volume的操作
		if(AudioCmd == GET_MIN)
		{
			OTG_DBG("Get speaker min volume\n");
			OTG_DeviceSendResp(0x0000, 2);
		}
		else if(AudioCmd == GET_MAX)
		{
			OTG_DBG("Get speaker max volume\n");
			OTG_DeviceSendResp(AUDIO_MAX_VOLUME, 2);
		}
		else if(AudioCmd == GET_RES)
		{
			OTG_DBG("Get speaker res volume\n");
			OTG_DeviceSendResp(0x0001, 2);
		}
		else if(AudioCmd == GET_CUR)
		{
			uint32_t Vol = 0;
			if(Channel == 0x01)
			{
				Vol = UsbAudioSpeaker.FuncLeftVolGet();
			}
			else
			{
				Vol = UsbAudioSpeaker.FuncRightVolGet();
			}
			OTG_DeviceSendResp(Vol, 2);
		}
		else if(AudioCmd == SET_CUR)
		{
			uint32_t Temp = 0;
			Temp = (Request[1] & 0x7F) * 256 + Request[0];
			if(Setup[2] == 0x01)
			{
				UsbAudioSpeaker.FuncLeftVolSet(Temp);
			}
			else
			{
				UsbAudioSpeaker.FuncRightVolSet(Temp);
			}
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if((Entity == AUDIO_MIC_FU_ID) && (Control == 0x01))
	{
		//Mic mute的操作
		if(AudioCmd == GET_CUR)
		{
			uint32_t AudioMicMuteFlag;
			AudioMicMuteFlag = UsbAudioMic.FuncMuteGet();
			OTG_DeviceSendResp(AudioMicMuteFlag, 1);
			OTG_DBG("Get mic mute: %d\n", AudioMicMuteFlag);
		}
		else if(AudioCmd == SET_CUR)
		{
			OTG_DBG("Set mic mute: %d\n", Request[0]);
			UsbAudioMic.FuncMuteSet(Request[0]);
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if((Entity == AUDIO_MIC_FU_ID) && (Control == 0x02))
	{
		//Mic volume的操作
		if(AudioCmd == GET_MIN)
		{
			OTG_DBG("Get mic min volume\n");
			OTG_DeviceSendResp(0x0000, 2);
		}
		else if(AudioCmd == GET_MAX)
		{
			OTG_DBG("Get mic max volume\n");
			OTG_DeviceSendResp(AUDIO_MAX_VOLUME*4, 2);	//此处乘以4的原因请看本文件开头的注释说明
		}
		else if(AudioCmd == GET_RES)
		{
			OTG_DBG("Get mic res volume\n");
			OTG_DeviceSendResp(0x0001, 2);
		}
		else if(AudioCmd == GET_CUR)
		{
			uint32_t Vol = 0;
			if(Channel == 0x01)
			{
				Vol = UsbAudioMic.FuncLeftVolGet();
			}
			else
			{
				Vol = UsbAudioMic.FuncRightVolGet();
			}
			OTG_DeviceSendResp(Vol*4, 2);
		}
		else if(AudioCmd == SET_CUR)
		{
			uint32_t Vol = ((Request[1] & 0x7F) * 256 + Request[0])/4;;
			if(Setup[2] == 0x01)
			{
				UsbAudioMic.FuncLeftVolSet(Vol);
			}
			else
			{
				UsbAudioMic.FuncRightVolSet(Vol);
			}
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if((Entity == AUDIO_MIX_FU_ID) && (Control == 0x01))///for headset
	{
		//Mic mute的操作
		if(AudioCmd == GET_CUR)
		{
			OTG_DeviceSendResp(gCtrlVars.UsbMicToSpeakerMute, 1);
			OTG_DBG("Get mic mute: %d\n", gCtrlVars.UsbMicToSpeakerMute);
		}
		else if(AudioCmd == SET_CUR)
		{
			OTG_DBG("Set mic mute: %d\n", Request[0]);
			gCtrlVars.UsbMicToSpeakerMute = Request[0];
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if((Entity == AUDIO_MIX_FU_ID) && (Control == 0x02))///for headset
	{
		//Mic volume的操作
		if(AudioCmd == GET_MIN)
		{
			OTG_DBG("Get mic min volume\n");
			OTG_DeviceSendResp(0x0000, 2);
		}
		else if(AudioCmd == GET_MAX)
		{
			OTG_DBG("Get mic max volume\n");
			OTG_DeviceSendResp(AUDIO_MAX_VOLUME*4, 2);	//此处乘以4的原因请看本文件开头的注释说明
		}
		else if(AudioCmd == GET_RES)
		{
			OTG_DBG("Get mic res volume\n");
			OTG_DeviceSendResp(0x0001, 2);
		}
		else if(AudioCmd == GET_CUR)//mic to speaker volume
		{
			uint32_t Vol = 0;
			if(Channel == 0x01)
			{
				Vol = MicToSpeakerLeftVolumeGet();
			}
			else
			{
				Vol = MicToSpeakerRightVolumeGet();
			}
			OTG_DeviceSendResp(Vol*4, 2);
		}
		else if(AudioCmd == SET_CUR)//mic to speaker volume
		{
			uint32_t Vol = ((Request[1] & 0x7F) * 256 + Request[0])/4;;
			if(Setup[2] == 0x01)
			{
				MicToSpeakerLeftVolumeSet(Vol);
			}
			else
			{
				MicToSpeakerRigthVolumeSet(Vol);
			}
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if(Entity == AUDIO_MIC_SL_ID)
	{
		//Selector的操作
		if(AudioCmd == GET_CUR)
		{
			OTG_DBG("Get selector: 1\n");
			OTG_DeviceSendResp(0x01, 1);
		}
		else
		{
			OTG_DBG("%s %d\n",__FILE__,__LINE__);
		}
	}
	else if(AudioCmd == SET_IDLE)
	{
		OTG_DBG("Set idle\n");
	}	
	else
	{
		//其他AUDIO类的输入请求
		OTG_DBG("Unkown command! %02X %02X %02X %02X %02X %02X %02X %02X\n", Setup[0], Setup[1], Setup[2], Setup[3], Setup[4], Setup[5], Setup[6], Setup[7]);
		OTG_DeviceSendResp(0x0000, 1);
	}
}

#endif ///end of CFG_USB_EN
