/**
 **************************************************************************************
 * @file    adc_example.c
 * @brief   adc example
 *
 * @author  Sam
 * @version V1.0.0
 *
 * $Created: 2016-11-30 11:30:00$
 *
 * @copyright Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */
#include <stdlib.h>
#include <nds32_intrinsic.h>
#include <string.h>
#include "math.h"
#include "type.h"
#include "debug.h"
#include "delay.h"
#include "gpio.h"
#include "uarts.h"
#include "uarts_interface.h"
#include "type.h"
#include "debug.h"
#include "timeout.h"
#include "clk.h"
#include "dma.h"
#include "i2s.h"
#include "spdif.h"
#include "watchdog.h"
#include "remap.h"
#include "spi_flash.h"
#include "chip_info.h"
#include "user_config.h"
#include "resampler.h"
#include "ctrlvars.h"

#if CFG_SPDIF_IN_EN || CFG_SPDIF_OUT_EN

#include "mcu_circular_buf.h"

typedef struct __Spdif_audio_UNIT
{
	MCU_CIRCULAR_CONTEXT  ct;
	uint8_t				 *fifo_addr;
	uint16_t 			  fifo_size;

} Spdif_audio_unit;

#if CFG_SPDIF_IN_EN

Spdif_audio_unit* Spdif_get_ct;

ResamplerContext	SpdifResamplerCt;

Spdif_audio_unit	SpdifIn_audio_get;

ResamplerContext	SpdifIn_Resample;

int16_t Spdif_in_buff[CFG_MAX_SAMPLES_PER_FRAME*8];////config.h

int16_t Spdif_get_buff[64*4*1];////16----192

bool SpdifLockFlag = FALSE; //SPDIF已插入标志

uint32_t spdif_sample_rate;
uint32_t SpdifSampleRateCheckFlg;
uint32_t SpdifDmaWritePtr;
uint32_t SpdifDmaReadPtr;
uint32_t SpdifSampleRateFromSW;
uint32_t SpdifPreSample;
static uint32_t SampleRateAdjustEn = 1;
uint32_t SPDIF_FIFO_LEN;
TIMER LockCheckTimer;
#endif //////#if CFG_SPDIF_IN_EN

#if CFG_SPDIF_OUT_EN
int32_t spdif_out_buff[1024];
#endif

extern uint8_t DmaChannelMap[28];

extern const uint32_t SupportSampleRateList[13];

uint16_t AudioSPDIF_Resample(void *Buff,uint16_t Len);

void AudioSpdif_GetInit(Spdif_audio_unit *Spdif_audio_get)
{
#if CFG_SPDIF_IN_EN

	Spdif_get_ct = NULL;

	if(Spdif_audio_get)
	{
		if(Spdif_audio_get->fifo_addr)
		{
			MCUCircular_Config(&(Spdif_audio_get->ct), Spdif_audio_get->fifo_addr, Spdif_audio_get->fifo_size);
			Spdif_get_ct = Spdif_audio_get;
		}
	}

#endif
}

void AudioSPDIF_TXInit(uint32_t SpdifPin,uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize)
{
	if(SpdifPin == SPDIF_ANA_INPUT_A27)
	{
		//spdif config
	    GPIO_PortAModeSet(CFG_SPDIF0_OUT_PIN, CFG_SPDIF0_OUT_MUX_SEL);/////out pin EN
	}
	else
	{
		DBG("SPDIF Out Pin Sel Err\n");
		return;
	}

	SPDIF_TXInit(1, 1, 0, 10);
	DMA_CircularConfig(PERIPHERAL_ID_SPDIF_TX, PcmFifoSize/2, PcmFifo, PcmFifoSize);
	SPDIF_SampleRateSet(SampleRate);
	SPDIF_ModuleEnable();
	DMA_ChannelEnable(PERIPHERAL_ID_SPDIF_TX);

}

