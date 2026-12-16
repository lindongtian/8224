/**
 *****************************************************************************
 * @file     otg_device_audio.c
 * @author   Owen
 * @version  V1.0.0
 * @date     7-September-2017
 * @brief    device audio module driver interface
 *****************************************************************************
 * @attention
 *
 * <h2><center>&copy; COPYRIGHT 2017 MVSilicon </center></h2>
 */
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "debug.h"
#include "irqn.h"
#include "user_config.h"
#include "otg_device_hcd.h"
#include "mcu_circular_buf.h"
#include "otg_device_standard_request.h"
#include "usb_audio_interface.h"
#include "ctrlvars.h"
#include "resampler.h"
#include "otg_device_audio.h"
#include "sys_gpio.h"
#include "resampler_polyphase.h"
#if CFG_USB_EN
usb_audio_unit* get_ct=0;
usb_audio_unit* put_ct=0;
uint16_t 		usb_audio_sample   = 44100;

uint8_t			usb_audio_data_idx = 0;

#if CFG_USB_HW_MICRO_ADJUST
uint32_t gSysTick_1;
uint32_t DacTempTick = 0;
uint32_t AdcTempTick=0;

#define DAC_PLL_SEL       PLL_CLOCK1
#endif

extern uint32_t iso_mute_data_fram;
#if CFG_USB_IN_EN
extern usb_audio_unit	usb_audio_get;
#endif
#if CFG_USB_OUT_EN
extern usb_audio_unit	usb_audio_put;
#endif

//注意一下需要4字节对齐
#if CFG_USB_IN_EN
extern uint8_t iso_dac_buf[256*4];
extern uint8_t iso_dac_tmp[256*4];
#endif
#if CFG_USB_OUT_EN
extern uint8_t iso_adc_buf[256];
#endif
extern uint16_t AudioMicSampleRate;
extern uint16_t AudioDacSampleRate;
#if CFG_USB_RESAMPLE_EN
   ResamplerContext AudioResample;
   //ResamplerContext MicResample;
   ResamplerPolyphaseContext MicResample;//for ai_denoise
#endif
#if CFG_USB_OUT_EN
int16_t ReSampleBuff[512+512];/////512samples
#endif
uint16_t UsbMicResample(void *Buff,uint16_t Len,uint32_t channel);
uint16_t UsbAudioResample(void *Buff,uint16_t Len);

extern uint16_t gDeviceVID;
extern uint16_t gDevicePID;
extern UsbAudioSpeaker_ UsbAudioSpeaker;
extern UsbAudioSpeaker_ UsbAudioMic;
uint16_t usb_audio_sample_rate = CFG_SAMPLE_RATE;
uint16_t usb_mic_sample_rate = CFG_SAMPLE_RATE;
void downmix_8ch_2ch(int16_t* pcm_in, int16_t *pcm_out, int32_t n);
uint32_t SpeakerSampleRateGet();

uint8_t usb_speaker_fifo[320*4*4];
MCU_CIRCULAR_CONTEXT usb_fifo;
uint16_t AudioUSB_SetFifoData(void* Buf, uint16_t MaxLen);
uint16_t AudioUSB_GetFifoSpaceLen(void);
uint16_t AudioUSB_GetFifoData(void* Buf, uint16_t MaxLen);
uint16_t AudioUSB_GetFifoLen(void);

void AudioUSB_ModeSet(uint8_t USB_AUDIO_MDOE)
{
   	usb_audio_data_idx = 0;
   	//usb_device_example();
	OTG_DeviceModeSel(USB_AUDIO_MDOE,gDeviceVID,gDevicePID);
	OTG_DeviceInit();
	NVIC_EnableIRQ(Usb_IRQn);
}

