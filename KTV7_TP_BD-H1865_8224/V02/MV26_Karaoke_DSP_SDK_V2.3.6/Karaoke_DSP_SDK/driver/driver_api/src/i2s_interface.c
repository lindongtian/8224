/**
 **************************************************************************************
 * @file    audioI2S_interface.c
 * @brief   audio I2S interface
 * 
 * @author
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#include <stdint.h>
#include <string.h>
#include "debug.h"
#include "type.h"
#include "i2s.h"
#include "dma.h"
#include "clk.h"
#include "gpio.h"
#include "user_config.h"
#include "resampler.h"
#include "timeout.h"
#include "config.h"
#include "dac.h"
#include "mcu_circular_buf.h"
#include "sra.h"
#include "ctrlvars.h"

#define I2S_SAMPLES  48

extern const uint32_t SupportSampleRateList[13];

static uint32_t I2SSampleRateAdjustEn =1;
void AudioI2S_SampleRateAdjustDisable(void);
void AudioI2S_SampleRateAdjust(void);
uint8_t AudioI2S_GetSampleRate(I2S_MODULE I2SModuleIdx, uint32_t *sample_rate);
typedef struct __I2S_audio_UNIT
{
	MCU_CIRCULAR_CONTEXT  ct;
	uint8_t				 *fifo_addr;
	uint16_t 			  fifo_size;

} I2s_audio_unit;

#if CFG_I2S0_RESAMPLE_EN
I2s_audio_unit* I2s0_get_ct;
I2s_audio_unit	I2s0_audio_get;
int16_t i2s0_in_buff[CFG_MAX_SAMPLES_PER_FRAME*8];
int16_t i2s0_in_temp[I2S_SAMPLES*4*2*2];
ResamplerContext	I2S0Resample;

uint32_t i2s0_sample_rate;
uint32_t I2s0SampleRateCheckFlg;
uint32_t I2s0DmaWritePtr;
uint32_t I2s0DmaReadPtr;
uint32_t I2s0SampleRateFromSW = CFG_SAMPLE_RATE_44K;
uint32_t I2s0PreSample;
uint32_t I2S0_FIFO_LEN;


#if CFG_I2S0_OUT_EN
	int16_t i2s0_out_buff[CFG_MAX_SAMPLES_PER_FRAME*8];
	int16_t i2s0_out_temp[I2S_SAMPLES*4*2*2];
	MCU_CIRCULAR_CONTEXT i2s0_out_ct;
	ResamplerContext	I2S0OutResample;

#endif
uint16_t AudioI2S_OutResample(I2S_MODULE I2SModuleIdx, void *Buff,uint16_t Len);
#endif

#if CFG_I2S1_RESAMPLE_EN
I2s_audio_unit* I2s1_get_ct;
I2s_audio_unit	I2s1_audio_get;
int16_t i2s1_in_buff[CFG_MAX_SAMPLES_PER_FRAME*8];
int16_t i2s1_in_temp[I2S_SAMPLES*4*2*2];
ResamplerContext	I2S1Resample;

uint32_t i2s1_sample_rate;
uint32_t I2s1SampleRateCheckFlg;
uint32_t I2s1DmaWritePtr;
uint32_t I2s1DmaReadPtr;
uint32_t I2s1SampleRateFromSW = CFG_SAMPLE_RATE_44K;
uint32_t I2s1PreSample;
uint32_t I2S1_FIFO_LEN;
#endif

#if CFG_I2S0_IN_EN || CFG_I2S1_IN_EN
int16_t i2s_get_buff[I2S_SAMPLES*4*2];
#endif

#if CFG_I2S0_OUT_EN && CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN
SRAContext I2S0_OutsraObj;//软件微调pcm采样点数，结构体。
MCU_CIRCULAR_CONTEXT i2s0_buff;
int16_t sra_i2s0_out_buff[CFG_MAX_SAMPLES_PER_FRAME*8];///==dac0 out buff
int16_t sra_i2s_in_buf[128*2+64];///Temp buff
int16_t sra_i2s_out_buf[128*2+64];///Temp buff
#endif

#if CFG_I2S0_IN_EN && CFG_I2S0_SRA_EN ////SRA
SRAContext I2S0_SraObj;
uint8_t i2s0_pcm_in[SRA_BLOCK*4+32];
uint8_t i2s0_pcm_out[SRA_BLOCK*4+32];

MCU_CIRCULAR_CONTEXT I2S0_SraFifo;
uint8_t I2S0_Sra_Fifo[512*2*2*4];
#endif

//16K~~96K
void AudioI2S_ResampleInit(I2S_MODULE I2SModuleIdx ,I2s_audio_unit *I2s_audio_get)
{
	if(I2SModuleIdx == I2S0_MODULE)
	{
		#if CFG_I2S0_RESAMPLE_EN 
		I2s0_get_ct	=	NULL;
		if(I2s_audio_get)
		{
			if(I2s_audio_get->fifo_addr)
			{
				MCUCircular_Config(&(I2s_audio_get->ct), I2s_audio_get->fifo_addr, I2s_audio_get->fifo_size);
				I2s0_get_ct = I2s_audio_get;
			}
		}
		I2s0SampleRateCheckFlg = 1;

        #if CFG_I2S0_OUT_EN
		MCUCircular_Config(&i2s0_out_ct, i2s0_out_buff, sizeof(i2s0_out_buff));
        #endif

		#endif
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		#if CFG_I2S1_RESAMPLE_EN 
		I2s1_get_ct	=	NULL;
		if(I2s_audio_get)
		{
			if(I2s_audio_get->fifo_addr)
			{
				MCUCircular_Config(&(I2s_audio_get->ct), I2s_audio_get->fifo_addr, I2s_audio_get->fifo_size);
				I2s1_get_ct = I2s_audio_get;
			}
		}
		I2s1SampleRateCheckFlg = 1;
		#endif
	}
}

uint16_t AudioI2S_Resample(I2S_MODULE I2SModuleIdx, void *Buff,uint16_t Len)
{
    static uint32_t I2S0_sample_rate = CFG_SAMPLE_RATE_44K;
    static uint32_t I2S1_sample_rate = CFG_SAMPLE_RATE_44K;
	int32_t slen = 0;

    #if CFG_I2S0_RESAMPLE_EN 
	if(I2SModuleIdx == I2S0_MODULE)
	{
	    if(gCtrlVars.sample_rate == I2s0SampleRateFromSW)
    	{
    		return Len;
    	}
        if(I2s0SampleRateFromSW != I2S0_sample_rate)
    	{
    		I2S0_sample_rate = I2s0SampleRateFromSW;
			
			for(slen = 0; slen < sizeof(SupportSampleRateList);slen++)
		    {
			   if(I2S0_sample_rate == SupportSampleRateList[slen])
			   {
				   gCtrlVars.i2s0_sample_rate = slen;
				   break;
			   }
			}
			resampler_init(&I2S0Resample,2,I2S0_sample_rate,gCtrlVars.sample_rate,0,0);//注意单声道双声道

			DBG("I2S0  sample rate: %ld\n", I2S0_sample_rate);
			DBG("I2S0  Sample Rate Change\n");
    	}
	    slen = resampler_apply(&I2S0Resample, (int16_t *)Buff, (int16_t *)i2s0_in_temp,Len);///buf=512*2

		if( slen < 0)
		{
			slen = 0;
		}

		Len = slen;

		memcpy((void *)Buff,(void *)i2s0_in_temp,Len*4);

	}
    #endif

    #if CFG_I2S1_RESAMPLE_EN 
	if(I2SModuleIdx == I2S1_MODULE)
	{
	    if(gCtrlVars.sample_rate == I2s1SampleRateFromSW)
    	{
    		return Len;
    	}
		if(I2s1SampleRateFromSW != I2S1_sample_rate)
    	{
    		I2S1_sample_rate = I2s1SampleRateFromSW;
			
			for(slen = 0; slen < sizeof(SupportSampleRateList);slen++)
		    {
			   if(I2S0_sample_rate == SupportSampleRateList[slen])
			   {
				   gCtrlVars.i2s1_sample_rate = slen;
				   break;
			   }
			}
			resampler_init(&I2S1Resample,2,I2S1_sample_rate,gCtrlVars.sample_rate,0,0);//注意单声道双声道
			DBG("I2S1  sample rate: %ld\n", I2S1_sample_rate);
			DBG("I2S1  Sample Rate Change\n");
    	}


		slen = resampler_apply(&I2S1Resample, (int16_t *)Buff, (int16_t *)i2s1_in_temp,Len);///buf=512*2

		if( slen < 0)
		{
			slen = 0;
		}

		Len = slen;

		memcpy((void *)Buff,(void *)i2s1_in_temp,Len*4);

	 }
    #endif


	return Len;
}


void AudioI2S_TXInit(I2S_MODULE I2SModuleIdx, uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize)
{
	uint8_t 		PeripheralIDTmp;

	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_TX : PERIPHERAL_ID_I2S0_TX);

	DMA_ChannelDisable(PeripheralIDTmp);
	DMA_CircularConfig(PeripheralIDTmp, PcmFifoSize/2, PcmFifo, PcmFifoSize);
	//DMA_ChannelEnable(PeripheralIDTmp);

	if(I2SModuleIdx == I2S0_MODULE)
	{
		I2S_ModuleDisable(I2S0_MODULE);
		//Clock_AudioMclkSel(I2S0_MODULE, PLL_CLOCK2);
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(CFG_I2S0_LRCLK_PIN, 3);
		GPIO_PortAModeSet(CFG_I2S0_BCLK_PIN, 3);
		#else
		GPIO_PortAModeSet(CFG_I2S0_LRCLK_PIN, CFG_I2S0_LRCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_BCLK_PIN, CFG_I2S0_BCLK_PIN_MUX_SEL);
		#endif
		GPIO_PortAModeSet(CFG_I2S0_DO_PIN, CFG_I2S0_DO_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_DIN_PIN, CFG_I2S0_DIN_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL);

		I2S_SampleRateSet(I2S0_MODULE, SampleRate);
        #if CFG_I2S0_SLAVE_MODE
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL_SLAVE);
		I2S_SetSlaveMode(I2S0_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #else
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL);
		I2S_SetMasterMode(I2S0_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #endif
		I2S_ModuleEnable(I2S0_MODULE);
	}
	else
	{
		I2S_ModuleDisable(I2S1_MODULE);

		//Clock_AudioMclkSel(AUDIO_I2S1, PLL_CLOCK2);
		GPIO_PortAModeSet(CFG_I2S1_LRCLK_PIN, CFG_I2S1_LRCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_BCLK_PIN, CFG_I2S1_BCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_DO_PIN, CFG_I2S1_DO_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_DIN_PIN, CFG_I2S1_DIN_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL);

		I2S_SampleRateSet(I2S1_MODULE, SampleRate);
        #if CFG_I2S1_SLAVE_MODE
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL_SLAVE);
		I2S_SetSlaveMode(I2S1_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #else
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL);
		I2S_SetMasterMode(I2S1_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #endif
		I2S_ModuleEnable(I2S1_MODULE);
	}
	DMA_ChannelEnable(PeripheralIDTmp);
}

void AudioI2S_RXInit(I2S_MODULE I2SModuleIdx, uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize)
{
	uint8_t 		PeripheralIDTmp;

	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);

	DMA_ChannelDisable(PeripheralIDTmp);
	DMA_CircularConfig(PeripheralIDTmp, PcmFifoSize/2, PcmFifo, PcmFifoSize);
	//DMA_ChannelEnable(PeripheralIDTmp);

	if(I2SModuleIdx == I2S0_MODULE)
	{
        #if CFG_I2S0_RESAMPLE_EN 
        I2s0_audio_get.fifo_addr	= (uint8_t *)i2s0_in_buff;
        I2s0_audio_get.fifo_size    = sizeof(i2s0_in_buff);
        AudioI2S_ResampleInit(I2S0_MODULE,&I2s0_audio_get);

		I2S0_FIFO_LEN = PcmFifoSize;
        #endif
		I2S_ModuleDisable(I2S0_MODULE);
		//Clock_AudioMclkSel(AUDIO_I2S0, PLL_CLOCK2);		

		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(CFG_I2S0_LRCLK_PIN, 3);
		GPIO_PortAModeSet(CFG_I2S0_BCLK_PIN, 3);
		#else
		GPIO_PortAModeSet(CFG_I2S0_LRCLK_PIN, CFG_I2S0_LRCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_BCLK_PIN, CFG_I2S0_BCLK_PIN_MUX_SEL);
		#endif
		GPIO_PortAModeSet(CFG_I2S0_DO_PIN, CFG_I2S0_DO_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_DIN_PIN, CFG_I2S0_DIN_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL);

		I2S_SampleRateSet(I2S0_MODULE, SampleRate);
        #if CFG_I2S0_SLAVE_MODE
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL_SLAVE);
		I2S_SetSlaveMode(I2S0_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #else
		GPIO_PortAModeSet(CFG_I2S0_MCLK_PIN, CFG_I2S0_MCLK_PIN_MUX_SEL);
		I2S_SetMasterMode(I2S0_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #endif
		I2S_ModuleEnable(I2S0_MODULE);
		//#if CFG_I2S0_RESAMPLE_EN
		//I2S_SampleRateCheckInterruptClr(I2S0_MODULE);
	    //I2S_SampleRateCheckInterruptEnable(I2S0_MODULE);
		//Clock_AudioMclkSel(AUDIO_I2S0, PLL_CLOCK2);
		//#endif
	}
	else
	{
        #if CFG_I2S1_RESAMPLE_EN 
        I2s1_audio_get.fifo_addr	= (uint8_t *)i2s1_in_buff;
        I2s1_audio_get.fifo_size    = sizeof(i2s1_in_buff);
        AudioI2S_ResampleInit(I2S1_MODULE,&I2s1_audio_get);

		I2S1_FIFO_LEN = PcmFifoSize;
        #endif

		I2S_ModuleDisable(I2S1_MODULE);

		//Clock_AudioMclkSel(AUDIO_I2S1, PLL_CLOCK2);
		GPIO_PortAModeSet(CFG_I2S1_LRCLK_PIN, CFG_I2S1_LRCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_BCLK_PIN, CFG_I2S1_BCLK_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_DO_PIN, CFG_I2S1_DO_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_DIN_PIN, CFG_I2S1_DIN_PIN_MUX_SEL);
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL);

		I2S_SampleRateSet(I2S1_MODULE, SampleRate);
        #if CFG_I2S1_SLAVE_MODE
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL_SLAVE);
		I2S_SetSlaveMode(I2S1_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #else
		GPIO_PortAModeSet(CFG_I2S1_MCLK_PIN, CFG_I2S1_MCLK_PIN_MUX_SEL);
		I2S_SetMasterMode(I2S1_MODULE, I2S_FORMAT_I2S, CFG_I2S_BIT_LENGTH);
        #endif
		I2S_ModuleEnable(I2S1_MODULE);
		//#if CFG_I2S1_RESAMPLE_EN
		//I2S_SampleRateCheckInterruptClr(I2S1_MODULE);
	    //I2S_SampleRateCheckInterruptEnable(I2S1_MODULE);
		//Clock_AudioMclkSel(AUDIO_I2S1, PLL_CLOCK2);
		//#endif
	}
	DMA_ChannelEnable(PeripheralIDTmp);

}


uint16_t AudioI2S_GetSpaceLen(I2S_MODULE I2SModuleIdx)
{
	uint8_t 		PeripheralIDTmp;

	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);
	return DMA_CircularSpaceLenGet(PeripheralIDTmp)/4;
}

void  AudioI2S_DataSet(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t Len)
{
	uint8_t 		PeripheralIDTmp;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_tx_en == 0) return;
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		if(gCtrlVars.i2s1_tx_en == 0) return;
	}

    Len = Len * 4;
	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_TX : PERIPHERAL_ID_I2S0_TX);
	DMA_CircularDataPut(PeripheralIDTmp, Buf, Len);
	//DMA_CircularDataPut(PeripheralIDTmp, Buf, Len);
}

uint16_t AudioI2S_GetDataLen(I2S_MODULE I2SModuleIdx)
{
	uint8_t 		PeripheralIDTmp;
	int32_t Len=0;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_rx_en == 0) return gCtrlVars.SamplesPerFrame*8;
		if(gCtrlVars.i2s0_work_mode == 1)  return gCtrlVars.SamplesPerFrame*8;////slave
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		if(gCtrlVars.i2s1_rx_en == 0) return gCtrlVars.SamplesPerFrame*8;
		if(gCtrlVars.i2s1_work_mode == 1)   return gCtrlVars.SamplesPerFrame*8;////slave
	}
	//------SRA-----------------------------
#if CFG_I2S0_IN_EN && CFG_I2S0_SRA_EN
	if(I2SModuleIdx == I2S0_MODULE)
	{
		Len = MCUCircular_GetDataLen(&I2S0_SraFifo);

		if( (Len  < gCtrlVars.SamplesPerFrame*4)&&(gCtrlVars.I2s0Timerout==0) )///err
		{
			Len =  gCtrlVars.SamplesPerFrame*8;
		}
		return Len / 4;
	}
#endif
	//---------------------------------------

#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
	if(I2SModuleIdx == I2S0_MODULE)
	{
        #if CFG_I2S0_RESAMPLE_EN
		if(I2s0_get_ct)
		{
			Len = MCUCircular_GetDataLen(&I2s0_get_ct->ct);
		}
        #endif
	}
	else if(I2SModuleIdx == I2S1_MODULE)
	{
        #if CFG_I2S1_RESAMPLE_EN 
		if(I2s1_get_ct)
		{
			Len = MCUCircular_GetDataLen(&I2s1_get_ct->ct);
		}
        #endif
	}
	else
#endif
	{
		PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);
		Len =  DMA_CircularDataLenGet(PeripheralIDTmp);

		if(Len < 0)///err
		{
			Len =  gCtrlVars.SamplesPerFrame*8;
		}
	}

   return Len / 4;
}

#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
uint16_t AudioI2S_GetDataInMainLoop(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen)
{
	uint8_t 		PeripheralIDTmp;
	int32_t Len;

    if(Buf == NULL) return 0;
	
	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_rx_en == 0)
		{
			return 0;
		}
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		if(gCtrlVars.i2s1_rx_en == 0)
		{
			return 0;
		}
	}

	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);	

	Len = DMA_CircularDataLenGet(PeripheralIDTmp);

	if(Len < 0)//err
	{
		return 0;
	}
	
	if(Len < I2S_SAMPLES*4)
	{
		return 0;
	}

    if(Len > MaxLen * 4)
	{
		Len = MaxLen * 4;
	}


	Len = DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);

	Len /= 4;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		gCtrlVars.I2s0Timerout = 4;
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		gCtrlVars.I2s1Timerout = 4;
	}
	Len = AudioI2S_Resample(I2SModuleIdx,Buf,Len);
	
	Len *= 4;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		#if CFG_I2S0_RESAMPLE_EN 
		if(I2s0_get_ct)
		{
			MCUCircular_PutData(&(I2s0_get_ct->ct), Buf, Len);
		}
		#endif
	}
	else if(I2SModuleIdx == I2S1_MODULE)
	{
		#if CFG_I2S1_RESAMPLE_EN 
		if(I2s1_get_ct)
		{
			MCUCircular_PutData(&(I2s1_get_ct->ct), Buf, Len);
		}
		#endif
	}
	else
	{
		Len  = 0 ;
	}
	return Len/4;
	
}
#endif

uint16_t AudioI2S_GetData(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen)
{
	uint8_t PeripheralIDTmp;
	int32_t Len = 0;

	if(Buf == NULL) return 0;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_rx_en == 0)
		{
			return 0;
		}
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		if(gCtrlVars.i2s1_rx_en == 0)
		{
			return 0;
		}
	}

	AudioI2S_SampleRateAdjust();

	#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN

	if(I2SModuleIdx==I2S0_MODULE)
	{
        #if CFG_I2S0_RESAMPLE_EN 
		if(I2s0_get_ct)
		{
			Len = MCUCircular_GetDataLen(&(I2s0_get_ct->ct));

			if(Len < MaxLen*4 )
			{
				if(Len == 0 )
				{
					return 0;
				}

				if(gCtrlVars.I2s0Timerout == 0 )
				{
					MCUCircular_GetData(&(I2s0_get_ct->ct), Buf, Len);
				}
				return 0;
			}
		}

  	    if(Len > MaxLen * 4)   Len = MaxLen * 4;
	    Len = MCUCircular_GetData(&(I2s0_get_ct->ct), Buf, Len);
        #endif
	}
	else if(I2SModuleIdx==I2S1_MODULE)
	{
		#if CFG_I2S1_RESAMPLE_EN 
		if(I2s1_get_ct)
		{
			Len = MCUCircular_GetDataLen(&(I2s1_get_ct->ct));

			if(Len < MaxLen*4 )
			{
				if(Len == 0 )
				{
					return 0;
				}

				if(gCtrlVars.I2s1Timerout == 0 )
				{
					MCUCircular_GetData(&(I2s1_get_ct->ct), Buf, Len);
				}
				return 0;
			}
		}

		if(Len > MaxLen * 4)   Len = MaxLen * 4;
		Len = MCUCircular_GetData(&(I2s1_get_ct->ct), Buf, Len);
        #endif
	}
	else
	#endif
	{
		PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);
		Len = DMA_CircularDataLenGet(PeripheralIDTmp);
		///////清除残留数据，消杂音////////////
		if(Len < MaxLen*4 )
		{
			if(Len == 0 )
			{
				return 0;
			}

			if( (I2SModuleIdx == I2S0_MODULE)&&(gCtrlVars.I2s0Timerout==0) )
			{
				DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
			}

			if( (I2SModuleIdx == I2S1_MODULE)&&(gCtrlVars.I2s1Timerout==0) )
			{
				DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
			}
			return 0;
		}

		if(Len > MaxLen * 4)
		{
			Len = MaxLen * 4;
		}

		DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
	}

	if(I2SModuleIdx == I2S0_MODULE)
	{
		gCtrlVars.I2s0Timerout = 4;
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		gCtrlVars.I2s1Timerout = 4;
	}

	return Len/4;

}

//I2S0_GROUP  :  0 = (GPIOA0~A4)  1= GPIOA24~A25)
void I2S0_MasterMode(void)
{
	if( (gCtrlVars.i2s0_rx_en) && (gCtrlVars.i2s0_tx_en) )
    {
        #if I2S0_GROUP==0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 2);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 3);///OUT
    	GPIO_PortAModeSet(GPIOA4, 3);///IN
	    #endif
				
	    #if I2S0_GROUP==1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 6);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 6);///OUT
    	GPIO_PortAModeSet(GPIOA28, 2);///IN
	    #endif		   
    }
	else if(gCtrlVars.i2s0_rx_en)
    {
        #if I2S0_GROUP==0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 2);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 0);///OUT
    	GPIO_PortAModeSet(GPIOA4, 3);///IN
	    #endif
				
	    #if I2S0_GROUP==1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 6);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 0);///OUT
    	GPIO_PortAModeSet(GPIOA28, 2);///IN
	    #endif	
    }
	else if(gCtrlVars.i2s0_tx_en)
    {
        #if I2S0_GROUP==0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 2);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 3);///OUT
    	GPIO_PortAModeSet(GPIOA4, 0);///IN
	    #endif
				
	    #if I2S0_GROUP==1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 6);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 6);///OUT
    	GPIO_PortAModeSet(GPIOA28, 0);///IN
	    #endif	
     }	
}

void I2S0_SlaveMode(void)
{
	if( (gCtrlVars.i2s0_rx_en) && (gCtrlVars.i2s0_tx_en) )
    {
        #if I2S0_GROUP == 0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 1);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 3);///OUT
    	GPIO_PortAModeSet(GPIOA4, 3);///IN
	    #endif
				
	    #if I2S0_GROUP == 1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 1);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 6);///OUT
    	GPIO_PortAModeSet(GPIOA28, 2);///IN
	    #endif			   
    }
	else if(gCtrlVars.i2s0_rx_en)
    {
        #if I2S0_GROUP == 0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 1);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 0);///OUT
    	GPIO_PortAModeSet(GPIOA4, 3);///IN
	    #endif
				
	    #if I2S0_GROUP == 1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 1);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 0);///OUT
    	GPIO_PortAModeSet(GPIOA28, 2);///IN
	    #endif
    }
	else if(gCtrlVars.i2s0_tx_en)
    {
        #if I2S0_GROUP == 0////(GPIOA0~A4)
		GPIO_PortAModeSet(GPIOA0, 1);///MCLK
		#if CFG_I2S0_I2S1_BINDING_CLK_EN
		GPIO_PortAModeSet(GPIOA1, 3);
		GPIO_PortAModeSet(GPIOA2, 3);
		#else
    	GPIO_PortAModeSet(GPIOA1, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA2, 4);///BCLK
    	#endif
    	GPIO_PortAModeSet(GPIOA3, 3);///OUT
    	GPIO_PortAModeSet(GPIOA4, 0);///IN
	    #endif
				
	    #if I2S0_GROUP == 1//1= GPIOA24~A25)
		GPIO_PortAModeSet(GPIOA24, 1);///MCLK
    	GPIO_PortAModeSet(GPIOA25, 4);///LRCLK
    	GPIO_PortAModeSet(GPIOA26, 4);///BCLK
    	GPIO_PortAModeSet(GPIOA27, 6);///OUT
    	GPIO_PortAModeSet(GPIOA28, 0);///IN
	    #endif
	}
}

//I2S1_GROUP  :  0 = (GPIOA8~A12)
void I2S1_MasterMode(void)
{
	if( (gCtrlVars.i2s1_rx_en) && (gCtrlVars.i2s1_tx_en) )
    {
	   GPIO_PortAModeSet(GPIOA8,  2);///MCLK
       GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
       GPIO_PortAModeSet(GPIOA10, 2);///BCLK
       GPIO_PortAModeSet(GPIOA11, 3);///OUT
       GPIO_PortAModeSet(GPIOA12, 2);///IN
    }
	else if(gCtrlVars.i2s1_rx_en)
    {
	   GPIO_PortAModeSet(GPIOA8,  2);///MCLK
	   GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
	   GPIO_PortAModeSet(GPIOA10, 2);///BCLK
	   GPIO_PortAModeSet(GPIOA11, 0);///OUT
	   GPIO_PortAModeSet(GPIOA12, 2);///IN
    }
	else if(gCtrlVars.i2s1_tx_en)
    {
	   GPIO_PortAModeSet(GPIOA8,  2);///MCLK
	   GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
	   GPIO_PortAModeSet(GPIOA10, 2);///BCLK
	   GPIO_PortAModeSet(GPIOA11, 3);///OUT
	   GPIO_PortAModeSet(GPIOA12, 0);///IN
	}	 	
}

void I2S1_SlaveMode(void)
{
	if( (gCtrlVars.i2s1_rx_en) && (gCtrlVars.i2s1_tx_en) )
    {
		GPIO_PortAModeSet(GPIOA8,  1);///MCLK
		GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
		GPIO_PortAModeSet(GPIOA10, 2);///BCLK
		GPIO_PortAModeSet(GPIOA11, 3);///OUT
		GPIO_PortAModeSet(GPIOA12, 2);///IN		   
    }
	else if(gCtrlVars.i2s1_rx_en)
    {
		GPIO_PortAModeSet(GPIOA8,  1);///MCLK
		GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
		GPIO_PortAModeSet(GPIOA10, 2);///BCLK
		GPIO_PortAModeSet(GPIOA11, 0);///OUT
		GPIO_PortAModeSet(GPIOA12, 2);///IN
    }
	else if(gCtrlVars.i2s1_tx_en)
    {
		GPIO_PortAModeSet(GPIOA8,  1);///MCLK
		GPIO_PortAModeSet(GPIOA9,  1);///LRCLK
		GPIO_PortAModeSet(GPIOA10, 2);///BCLK
		GPIO_PortAModeSet(GPIOA11, 3);///OUT
		GPIO_PortAModeSet(GPIOA12, 0);///IN
	}	 	
}


#define I2S_PLL_SEL  PLL_CLK_1

void AudioI2S_SampleRateAdjustDisable(void)
{
#if CFG_I2S0_IN_EN  || CFG_I2S1_IN_EN

	if(I2SSampleRateAdjustEn) return;

	I2SSampleRateAdjustEn = 0;

	Clock_AudioPllClockAdjust(I2S_PLL_SEL,0,0);//1

#endif
}

#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
void I2sInSampleRateCheckBySW(void)
{
    static uint32_t I2s0Counter = 0;
	uint32_t I2s0len,I2s0diff;
	uint32_t I2s0CurSample;
	static uint32_t I2s1Counter = 0;
	uint32_t I2s1len,I2s1diff;
	uint32_t I2s1CurSample;
	
	#if CFG_I2S0_RESAMPLE_EN
	if(I2s0SampleRateCheckFlg)
	{
	    if(I2s0Counter < 10)//10ms
    	{
    		I2s0Counter++;
			//return;
    	}
		I2s0Counter = 0;
		I2s0DmaWritePtr = DMA_CircularWritePtrGet(PERIPHERAL_ID_I2S0_RX);

		if(I2s0DmaWritePtr > I2s0DmaReadPtr)
		{
			I2s0len = I2s0DmaWritePtr - I2s0DmaReadPtr;
		}
		else
		{
			I2s0len = I2S0_FIFO_LEN - I2s0DmaReadPtr + I2s0DmaWritePtr;
		}

		I2s0DmaReadPtr = I2s0DmaWritePtr;

		I2s0CurSample = I2s0len / 4;

		I2s0diff = I2s0CurSample > I2s0PreSample? I2s0CurSample-I2s0PreSample:I2s0PreSample-I2s0CurSample;
        #if 1
		if(I2s0diff < 10)
		{    
			if((I2s0CurSample >= 46) && (I2s0CurSample < 50))
			{
				I2s0SampleRateFromSW = 48000;
			}
			else if((I2s0CurSample > 38) && (I2s0CurSample < 46))
			{
				I2s0SampleRateFromSW = 44100;
			}
			else if((I2s0CurSample > 28) && (I2s0CurSample < 38))
			{
				I2s0SampleRateFromSW = 32000;
			}
			else if((I2s0CurSample > 23) && (I2s0CurSample < 28))
			{
				I2s0SampleRateFromSW = 24000;
			}
			else if((I2s0CurSample > 19) && (I2s0CurSample < 23))
			{
				I2s0SampleRateFromSW = 22050;
			}
			else if((I2s0CurSample > 14) && (I2s0CurSample < 19))
			{
				I2s0SampleRateFromSW = 16000;
			}
			else if((I2s0CurSample > 11) && (I2s0CurSample < 14))
			{
				I2s0SampleRateFromSW = 12000;
			}
			else if((I2s0CurSample > 9) && (I2s0CurSample < 11))
			{
				I2s0SampleRateFromSW = 11025;
			}
			else if((I2s0CurSample > 7) && (I2s0CurSample < 9))
			{
				I2s0SampleRateFromSW = 8000;
			}
			else
			{
				I2s0SampleRateFromSW = 44100;
			}
			I2s0SampleRateFromSW = 48000;
		}
		#else
		if(I2s0diff < 100)
		{    
			if((I2s0CurSample >= 460) && (I2s0CurSample < 500))
			{
				I2s0SampleRateFromSW = 48000;
			}
			else if((I2s0CurSample > 380) && (I2s0CurSample < 460))
			{
				I2s0SampleRateFromSW = 44100;
			}
			else if((I2s0CurSample > 280) && (I2s0CurSample < 380))
			{
				I2s0SampleRateFromSW = 32000;
			}
			else if((I2s0CurSample > 230) && (I2s0CurSample < 280))
			{
				I2s0SampleRateFromSW = 24000;
			}
			else if((I2s0CurSample > 190) && (I2s0CurSample < 230))
			{
				I2s0SampleRateFromSW = 22050;
			}
			else if((I2s0CurSample > 140) && (I2s0CurSample < 190))
			{
				I2s0SampleRateFromSW = 16000;
			}
			else if((I2s0CurSample > 115) && (I2s0CurSample < 140))
			{
				I2s0SampleRateFromSW = 12000;
			}
			else if((I2s0CurSample > 95) && (I2s0CurSample < 115))
			{
				I2s0SampleRateFromSW = 11025;
			}
			else if((I2s0CurSample > 70) && (I2s0CurSample < 95))
			{
				I2s0SampleRateFromSW = 8000;
			}
			else
			{
				I2s0SampleRateFromSW = 44100;
			}
		}
        #endif
		I2s0PreSample = I2s0CurSample;
	}
	#endif

	#if CFG_I2S1_RESAMPLE_EN
	if(I2s1SampleRateCheckFlg)
	{
	    if(I2s1Counter < 4)
    	{
    		I2s1Counter++;
			//return;
    	}
		I2s1Counter = 0;
		I2s1DmaWritePtr = DMA_CircularWritePtrGet(PERIPHERAL_ID_I2S1_RX);

		if(I2s1DmaWritePtr > I2s1DmaReadPtr)
		{
			I2s1len = I2s1DmaWritePtr - I2s1DmaReadPtr;
		}
		else
		{
			I2s1len = I2S1_FIFO_LEN - I2s1DmaReadPtr + I2s1DmaWritePtr;
		}

		I2s1DmaReadPtr = I2s1DmaWritePtr;

		I2s1CurSample = I2s1len / 4;

		I2s1diff = I2s1CurSample > I2s1PreSample? I2s1CurSample-I2s1PreSample:I2s1PreSample-I2s1CurSample;
        #if 1
		if(I2s1diff < 10)
		{    
			if((I2s1CurSample >= 46) && (I2s1CurSample < 50))
			{
				I2s1SampleRateFromSW = 48000;
			}
			else if((I2s1CurSample > 38) && (I2s1CurSample < 46))
			{
				I2s1SampleRateFromSW = 44100;
			}
			else if((I2s1CurSample > 28) && (I2s1CurSample < 38))
			{
				I2s1SampleRateFromSW = 32000;
			}
			else if((I2s1CurSample > 23) && (I2s1CurSample < 28))
			{
				I2s1SampleRateFromSW = 24000;
			}
			else if((I2s1CurSample > 19) && (I2s1CurSample < 23))
			{
				I2s1SampleRateFromSW = 22050;
			}
			else if((I2s1CurSample > 14) && (I2s1CurSample < 19))
			{
				I2s1SampleRateFromSW = 16000;
			}
			else if((I2s1CurSample > 11) && (I2s1CurSample < 14))
			{
				I2s1SampleRateFromSW = 12000;
			}
			else if((I2s1CurSample > 9) && (I2s1CurSample < 11))
			{
				I2s1SampleRateFromSW = 11025;
			}
			else if((I2s1CurSample > 7) && (I2s1CurSample < 9))
			{
				I2s1SampleRateFromSW = 8000;
			}
			else
			{
				I2s1SampleRateFromSW = 44100;
			}
		}
		#else
		if(I2s1diff < 100)
		{    
			if((I2s1CurSample >= 460) && (I2s1CurSample < 500))
			{
				I2s1SampleRateFromSW = 48000;
			}
			else if((I2s1CurSample > 380) && (I2s1CurSample < 460))
			{
				I2s1SampleRateFromSW = 44100;
			}
			else if((I2s1CurSample > 280) && (I2s1CurSample < 380))
			{
				I2s1SampleRateFromSW = 32000;
			}
			else if((I2s1CurSample > 230) && (I2s1CurSample < 280))
			{
				I2s1SampleRateFromSW = 24000;
			}
			else if((I2s1CurSample > 190) && (I2s1CurSample < 230))
			{
				I2s1SampleRateFromSW = 22050;
			}
			else if((I2s1CurSample > 140) && (I2s1CurSample < 190))
			{
				I2s1SampleRateFromSW = 16000;
			}
			else if((I2s1CurSample > 115) && (I2s1CurSample < 140))
			{
				I2s1SampleRateFromSW = 12000;
			}
			else if((I2s1CurSample > 95) && (I2s1CurSample < 115))
			{
				I2s1SampleRateFromSW = 11025;
			}
			else if((I2s1CurSample > 70) && (I2s1CurSample < 95))
			{
				I2s1SampleRateFromSW = 8000;
			}
			else
			{
				I2s1SampleRateFromSW = 44100;
			}
		}
        #endif
		I2s1PreSample = I2s1CurSample;
	}
	#endif

}
#endif

void AudioI2S_SampleRateAdjust(void)
{
	///for usb,for i2s in,only i2s,must PLL_CLK_2,  i2s is slave device
#if 0//(CFG_I2S0_IN_EN  || CFG_I2S1_IN_EN) && (CFG_I2S0_SLAVE_MODE || CFG_I2S1_SLAVE_MODE)

	#define I2S_BUFF_SIZE CFG_AUDIO_DAC0_FIFO_SIZE/////根据要调整的对象进行更改

	uint16_t len;
	   ///////此函数仅调用对时间不作要求的功能//
    #define  I2S_DECTED_DLY	 1
	static TIMER I2SDeviceTimer;
	static uint8_t I2SDeviceInit=0;
	if(I2SDeviceInit==0)
	{
		I2SDeviceInit = 1;
	    TimeOutSet(&I2SDeviceTimer, 0);
	   return ;
	 }

	if(!IsTimeOut(&I2SDeviceTimer)) return;

	TimeOutSet(&I2SDeviceTimer, I2S_DECTED_DLY);
	/////////////////////////////////////////////////
	if(1)/////注意调整的方向，速度，判断条件
	{
		I2SSampleRateAdjustEn = 1;

		len =  AudioDAC_DataLenGet(DAC0);///MCUCircular_GetDataLen(&Spdif_get_ct->ct);

		if(len >= (I2S_BUFF_SIZE/8)*7)//896
		{
			Clock_AudioPllClockAdjust(I2S_PLL_SEL,1,5);//3
			DBG("+00\n");
		}
		else if(len < (I2S_BUFF_SIZE/8)*3)//768
		{
			Clock_AudioPllClockAdjust(I2S_PLL_SEL,0,1);//2
			DBG("-02\n");
		}
		else if(len < (I2S_BUFF_SIZE/16))//768
		{
			Clock_AudioPllClockAdjust(I2S_PLL_SEL,0,2);//2
			DBG("-01\n");
		}
		else if(len < (I2S_BUFF_SIZE/32))//768
		{
			Clock_AudioPllClockAdjust(I2S_PLL_SEL,0,3);//2
			DBG("-00\n");
		}
		else
		{
			Clock_AudioPllClockAdjust(I2S_PLL_SEL,0,0);//1
			DBG("00\n");
		}
	}
#endif
}

/*
****************************************************************
* I2S0软件微调处理初始化函数
*
*
****************************************************************
*/
void I2S0_OutSraInit(void)
{
#if CFG_I2S0_OUT_EN && CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN

	sra_init(&I2S0_OutsraObj,2);

	MCUCircular_Config(&i2s0_buff,&sra_i2s0_out_buff[0], sizeof(sra_i2s0_out_buff));
#endif
}
/*
****************************************************************
* I2S0软件微调处理输入数据缓冲处理函数
*
*
****************************************************************
*/
void I2S0_SraInData(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t Len)
{
#if CFG_I2S0_OUT_EN && CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN

	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_tx_en == 0) return;


        #if CFG_I2S0_RESAMPLE_EN
		AudioI2S_DataSetX(I2SModuleIdx,Buf,Len);
        #else
		MCUCircular_PutData(&(i2s0_buff), (uint8_t *)Buf, Len*4);
        #endif
	}
	else
	{
		return;
	}