void AudioSPDIF_RXInit(uint32_t SpdifPin,uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize)
{
#if CFG_SPDIF_IN_EN
	int32_t err;

	SPDIF_AnalogModuleDisable();

	if(SpdifPin == SPDIF_ANA_INPUT_A25)//GPIOA25
	{
		//spdif config
		SPDIF_AnalogModuleEnable(SPDIF_ANA_INPUT_A25, SPDIF_ANA_LEVEL_300mVpp);
		GPIO_RegOneBitClear(CFG_SPDIF0_IN_IE, CFG_SPDIF0_IN_PIN_MUX_SEL);
		GPIO_RegOneBitClear(CFG_SPDIF0_IN_OE, CFG_SPDIF0_IN_PIN_MUX_SEL);
	    GPIO_PortAModeSet(CFG_SPDIF0_IN_PIN, CFG_SPDIF0_IN_PIN_MUX);/////in pin EN
	}
	else if(SpdifPin == SPDIF_ANA_INPUT_A28)//GPIOA28
	{
		//spdif config
		SPDIF_AnalogModuleEnable(SPDIF_ANA_INPUT_A28, SPDIF_ANA_LEVEL_300mVpp);
		GPIO_RegOneBitClear(CFG_SPDIF1_IN_IE, CFG_SPDIF1_IN_PIN_MUX_SEL);
		GPIO_RegOneBitClear(CFG_SPDIF1_IN_OE, CFG_SPDIF1_IN_PIN_MUX_SEL);
	    GPIO_PortAModeSet(CFG_SPDIF1_IN_PIN, CFG_SPDIF1_IN_PIN_MUX);/////in pin EN
	}
	else if(SpdifPin == SPDIF_ANA_INPUT_A26)//GPIOA26
	{
		//spdif config
		SPDIF_AnalogModuleEnable(SPDIF_ANA_INPUT_A26, SPDIF_ANA_LEVEL_300mVpp);
		GPIO_RegOneBitClear(CFG_SPDIF2_IN_IE, CFG_SPDIF2_IN_PIN_MUX_SEL);
		GPIO_RegOneBitClear(CFG_SPDIF2_IN_OE, CFG_SPDIF2_IN_PIN_MUX_SEL);
	    GPIO_PortAModeSet(CFG_SPDIF2_IN_PIN, CFG_SPDIF2_IN_PIN_MUX);/////in pin EN
	}
	else if(SpdifPin == SPDIF_ANA_INPUT_A27)//GPIOA27
	{
		//spdif config
		SPDIF_AnalogModuleEnable(SPDIF_ANA_INPUT_A27, SPDIF_ANA_LEVEL_300mVpp);
		GPIO_RegOneBitClear(CFG_SPDIF3_IN_IE, CFG_SPDIF3_IN_PIN_MUX_SEL);
		GPIO_RegOneBitClear(CFG_SPDIF3_IN_OE, CFG_SPDIF3_IN_PIN_MUX_SEL);
	    GPIO_PortAModeSet(CFG_SPDIF3_IN_PIN, CFG_SPDIF3_IN_PIN_MUX);/////in pin EN
	}
	else 
	{
		DBG("SPDIF Input Pin Sel Err\n");
		return;
	}

    #if CFG_DEBUG_EN
	if(DmaChannelMap[8] == 255)
	{
	    DBG("Waring  SPDIF RX DMA Not Open\n");
	}
    #endif

	SPDIF_RXInit(1, 0, 0);
	DMA_CircularConfig(PERIPHERAL_ID_SPDIF_RX, PcmFifoSize/2, PcmFifo, PcmFifoSize);
	SPDIF_ModuleEnable();

	DMA_ChannelEnable(PERIPHERAL_ID_SPDIF_RX);

	SPDIF_FIFO_LEN = PcmFifoSize;
	SpdifSampleRateCheckFlg = 0;
	SpdifDmaWritePtr = 0;
	SpdifDmaReadPtr = 0;
	SpdifSampleRateFromSW = 0;
	SpdifPreSample = 0;
	spdif_sample_rate = 48000;

	SpdifIn_audio_get.fifo_addr	= (uint8_t *)Spdif_in_buff;
	SpdifIn_audio_get.fifo_size    = sizeof(Spdif_in_buff);	
	AudioSpdif_GetInit(&SpdifIn_audio_get);

	err = resampler_init(&SpdifResamplerCt, 2, spdif_sample_rate, gCtrlVars.sample_rate, 0, 0);

	if(err == RESAMPLER_ERROR_OK)
	{
		DBG("SPDIF Resample ok\n");
	}
	else
	{
		DBG("SPDIF Resample fail\n");
	}
	TimeOutSet(&LockCheckTimer, 3);
#endif/////#if CFG_SPDIF_IN_EN
}