void AudioUSB_GetInit(usb_audio_unit *usb_audio_get)
{
#if CFG_USB_IN_EN
	get_ct	=	NULL;

	MCUCircular_Config(&usb_fifo,usb_speaker_fifo, sizeof(usb_speaker_fifo));

	if(usb_audio_get)
	{
		if(usb_audio_get->fifo_addr)
		{
			MCUCircular_Config(&(usb_audio_get->ct), usb_audio_get->fifo_addr, usb_audio_get->fifo_size);
			get_ct = usb_audio_get;
		}
	}
#endif	
}

void AudioUSB_PutInit(usb_audio_unit * usb_audio_put)
{
#if CFG_USB_OUT_EN
	put_ct	=	NULL;
	if(usb_audio_put)
	{
		if(usb_audio_put->fifo_addr)
		{
			MCUCircular_Config(&(usb_audio_put->ct), usb_audio_put->fifo_addr, usb_audio_put->fifo_size);
			put_ct = usb_audio_put;
		}
	}
#endif	
}

uint16_t AudioUSB_GetDataRealLen(void)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	if(get_ct)
	{
		len = MCUCircular_GetDataLen(&(get_ct->ct));
	}
#endif
	return len/4;
}

uint16_t AudioUSB_GetDataLen(void)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	if(get_ct)
	{
		len = MCUCircular_GetDataLen(&(get_ct->ct));
	}

	if(len < gCtrlVars.SamplesPerFrame*4)
	{
		len = gCtrlVars.SamplesPerFrame*8;
   		//if(gCtrlVars.UsbRevTimerout==0)////return ,not clear data
		{
			//return 0;
		}
		if( (gCtrlVars.usb_online) && ( gCtrlVars.UsbRevTimerout) )////PC Online
		{
			len = 0; ///2=4ms
		}
	}
#endif
	return len/4;
}


uint16_t AudioUSB_GetData(void* Buf, uint16_t MaxLen)
{
#if CFG_USB_IN_EN
	uint16_t len = 0;

	if(get_ct)
	{
		len = MCUCircular_GetDataLen(&(get_ct->ct));
	}

	if(len > MaxLen * 4)
	{
		len = MaxLen * 4;
	}

	if(len < MaxLen*4)
   	{		
   		if(gCtrlVars.UsbRevTimerout)////return ,not clear data
		{
			return 0;
		}
		else///return ,clear data,'pop'
		{
		    if(get_ct)
	    	{
				MCUCircular_GetData(&(get_ct->ct), Buf, len);
	    	}
			return 0;
		}
   	}
   
	if(get_ct)
	{
		len = MCUCircular_GetData(&(get_ct->ct), Buf, len);
	}

    gCtrlVars.UsbRevTimerout = 2;///2=4ms

	return len/4;
#endif	
}

uint16_t AudioUSB_DataSet(void* Buf, uint16_t MaxLen)
{
#if CFG_USB_OUT_EN
	uint16_t len = 0,channel;

	channel = 2;

	if(put_ct)
	{
	    #if CFG_USB_OUT_STEREO_EN		
		MaxLen = UsbMicResample(Buf,MaxLen,2);
		len = MaxLen*4;
		channel = 4;
		#else        
		MaxLen = UsbMicResample(Buf,MaxLen,1);
		len = MaxLen*2;
		channel = 2;
        #endif

		if( iso_mute_data_fram < 50)
		{
			iso_mute_data_fram++;
		}
		
		if( iso_mute_data_fram < 2)////发送一段静音数据
		{
			MCUCircular_Config(&(put_ct->ct),put_ct->fifo_addr,put_ct->fifo_size);
		}

		#if CFG_USB_RESAMPLE_EN
			MCUCircular_PutData(&(put_ct->ct), (uint8_t *)ReSampleBuff, len);
		#else
	        MCUCircular_PutData(&(put_ct->ct), (uint8_t *)Buf, len);
		#endif

		MaxLen = len/channel;
	}
#endif	
	return MaxLen;

}