#endif
}
/*
****************************************************************
* I2S0软件微调处理数据输出函数
*
*
****************************************************************
*/
void I2S0_SraOutData(void)
{
#if CFG_I2S0_OUT_EN && CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN

    #define WATER_LEVEL_COUNT  16
    #define MAX_REMAIN_SPACE_SAMPLE1   128*15
    #define MIN_REMAIN_SPACE_SAMPLE1   128*2
	//gCtrlVars.SamplesPerFrame
	static uint16_t  AmountI2SOutWaterLevel = 0;
	static uint16_t  I2SOutWaterLevelCount  = 0;
	static int8_t    I2SOutAdjustVal        = 0;

	uint16_t len,remain_len;

	int8_t ModifyVal;

	MCU_CIRCULAR_CONTEXT *sra_buff;


    if(gCtrlVars.i2s0_tx_en == 0) return;

	sra_buff = &i2s0_buff;

	len = MCUCircular_GetDataLen(sra_buff);

	if(len < SRA_BLOCK*4 ) return;


	len = MCUCircular_GetData(sra_buff, (uint8_t *)sra_i2s_in_buf, SRA_BLOCK*4);

	if(sra_apply(&I2S0_OutsraObj, (int16_t *)sra_i2s_in_buf, (int16_t *)sra_i2s_out_buf, I2SOutAdjustVal) == SRA_ERROR_OK)
	{
		len = (SRA_BLOCK + I2SOutAdjustVal);
	}
	else//错误处理，存一帧原始数据到dac fifo，理论上不会
	{
		len = SRA_BLOCK;
	}
	AudioI2S_DataSet(I2S0_MODULE, (uint8_t *)sra_i2s_out_buf, len);
//-----------------------------------------------------------------------------//
	//remain_len = MCUCircular_GetSpaceLen(sra_buff)/4;
	remain_len = AudioI2S_GetDataLen(I2S0_MODULE);//MCUCircular_GetDataLen(sra_buff)/4;
	//DBG("remain_len=%d\n",remain_len);
	AmountI2SOutWaterLevel += remain_len;

	if(++I2SOutWaterLevelCount >= WATER_LEVEL_COUNT)
	{
		AmountI2SOutWaterLevel /= WATER_LEVEL_COUNT;
		ModifyVal = 0;
		//DBG("remain_len=%d\n",AmountI2SOutWaterLevel);
		//if(AmountI2SOutWaterLevel > MAX_REMAIN_SPACE_SAMPLE1)
		if(AmountI2SOutWaterLevel >= 128*10)
		{
			ModifyVal = -1;
			DBG("o-S\n");
		}
		//else if(AmountI2SOutWaterLevel < MIN_REMAIN_SPACE_SAMPLE1)
		else if(AmountI2SOutWaterLevel < gCtrlVars.SamplesPerFrame*2)
		{
			ModifyVal = 1;
			DBG("o+S\n");
		}
		I2SOutAdjustVal = ModifyVal;
		I2SOutWaterLevelCount = 0;
		AmountI2SOutWaterLevel = 0;
	}



#endif
}
/*
****************************************************************
* I2S0软件微调处理数据输出函数
*
*
****************************************************************
*/
void I2S0_SlaverSraInit(void)
{
#if CFG_I2S0_IN_EN && CFG_I2S0_SRA_EN
	sra_init(&I2S0_SraObj,2);

	MCUCircular_Config(&I2S0_SraFifo,&I2S0_Sra_Fifo[0], sizeof(I2S0_Sra_Fifo));
#endif
}