uint16_t AudioSPDIF_GetData(void* Buf, uint16_t MaxLen)
{
	uint16_t Len = 0;

#if CFG_SPDIF_IN_EN
	if(Spdif_get_ct)
    {
	   Len = MCUCircular_GetDataLen(&Spdif_get_ct->ct);

	   if(Len < MaxLen*4)
	   {
		   return 0;
	   }

	   Len = MCUCircular_GetData(&(Spdif_get_ct->ct), Buf, MaxLen*4);
    }
#endif
	return Len/4;
}

void AudioSPDIF_DataSet(uint32_t samplerate, void* Buf, uint16_t MaxLen)
{
	uint16_t Len=0;

#if CFG_SPDIF_OUT_EN

	if(Buf==NULL)  return;

	Len = MaxLen*4;

	if(((DMA_CircularSpaceLenGet(PERIPHERAL_ID_SPDIF_TX) / 8) * 8) >= MaxLen *8)/////768 * 8)
	{
		Len = SPDIF_PCMDataToSPDIFData((int32_t *)Buf, Len, (int32_t *)spdif_out_buff, SPDIF_WORDLTH_16BIT);

		DMA_CircularDataPut(PERIPHERAL_ID_SPDIF_TX, spdif_out_buff, Len);
	}

#endif

}

uint16_t AudioSPDIF_GetSpaceLen(void)
{

	return DMA_CircularSpaceLenGet(PERIPHERAL_ID_SPDIF_RX)/4;
}


uint16_t AudioSPDIF_GetDataLen(void)
{
#if CFG_SPDIF_IN_EN
	if(Spdif_get_ct)
	{
		MCUCircular_GetDataLen(&Spdif_get_ct->ct);

		return gCtrlVars.SamplesPerFrame*4;

	}
	else
	{
		return gCtrlVars.SamplesPerFrame+1;//return DMA_CircularDataLenGet(PERIPHERAL_ID_SPDIF_RX) / 8;
	}
#else
	return gCtrlVars.SamplesPerFrame*8;
#endif
}

#endif ///end of #if CFG_SPDIF_IN_EN

#define SPDIF_PLL_SEL       PLL_CLK_1

void AudioSPDIF_SampleRateAdjustDisable(void)
{
#if CFG_SPDIF_IN_EN

	if(SampleRateAdjustEn) return;

	if(SpdifLockFlag == TRUE) return;

	SampleRateAdjustEn = 0;

	Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,0,0);//1

#endif
}

void AudioSPDIF_SampleRateAdjust(void)
{
	///for usb,for i2s in,only i2s,must PLL_CLK_2/////
#if CFG_SPDIF_IN_EN

	#define SPDIF_BUFF_SIZE Spdif_get_ct->fifo_size


	uint16_t len;
	   ///////此函数仅调用对时间不作要求的功能////要求偶数次定时器//
    #define  SPDIF_DECTED_DLY	 1
	static TIMER SPDIFDeviceTimer;
	static uint8_t SPDIFDeviceInit=0;
	if(SPDIFDeviceInit==0)
	{
		SPDIFDeviceInit = 1;
		TimeOutSet(&SPDIFDeviceTimer, 0);
		return ;
	}

	if(!IsTimeOut(&SPDIFDeviceTimer)) return;

	TimeOutSet(&SPDIFDeviceTimer, SPDIF_DECTED_DLY);

	SampleRateAdjustEn = 1;

	len =  MCUCircular_GetDataLen(&Spdif_get_ct->ct);

	if(len >= (SPDIF_BUFF_SIZE/8)*7)//896
	{
		Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,1,5);//3
		//DBG("+00\n");
	}
	else if(len < (SPDIF_BUFF_SIZE/8)*3)//768
	{
		Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,0,1);//2
		//DBG("-02\n");
	}
	else if(len < (SPDIF_BUFF_SIZE/16))//768
	{
		Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,0,2);//2
		//DBG("-01\n");
	}
	else if(len < (SPDIF_BUFF_SIZE/32))//768
	{
		Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,0,3);//2
		//DBG("-00\n");
	}
	else
	{
		Clock_AudioPllClockAdjust(SPDIF_PLL_SEL,0,0);//1
		//DBG("00\n");
	}