void HandleOnDeviceAudioRcvIsoPacket(void)
{
#if CFG_USB_IN_EN
	uint32_t len=0;
	uint32_t space_len;
	uint32_t Len;
	gCtrlVars.usb_downloading = 5;
#if  CFG_USB_MODE == AUDIO_SURROUND_7
	if(gCtrlVars.vb71==0)
	{
	OTG_DeviceISOReceive(DEVICE_ISO_OUT_EP, iso_dac_tmp, DEVICE_FS_ISO_OUT_MPS_VB, &Len);
	}
	else
	{
		OTG_DeviceISOReceive(DEVICE_ISO_OUT_EP, iso_dac_buf, DEVICE_FS_ISO_OUT_BPS, &len);
	}
#else
	OTG_DeviceISOReceive(DEVICE_ISO_OUT_EP, iso_dac_buf, DEVICE_FS_ISO_OUT_BPS, &len);
#endif

	if(gCtrlVars.UsbFirstData)
	{
		gCtrlVars.UsbFirstData--;
		return;
	}
	if( (len == 288) || (len == 264) || (len == 270) )
	{
		int i;
		uint8_t *in = (uint8_t*)iso_dac_buf;
		uint8_t *out = (uint8_t*)iso_dac_buf;
		int32_t s = 0;
		for(i=0;i<len;)
		{
			out[s+0] = in[i+1];
			out[s+1] = in[i+2];
			out[s+2] = in[i+4];
			out[s+3] = in[i+5];
			i = i+6;
			s = s+4;
		}
		len = (len/6)*4;
	}

#if  CFG_USB_MODE == AUDIO_SURROUND_7
	if(gCtrlVars.vb71==0)
	{
		downmix_8ch_2ch(iso_dac_tmp, iso_dac_buf, Len/8/2);

		len = Len/8/2*4;
	}
#endif
//	len = UsbAudioResample(iso_dac_buf,len/4) * 4;///////转采样率
//
//	space_len = MCUCircular_GetSpaceLen(&(get_ct->ct));
//
//
//
//	if(len >= space_len)
//	{
//		len = space_len;
//		//DBG("dn s\n");
//	}
//
//	MCUCircular_PutData(&(get_ct->ct), iso_dac_buf, len);


	space_len = AudioUSB_GetFifoSpaceLen();
	len /= 4;
	if(len >= space_len)
	{
	  len = space_len;
    }
	AudioUSB_SetFifoData(iso_dac_buf,len);

#endif
}

void HandleOnDeviceAudioSendIsoPacket(void)
{
#if CFG_USB_OUT_EN
/***********************/
#if  CFG_USB_OUT_STEREO_EN
    #define MONO_DIV       1///1=ST, 2=MONO
#else
    #define MONO_DIV       2///1=ST, 2=MONO
#endif
/***********************/
	uint16_t real_len,space_len;

    #if CFG_USB_HW_MICRO_ADJUST
    UsbOutSampleRateAdjust();
    #endif

	memset(iso_adc_buf,0,sizeof(iso_adc_buf));

	gCtrlVars.usb_uploading = 5;

	if(gCtrlVars.UsbMicSampleRate == 44100)
	{
		real_len = usb_audio_data_idx? 176/MONO_DIV : 180/MONO_DIV;

		if(++usb_audio_data_idx >= 10)
		{
			usb_audio_data_idx = 0;
		}
	}
	else
	{
		real_len = (gCtrlVars.UsbMicSampleRate << 2) / 1000/MONO_DIV;
	}

	space_len = MCUCircular_GetDataLen(&(put_ct->ct));//

	if(iso_mute_data_fram > 4)////发送一段静音数据
	{
	   MCUCircular_GetData(&(put_ct->ct), iso_adc_buf, real_len);
	}

	OTG_DeviceISOSend(DEVICE_ISO_IN_EP, iso_adc_buf, real_len);
	
#endif
}