void I2S0_SlaverSraGetData(void)
{
#if CFG_I2S0_IN_EN && CFG_I2S0_SRA_EN

#define WATER_LEVEL_COUNT  8
#define MAX_REMAIN_SPACE_SAMPLE   128*4
#define MIN_REMAIN_SPACE_SAMPLE   128*2

static uint16_t  AmountI2SOutWaterLevel = 0;
static uint16_t  I2SOutWaterLevelCount  = 0;
static int8_t    I2SOutAdjustVal        = 0;

    uint16_t len,remain_len;

    int8_t ModifyVal;

	if(gCtrlVars.i2s0_rx_en == 0)
	 {
		return;
	 }
	if(gCtrlVars.i2s0_work_mode != 1)
	 {
	    return;
	 }
//-------------------------------------//

    #if  CFG_I2S0_RESAMPLE_EN
	len = MCUCircular_GetDataLen(&I2s0_get_ct->ct)/4;
    #else
	len =  DMA_CircularDataLenGet(PERIPHERAL_ID_I2S0_RX)/4;
    #endif
	if(len < SRA_BLOCK)///err
	{
		return;
	}

	len = AudioI2S_GetData(I2S0_MODULE,i2s0_pcm_in,SRA_BLOCK);

	if( len < SRA_BLOCK) return;

    if(sra_apply(&I2S0_SraObj, (int16_t *)i2s0_pcm_in, (int16_t *)i2s0_pcm_out, I2SOutAdjustVal) == SRA_ERROR_OK)
       {
	      len = (SRA_BLOCK + I2SOutAdjustVal);
       }
    else//错误处理，存一帧原始数据到dac fifo，理论上不会
       {
	      len = SRA_BLOCK;
       }
    MCUCircular_PutData(&I2S0_SraFifo, (uint8_t *)i2s0_pcm_out, len*4);
//---------------------------------------------------------------------------------//
    remain_len = MCUCircular_GetSpaceLen(&I2S0_SraFifo)/4;

    AmountI2SOutWaterLevel += remain_len;

    if(++I2SOutWaterLevelCount >= WATER_LEVEL_COUNT)
     {
	    AmountI2SOutWaterLevel /= WATER_LEVEL_COUNT;
	    ModifyVal = 0;
	    if(AmountI2SOutWaterLevel > MAX_REMAIN_SPACE_SAMPLE)
	      {
		     ModifyVal = 1;
		     DBG("+S\n");
	      }
	    else if(AmountI2SOutWaterLevel < MIN_REMAIN_SPACE_SAMPLE)
	      {
		     ModifyVal = -1;
		     DBG("-S\n");
	       }
	    I2SOutAdjustVal = ModifyVal;
	    I2SOutWaterLevelCount = 0;
	    AmountI2SOutWaterLevel = 0;
     }

#endif//end of CFG_I2S0_IN_EN
}