#endif
}

uint16_t AudioSPDIF_Resample(void *Buff,uint16_t Len)
{
#if CFG_SPDIF_IN_EN

	int32_t slen;

	if(Len > 128)
	{
		DBG("samples > 128,err\n");
		return 0;
	}

	slen = resampler_apply(&SpdifResamplerCt, (int16_t *)Buff, (int16_t *)Buff,Len);///buf=512*2

	if( slen < 0)
	{
		return 0;
	}

	Len = slen;
#endif

	return Len;
}


void SpdifSampleRateCheckBySW(void)
{
#if CFG_SPDIF_IN_EN
	uint32_t len,diff;
	uint32_t CurSample;
	{
		if(SpdifSampleRateCheckFlg)
		{
			SpdifDmaWritePtr = DMA_CircularWritePtrGet(PERIPHERAL_ID_SPDIF_RX);

			if(SpdifDmaWritePtr > SpdifDmaReadPtr)
			{
				len = SpdifDmaWritePtr - SpdifDmaReadPtr;
			}
			else
			{
				len = SPDIF_FIFO_LEN - SpdifDmaReadPtr + SpdifDmaWritePtr;
			}

			SpdifDmaReadPtr = SpdifDmaWritePtr;

			CurSample = len / 8;

			diff = CurSample > SpdifPreSample? CurSample-SpdifPreSample:SpdifPreSample-CurSample;

			if(diff < 10)
			{
				if((CurSample >= 182) && (CurSample < 200))
				{
					SpdifSampleRateFromSW = 192000;
				}
				else if((CurSample > 160) && (CurSample < 182))
				{
					SpdifSampleRateFromSW = 176400;
				}
				else
				{
					SpdifSampleRateFromSW = 0;
				}
			}

			SpdifPreSample = CurSample;
		}
	}
#endif////#if CFG_SPDIF_IN_EN
}


uint16_t AudioSPDIF_GetDataInMainLoop(void* Buf, uint16_t MaxLen)
{
    int16_t Len = 0;

#if CFG_SPDIF_IN_EN

    if(Buf == NULL)
    {
    	return 0;
    }
	Len = DMA_CircularDataLenGet(PERIPHERAL_ID_SPDIF_RX) / 8;
	//清除残留数据，消杂音
    if(Len < MaxLen)///err
	{
    	if(Len ==0 )
    	{
			return 0;
    	}
    	if(gCtrlVars.SpdifTimerout==0)/////clear last data
    	{
			Len = DMA_CircularDataGet(PERIPHERAL_ID_SPDIF_RX, Buf, MaxLen*8);
    	}
		return 0;
	}

    gCtrlVars.SpdifTimerout = 2;

    if(Len < MaxLen)
    {
    	MaxLen = Len;
    }

	Len = DMA_CircularDataGet(PERIPHERAL_ID_SPDIF_RX, Buf, MaxLen*8);

	Len = SPDIF_SPDIFDataToPCMData((int32_t *)Buf, Len, (int32_t *)Buf, SPDIF_WORDLTH_16BIT);

	if(Len < 0)
	{
       return 0;
	}

	Len /= 4;

	Len = AudioSPDIF_Resample(Buf,Len);

	Len *= 4;
	
	if(Spdif_get_ct)
	{
		MCUCircular_PutData(&(Spdif_get_ct->ct), Buf, Len);
	}

#endif

	return Len/4;
	
}