uint16_t UsbAudioResample(void *Buff,uint16_t Len)
{
#if CFG_USB_IN_EN
#if CFG_USB_RESAMPLE_EN

    int32_t slen;

	if(gCtrlVars.sample_rate == gCtrlVars.UsbAudioSampleRate)
	{
		return Len;
	}

	if(usb_audio_sample_rate != gCtrlVars.UsbAudioSampleRate)
	{
		usb_audio_sample_rate = gCtrlVars.UsbAudioSampleRate;
		resampler_init(&AudioResample,2,gCtrlVars.UsbAudioSampleRate,gCtrlVars.sample_rate,0,0);/////注意单声道双声道
		DBG("Usb Audio Sample Rate Change,SampeRate = %05d\n",usb_audio_sample_rate);
	}

	slen = resampler_apply(&AudioResample, (int16_t *)Buff, (int16_t *)Buff,Len);///buf=512*2

	if(slen < 0)
	{
		Len = 0;
	}
	else
	{
		Len = slen;
	}
#endif
#endif
	return Len;
}

#if 1 //for ai_denoise
uint16_t UsbMicResample(void *Buff,uint16_t Len,uint32_t channel)
{
#if CFG_USB_OUT_EN
#if CFG_USB_RESAMPLE_EN
    int32_t slen;
    uint32_t ret;

	if(gCtrlVars.sample_rate == gCtrlVars.UsbMicSampleRate)
	{
		memcpy((void *)ReSampleBuff,(void *)Buff,Len*2*channel);
		return Len;
	}

	if(usb_mic_sample_rate != gCtrlVars.UsbMicSampleRate)
	{
		usb_mic_sample_rate = gCtrlVars.UsbMicSampleRate;

		ret = Get_Resampler_Polyphase(gCtrlVars.sample_rate,usb_mic_sample_rate);

		DBG("Usb  Mic Sample Rate Change,SampeRate = %05d\n",usb_mic_sample_rate);

		if(ret==0)
		{
			DBG("USB Mic SampleRate Error\n");
			usb_mic_sample_rate = 0;
			return 0;
		}
		else
		{
			resampler_polyphase_init(&MicResample, 2, ret);
		}
	}

	slen = resampler_polyphase_apply(&MicResample, (int16_t *)Buff, (int16_t *)ReSampleBuff,Len);///buf=512*2

	if(slen < 0)
	{
		Len = 0;
	}
	else
	{
		Len = slen;
	}
#endif

	return Len;
#else
	  return Len;
#endif
}

#else

uint16_t UsbMicResample(void *Buff,uint16_t Len,uint32_t channel)
{
#if CFG_USB_OUT_EN
#if CFG_USB_RESAMPLE_EN
    int32_t slen;

	if(gCtrlVars.sample_rate == gCtrlVars.UsbMicSampleRate)
	{
		memcpy((void *)ReSampleBuff,(void *)Buff,Len*2*channel);
		return Len;
	}

	if(usb_mic_sample_rate != gCtrlVars.UsbMicSampleRate)
	{
		usb_mic_sample_rate = gCtrlVars.UsbMicSampleRate;
		resampler_init(&MicResample,channel,gCtrlVars.sample_rate,gCtrlVars.UsbMicSampleRate,0,0);/////注意单声道双声道
		DBG("Usb  Mic Sample Rate Change,SampeRate = %05d\n",usb_mic_sample_rate);
	}

	slen = resampler_apply(&MicResample, (int16_t *)Buff, (int16_t *)ReSampleBuff,Len);///buf=512*2

	if(slen < 0)
	{
		Len = 0;
	}
	else
	{
		Len = slen;
	}
#endif

	return Len;
#else
	  return Len;
#endif
}
#endif //end of ifdef ai_denoise

void OTG_DAC_Init(void)
{
	 AudioDAC_ClearBuff();
     usb_audio_sample_rate = 0;
     gCtrlVars.UsbRevTimerout = 0;
	 #if CFG_USB_HW_MICRO_ADJUST
     DacTempTick = gSysTick_1;
	 #endif
     gCtrlVars.UsbFirstData = 10;
	 #if CFG_USB_IN_EN
     AudioUSB_GetInit(&usb_audio_get);
	 #endif
     //DBG("Usb Audio Sample Rate  = %05d\n",gCtrlVars.UsbAudioSampleRate);
 }