#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
/*
****************************************************************
* 硬件方式获取I2S_IN采样率
*1.此接口试用SLAVE模式，输入的MCLK时钟源为12.288M的情况；
*
****************************************************************
*/
uint8_t AudioI2S_GetSampleRate(I2S_MODULE I2SModuleIdx, uint32_t *sample_rate)
{
	static uint8_t init_f=0;
	uint8_t i;
	uint32_t curr_sample_rate;

	if(init_f == 0)
	{
		init_f = 1;
        #if CFG_I2S0_IN_EN  || CFG_I2S0_OUT_EN
		I2S_SampleRateCheckInterruptClr(I2S0_MODULE);
		I2S_SampleRateCheckInterruptEnable(I2S0_MODULE);
        #endif

        #if CFG_I2S1_IN_EN  || CFG_I2S1_OUT_EN
		I2S_SampleRateCheckInterruptClr(I2S1_MODULE);
		I2S_SampleRateCheckInterruptEnable(I2S1_MODULE);
        #endif

		return 0;
	}

	curr_sample_rate = 0;

    if(I2SModuleIdx == I2S0_MODULE)
	{
		if((gCtrlVars.i2s0_rx_en == 0)&&(gCtrlVars.i2s0_tx_en == 0))
		{
			return 0;
		}

		if(gCtrlVars.i2s0_work_mode==0)///master
		{
			return 0;
		}

		if(I2S_SampleRateCheckInterruptGet(I2S0_MODULE))
		{
			curr_sample_rate = I2S_SampleRateGet(I2S0_MODULE);
			I2S_SampleRateCheckInterruptClr(I2S0_MODULE);
		}
	}

    else if(I2SModuleIdx == I2S1_MODULE)
	{
		if((gCtrlVars.i2s1_rx_en == 0)&&(gCtrlVars.i2s1_tx_en == 0))
		{
			return 0;
		}

		if(gCtrlVars.i2s1_work_mode==0)///master
		{
			return 0;
		}

		if(I2S_SampleRateCheckInterruptGet(I2S1_MODULE))
		{
			curr_sample_rate = I2S_SampleRateGet(I2S1_MODULE);
			I2S_SampleRateCheckInterruptClr(I2S1_MODULE);
		}
	}
    else
	{
		return 0;
	}

	for(i = 0; i < sizeof(SupportSampleRateList);i++)
	{
	   if(curr_sample_rate == SupportSampleRateList[i])
	   {
		   *sample_rate = curr_sample_rate;
		   return 1;
	   }
	}
    return 0;
}
#endif