void SPDIFProcess(void)
{
#if CFG_SPDIF_IN_EN

    static int32_t RetVal=-256;	
    uint16_t i;

    //SpdifSampleRateCheckBySW();
    if(!IsTimeOut(&LockCheckTimer))
	{
		return;
	}
	if(SpdifLockFlag && !SPDIF_FlagStatusGet(LOCK_FLAG_STATUS))
	{
		DBG("SPDIF RX UNLOCK!\n");
		//WaitUs(500);
		TimeOutSet(&LockCheckTimer, 3);//若同轴模式下出现电源干扰导致的SPDIF信号卡顿问题，需要调小这个定时时间!!!!
		SpdifLockFlag = FALSE;
		gCtrlVars.spdif_lock_status = FALSE;
		SpdifIn_audio_get.fifo_addr	= (uint8_t *)Spdif_in_buff;
		SpdifIn_audio_get.fifo_size    = sizeof(Spdif_in_buff);
		AudioSpdif_GetInit(&SpdifIn_audio_get);			
	}
	if(!SpdifLockFlag && SPDIF_FlagStatusGet(LOCK_FLAG_STATUS))
	{
		DBG("SPDIF RX LOCK!\n");
		//WaitUs(500);
		TimeOutSet(&LockCheckTimer, 3);//若同轴模式下出现电源干扰导致的SPDIF信号卡顿问题，需要调小这个定时时间!!!!		
		SpdifLockFlag = TRUE;
		gCtrlVars.spdif_lock_status = TRUE;		
	}

	//监控SPDIF RX采样率是否改变
	if(SpdifLockFlag == TRUE)
	{
		if(SpdifSampleRateFromSW==0)///
		{
			if(spdif_sample_rate != SPDIF_SampleRateGet())
		    {
				spdif_sample_rate = SPDIF_SampleRateGet();

			    DBG("Current sample rate: %ld\n", spdif_sample_rate);

			    SpdifIn_audio_get.fifo_addr	= (uint8_t *)Spdif_in_buff;
			    SpdifIn_audio_get.fifo_size    = sizeof(Spdif_in_buff);
			    AudioSpdif_GetInit(&SpdifIn_audio_get);

                RetVal = resampler_init(&SpdifResamplerCt, 2, spdif_sample_rate, gCtrlVars.sample_rate, 0, 0);

        	    if(RetVal == RESAMPLER_ERROR_OK)
				{
					DBG("SPDIF Resample ok\n");
				}
				else
				{
					DBG("SPDIF Resample fail\n");
				}

				if(spdif_sample_rate > 96000)
				{
					SpdifSampleRateCheckFlg = 1;
				}
				else
				{
					SpdifSampleRateCheckFlg = 0;
				}
			}
		}

		if((SpdifSampleRateCheckFlg) && (spdif_sample_rate != SpdifSampleRateFromSW))
		{
			if((SpdifSampleRateFromSW == 192000) || (SpdifSampleRateFromSW == 176400))
			{
			    SpdifIn_audio_get.fifo_addr	= (uint8_t *)Spdif_in_buff;
			    SpdifIn_audio_get.fifo_size    = sizeof(Spdif_in_buff);
			    AudioSpdif_GetInit(&SpdifIn_audio_get);

				spdif_sample_rate = SpdifSampleRateFromSW;
			    DBG("2 SampleRate: %d\n",spdif_sample_rate);

	            RetVal = resampler_init(&SpdifResamplerCt, 2, spdif_sample_rate, gCtrlVars.sample_rate, 0, 0);

	        	if(RetVal == RESAMPLER_ERROR_OK)
	        	{
	        		DBG("2 SPDIF Resample ok\n");
	        	}
	        	else
	        	{
	        		DBG("2 SPDIF Resample fail\n");
	        	}
			}
		 }

		for(i = 0; i < sizeof(SupportSampleRateList)/sizeof(SupportSampleRateList[0]); i++)
		{
			if(spdif_sample_rate == SupportSampleRateList[i])
			{
				gCtrlVars.spdif_sample_rate = i;
				break;
			}
		}

		AudioSPDIF_GetDataInMainLoop(&Spdif_get_buff[0], 32*1);

		AudioSPDIF_SampleRateAdjust();

	}

	AudioSPDIF_SampleRateAdjustDisable();

#endif////#if CFG_SPDIF_IN_EN

}


int16_t* AudioSPDIF_GetDataX(void *Buf,uint16_t MaxLen)
{
     #if CFG_SPDIF_IN_EN
	 uint16_t len;
	 if(gCtrlVars.spdif_en != 1 ) return NULL;

     if(Buf==NULL)  return NULL;
	 
     len = AudioSPDIF_GetData(Buf, MaxLen);
	 
     if(len < MaxLen)
       {
          return NULL;
       }
	 else
	   {
	 	  return Buf;
	   }
    #else
    return NULL;
    #endif	
}

	