void OTG_ADC_Init(void)
{
     usb_mic_sample_rate = 0;
     iso_mute_data_fram = 0;
     usb_audio_data_idx =0;
	 #if CFG_USB_HW_MICRO_ADJUST
     AdcTempTick = gSysTick_1;
	 #endif
	 #if CFG_USB_OUT_EN
     AudioUSB_PutInit(&usb_audio_put);
	 #endif
     //DBG("Usb Mic Sample Rate  = %05d\n",gCtrlVars.UsbMicSampleRate);
}

void AudioUSB_DataSetX(void* StereoPcmData, void* MonoPcmData, uint16_t MaxLen)
{
	uint16_t fram,i,samples;

    #if CFG_USB_OUT_STEREO_EN
	if(StereoPcmData==NULL)
	{
		return;
	}
    #else
	if(MonoPcmData==NULL)
	{
		return;
	}
    #endif

	fram = gCtrlVars.SamplesPerFrame/MAX_FRAME_SAMPLES;

	samples = MAX_FRAME_SAMPLES;

	for(i = 0; i < fram; i++)
	{
		#if CFG_USB_OUT_STEREO_EN
		AudioUSB_DataSet((uint8_t *)(StereoPcmData + i * MAX_FRAME_SAMPLES * 4), samples);
		#else
		AudioUSB_DataSet((uint8_t *)(MonoPcmData + i * MAX_FRAME_SAMPLES * 2), samples);
		#endif
	}

	samples = gCtrlVars.SamplesPerFrame % MAX_FRAME_SAMPLES;

	i = fram;

	if(samples > 0)
	{
		#if CFG_USB_OUT_STEREO_EN
		AudioUSB_DataSet((uint8_t *)(StereoPcmData + i * MAX_FRAME_SAMPLES * 4), samples);
		#else
		AudioUSB_DataSet((uint8_t *)(MonoPcmData + i * MAX_FRAME_SAMPLES * 2), samples);
		#endif
	}
}

#if CFG_USB_HW_MICRO_ADJUST
void UsbOutSampleRateAdjust(void)
{
#if CFG_USB_OUT_EN
	#define ADC_BUFF_SIZE usb_audio_put.fifo_size

	uint16_t len;

	if((gCtrlVars.usb_downloading == 0) && (gCtrlVars.usb_uploading == 0))
	{
		if(gCtrlVars.usb_out_sample_adjust)
		{
		   gCtrlVars.usb_out_sample_adjust = 0;
		   
		   Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,0);////无数据传输禁止采样率微调
		}
		AdcTempTick = gSysTick_1;
		return;
	}

	if(gCtrlVars.usb_downloading)
	{
		return;
	}

	if((gSysTick_1 - AdcTempTick) > 50)
	{
		AdcTempTick = gSysTick_1;
		gCtrlVars.usb_out_sample_adjust = 1;
		
		len = MCUCircular_GetDataLen(&(usb_audio_put.ct));
		// DBG("out len=%d\n",len);
		if(len >= (ADC_BUFF_SIZE/8)*7)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,30);
			//DBG("07\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*6)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,20);
			//DBG("06\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*5)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,10);
			//DBG("05\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*4)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,0);
			//DBG("04\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*3)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,10);
			// DBG("03\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*2)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,20);
			// DBG("02\n");
		}
		else if(len >= (ADC_BUFF_SIZE/8)*1)
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,30);
			// DBG("01\n");
		}
		else
		{
			Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,40);
			//DBG("00\n");
		}
	}
#endif
}