void AudioI2S_Process(void)
{
   #if CFG_I2S0_IN_EN
   AudioI2S_GetDataInMainLoop(I2S0_MODULE,&i2s_get_buff[0], I2S_SAMPLES);
   #endif
   #if CFG_I2S1_IN_EN
   AudioI2S_GetDataInMainLoop(I2S1_MODULE,&i2s_get_buff[0], I2S_SAMPLES);
   #endif
}

int16_t* AudioI2S_GetDataX(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen)
{
	uint8_t PeripheralIDTmp;
	int32_t Len = 0;

	if(Buf == NULL) return NULL;

	if(I2SModuleIdx == I2S0_MODULE)
	{
        #if CFG_I2S0_IN_EN
		if(gCtrlVars.i2s0_rx_en == 0)
		{
			return NULL;
		}
       #else
       return NULL;
       #endif
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
        #if CFG_I2S1_IN_EN
		if(gCtrlVars.i2s1_rx_en == 0)
		{
			return NULL;
		}
        #else
		return NULL;
        #endif

	}
	//------SRA-----------------------------
#if CFG_I2S0_IN_EN && CFG_I2S0_SRA_EN
	if(I2SModuleIdx == I2S0_MODULE)
	{
		Len = MCUCircular_GetDataLen(&I2S0_SraFifo);

		if(Len < MaxLen*4 )
		{
			if(Len == 0 )
			{
				return NULL;
			}

			if( (I2SModuleIdx == I2S0_MODULE)&&(gCtrlVars.I2s0Timerout==0) )
			{
				MCUCircular_GetData(&I2S0_SraFifo, Buf, Len);
			}
			return NULL;
		}

		if(Len >= MaxLen * 4)
		{
			Len = MaxLen * 4;
		}

		MCUCircular_GetData(&I2S0_SraFifo, Buf, Len);

		gCtrlVars.I2s0Timerout = 4;

		return Buf;
	}
#endif
	//---------------------------------------
	AudioI2S_SampleRateAdjust();

	#if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN

	if(I2SModuleIdx==I2S0_MODULE)
	{
        #if CFG_I2S0_RESAMPLE_EN
		if(I2s0_get_ct)
		{
			Len = MCUCircular_GetDataLen(&(I2s0_get_ct->ct));

			if(Len < MaxLen*4 )
			{
				if(Len == 0 )
				{
					return NULL;
				}

				if(gCtrlVars.I2s0Timerout == 0 )
				{
					MCUCircular_GetData(&(I2s0_get_ct->ct), Buf, Len);
				}
				return NULL;
			}
		}

  	    if(Len > MaxLen * 4)   Len = MaxLen * 4;
	    Len = MCUCircular_GetData(&(I2s0_get_ct->ct), Buf, Len);
        #endif
	}
	else if(I2SModuleIdx==I2S1_MODULE)
	{
		#if CFG_I2S1_RESAMPLE_EN
		if(I2s1_get_ct)
		{
			Len = MCUCircular_GetDataLen(&(I2s1_get_ct->ct));

			if(Len < MaxLen*4 )
			{
				if(Len == 0 )
				{
					return NULL;
				}

				if(gCtrlVars.I2s1Timerout == 0 )
				{
					MCUCircular_GetData(&(I2s1_get_ct->ct), Buf, Len);
				}
				return NULL;
			}
		}

		if(Len > MaxLen * 4)   Len = MaxLen * 4;
		Len = MCUCircular_GetData(&(I2s1_get_ct->ct), Buf, Len);
        #endif
	}
	else
	#endif
	{
		PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_RX : PERIPHERAL_ID_I2S0_RX);
		Len = DMA_CircularDataLenGet(PeripheralIDTmp);
		///////清除残留数据，消杂音////////////
		if(Len < MaxLen*4 )
		{
			if(Len == 0 )
			{
				return NULL;
			}

			if( (I2SModuleIdx == I2S0_MODULE)&&(gCtrlVars.I2s0Timerout==0) )
			{
				DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
			}

			if( (I2SModuleIdx == I2S1_MODULE)&&(gCtrlVars.I2s1Timerout==0) )
			{
				DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
			}
			return NULL;
		}

		if(Len > MaxLen * 4)
		{
			Len = MaxLen * 4;
		}

		DMA_CircularDataGet(PeripheralIDTmp, Buf, Len);
	}

	if(I2SModuleIdx == I2S0_MODULE)
	{
		gCtrlVars.I2s0Timerout = 4;
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		gCtrlVars.I2s1Timerout = 4;
	}
	Len /=4 ;

	if(Len < MaxLen)  return NULL;

	return Buf;

}

void  AudioI2S_DataSetX(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t Len)
{
	uint8_t 		PeripheralIDTmp,i,SAMPLE;
	uint16_t sLen;

	if(I2SModuleIdx == I2S0_MODULE)
	{
		if(gCtrlVars.i2s0_tx_en == 0) return;
	}

	if(I2SModuleIdx == I2S1_MODULE)
	{
		if(gCtrlVars.i2s1_tx_en == 0) return;
	}
//
//    Len = Len * 4;
//	PeripheralIDTmp = (I2SModuleIdx == I2S1_MODULE? PERIPHERAL_ID_I2S1_TX : PERIPHERAL_ID_I2S0_TX);
//	DMA_CircularDataPut(PeripheralIDTmp, Buf, Len);
//	//DMA_CircularDataPut(PeripheralIDTmp, Buf, Len);
	SAMPLE = Len/128;
#if CFG_I2S0_RESAMPLE_EN
	for(i = 0; i< SAMPLE;i ++)
	{
		sLen = AudioI2S_OutResample(I2SModuleIdx,(Buf + i * MAX_FRAME_SAMPLES * 4),128);//=i2s0_in_temp
	}
#endif

}

uint16_t AudioI2S_OutResample(I2S_MODULE I2SModuleIdx, void *Buff,uint16_t Len)
{
    static uint32_t I2S0_sample_rate = CFG_SAMPLE_RATE_44K;
    static uint32_t I2S1_sample_rate = CFG_SAMPLE_RATE_44K;
	int32_t slen = 0;

    #if CFG_I2S0_RESAMPLE_EN && CFG_I2S0_OUT_EN
	if(I2SModuleIdx == I2S0_MODULE)
	{
	    if(gCtrlVars.sample_rate == I2s0SampleRateFromSW)
    	{
    		return Len;
    	}
        if(I2s0SampleRateFromSW != I2S0_sample_rate)
    	{
    		I2S0_sample_rate = I2s0SampleRateFromSW;

			for(slen = 0; slen < sizeof(SupportSampleRateList);slen++)
		    {
			   if(I2S0_sample_rate == SupportSampleRateList[slen])
			   {
				   gCtrlVars.i2s0_sample_rate = slen;
				   break;
			   }
			}
			resampler_init(&I2S0OutResample,2,gCtrlVars.sample_rate,I2S0_sample_rate,0,0);//注意单声道双声道

			DBG("I2S0  Out sample rate: %ld\n", I2S0_sample_rate);
    	}
	    slen = resampler_apply(&I2S0OutResample, (int16_t *)Buff, (int16_t *)i2s0_in_temp,Len);///buf=512*2

		if( slen < 0)
		{
			slen = 0;
		}

		Len = slen;

		//memcpy((void *)Buff,(void *)i2s0_in_temp,Len*4);

	    //MCUCircular_PutData(&i2s0_out_ct,i2s0_in_temp,Len*4);
		MCUCircular_PutData(&(i2s0_buff), (uint8_t *)i2s0_in_temp, Len*4);

	}
    #endif

    #if CFG_I2S1_RESAMPLE_EN && CFG_I2S1_OUT_EN
	if(I2SModuleIdx == I2S1_MODULE)
	{
	    if(gCtrlVars.sample_rate == I2s1SampleRateFromSW)
    	{
    		return Len;
    	}
		if(I2s1SampleRateFromSW != I2S1_sample_rate)
    	{
    		I2S1_sample_rate = I2s1SampleRateFromSW;

			for(slen = 0; slen < sizeof(SupportSampleRateList);slen++)
		    {
			   if(I2S0_sample_rate == SupportSampleRateList[slen])
			   {
				   gCtrlVars.i2s1_sample_rate = slen;
				   break;
			   }
			}
			resampler_init(&I2S1OutResample,2,gCtrlVars.sample_rate,I2S1_sample_rate,0,0);//注意单声道双声道
			DBG("I2S1  sample rate: %ld\n", I2S1_sample_rate);
    	}


		slen = resampler_apply(&I2S1OutResample, (int16_t *)Buff, (int16_t *)i2s1_in_temp,Len);///buf=512*2

		if( slen < 0)
		{
			slen = 0;
		}

		Len = slen;

		MCUCircular_PutData(&i2s1_out_ct,i2s1_in_temp,Len*4);

	 }
    #endif


	return Len;
}