void UsbInSampleRateAdjust(void)
{
#if CFG_USB_IN_EN
	#define DAC_BUFF_SIZE     usb_audio_get.fifo_size
	
	if((gCtrlVars.usb_downloading == 0) && (gCtrlVars.usb_uploading == 0))
	{
	    if(gCtrlVars.usb_in_sample_adjust)
	    {
	       gCtrlVars.usb_in_sample_adjust = 0;
		   
		   Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,0);////无数据传输禁止采样率微调
	    }
		DacTempTick = gSysTick_1;
		return;
	}

	if(gCtrlVars.UsbRevTimerout == 2)
	{
		if((gSysTick_1 - DacTempTick) > 50)
		{
			uint32_t len;

			DacTempTick = gSysTick_1;

			gCtrlVars.usb_in_sample_adjust = 1;
			
			len = MCUCircular_GetDataLen(&usb_audio_get.ct);
                        //DBG("in len=%d\n",len);
			if(len >= (DAC_BUFF_SIZE/8)*7)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,30);
				//DBG("17\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*6)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,20);
				//DBG("16\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*5)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,1,10);
				//DBG("15\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*4)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,0);
				//DBG("14\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*3)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,10);
				//DBG("13\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*2)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,20);
				//DBG("12\n");
			}
			else if(len >= (DAC_BUFF_SIZE/8)*1)
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,30);
				//DBG("11\n");
			}
			else
			{
				Clock_AudioPllClockAdjust(DAC_PLL_SEL,0,40);
				//DBG("10\n");
			}
		}
	}
#endif/////end of if CFG_USB_EN
}
#endif

int16_t* AudioUSB_GetDataX(void* Buf, uint16_t MaxLen)
{
#if CFG_USB_IN_EN
	uint16_t len = 0;

    if(Buf == NULL) return NULL;

	if(get_ct)
	{
		len = MCUCircular_GetDataLen(&(get_ct->ct));
	}

	if(len > MaxLen * 4)
	{
		len = MaxLen * 4;
	}

	if(len < MaxLen*4)
   	{

   		if(gCtrlVars.UsbRevTimerout)////return ,not clear data
		{
			return NULL;
		}
		else///return ,clear data,'pop'
		{
		    if(get_ct)
	    	{
				MCUCircular_GetData(&(get_ct->ct), Buf, len);
	    	}
			return NULL;
		}
		return NULL;
   	}

	if(get_ct)
	{
		len = MCUCircular_GetData(&(get_ct->ct), Buf, len);
	}

    gCtrlVars.UsbRevTimerout = 2;///2=4ms

	return Buf;
#endif
}

//----------------------//

uint16_t AudioUSB_GetFifoLen(void)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	len = MCUCircular_GetDataLen(&usb_fifo);
#endif
	return len/4;
}

uint16_t AudioUSB_GetFifoData(void* Buf, uint16_t MaxLen)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	len = MCUCircular_GetData(&usb_fifo, Buf, MaxLen*4);
#endif
	return len/4;
}

uint16_t AudioUSB_GetFifoSpaceLen(void)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	len = MCUCircular_GetSpaceLen(&usb_fifo);
#endif
	return len/4;
}

uint16_t AudioUSB_SetFifoData(void* Buf, uint16_t MaxLen)
{
	uint16_t len = 0;
#if CFG_USB_IN_EN
	MCUCircular_PutData(&usb_fifo, Buf, MaxLen*4);
#endif
	return len/4;
}

uint16_t src_buf[128*2+64];
void UsbAudioSRC(void)
{
	uint16_t len,space_len,i,slen;
	if((gCtrlVars.usb_downloading == 0))
	{
		return;
	}
	slen = AudioUSB_GetFifoLen()/128;

	for(i  =0; i < slen; i++)
	{
		AudioUSB_GetFifoData(src_buf,128);

		len = UsbAudioResample(src_buf,128) * 4;///////转采样率

		space_len = MCUCircular_GetSpaceLen(&(get_ct->ct));

		if(len >= space_len)
		{
			len = space_len;
			//DBG("dn s\n");
		}

		MCUCircular_PutData(&(get_ct->ct), src_buf, len);
	}
}

#endif/////end of CFG_USB_EN
