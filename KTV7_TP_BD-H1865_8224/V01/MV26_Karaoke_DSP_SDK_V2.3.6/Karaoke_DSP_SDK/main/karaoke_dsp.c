/**
 **************************************************************************************
 * @file    karaoke_dsp.c
 * @brief   
 * 
 * @author  
 * @version V2.2.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#include <stdint.h>
#include <string.h>
#include <nds32_intrinsic.h>
#include "remap.h"
#include "spi_flash.h"
#include "reset.h"
#include "gpio.h"
#include "uarts.h"
#include "irqn.h"
#include "uarts_interface.h"
#include "timeout.h"
#include "debug.h"
#include "watchdog.h"
#include "config.h"
#include "clk.h"
#include "spdif.h"
#include "audio_adc.h"
#include "dac.h"
#include "adc.h"
#include "I2S.h"
#include "i2s_interface.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "adc_interface.h"
#include "dac_interface.h"
#include "spdif_interface.h"
#include "usb_audio_interface.h"
#include "key_process.h"
#include "audio_effect.h"
#include "chip_info.h"
#include "otg_device_stor.h"
#include "otg_device_standard_request.h"
#include "hw_interface.h"
#include "power_management.h"
#include "communication.h"
#include "sys.h"
#include "audio_effect_interface.h"
#include "key_comm.h"
#include "otg_detect.h"
#include "delay.h"
#include "audio_effect_library.h"
#include "audio_decoder_api.h"
#include "powercontroller.h"
#include "resampler.h"
#include "misc.h"
#include "flash_boot.h"
#include "otg_device_audio.h"
#include "dma.h"
#include "ir_nec_key.h" 
#include "sys_gpio.h"
#if CFG_REMINDSOUND_EN
#include "sound_remind_item.h"
#include "sound_remind.h"
#endif
#if CFG_SLAVE_UART_EN
#include "slave_uart_ctrl.h"
#endif
#if CFG_HDMI_IN_EN
#include "hdmi_in_api.h"
#endif
#include "mcu_circular_buf.h"


/*
****************************************************************
*  DMA通道选择
* 1.同时最多只能选择9个DMA CHANNEL;
* 2.用户需要根据实际应用场景在DmaFiFoAutoAssociate()中定制如下DMA通道选择!!!!
****************************************************************
*/
uint8_t DmaChannelMap[28] = {
	255,//PERIPHERAL_ID_SPIS_RX = 0,		//0
	255,//PERIPHERAL_ID_SPIS_TX,			//1
	0,//PERIPHERAL_ID_TIMER3,				//2
	255,//PERIPHERAL_ID_SDIO0_RX,			//3
	255,//PERIPHERAL_ID_SDIO0_TX,			//4
	255,//PERIPHERAL_ID_UART0_RX,			//5
	255,//PERIPHERAL_ID_SDIO1_RX,			//6
	255,//PERIPHERAL_ID_SDIO1_TX,			//7
	5,//PERIPHERAL_ID_SDPIF_RX,			//8 SPDIF_RX /TX需使用同一通道
        #if CFG_SPDIF_OUT_EN
        6,//PERIPHERAL_ID_SDPIF_TX,			//9
        #else
	255,//PERIPHERAL_ID_SDPIF_TX,			//9
        #endif
	255,//PERIPHERAL_ID_SPIM_RX,			//10
	255,//PERIPHERAL_ID_SPIM_TX,			//11
	255,//PERIPHERAL_ID_UART0_TX,			//12
	255,//PERIPHERAL_ID_UART1_RX,			//13
	255,//PERIPHERAL_ID_UART1_TX,			//14
	255,//PERIPHERAL_ID_PSRAM_CONTROL_TX,	//15
	255,//PERIPHERAL_ID_PSRAM_CONTROL_RX,	//16
        #if CFG_SPDIF_OUT_EN
        255,//PERIPHERAL_ID_TIMER4,				//17
        #else
	6,//PERIPHERAL_ID_TIMER4,				//17
        #endif
	2,//PERIPHERAL_ID_AUDIO_ADC0_RX,		//18
	1,//PERIPHERAL_ID_AUDIO_ADC1_RX,		//19
	3,//PERIPHERAL_ID_AUDIO_DAC0_TX,		//20
	4,//PERIPHERAL_ID_AUDIO_DAC1_TX,		//21
	255,//PERIPHERAL_ID_I2S0_TX,				//22
	255,//PERIPHERAL_ID_I2S0_RX,				//23
	7,//PERIPHERAL_ID_I2S1_TX,				//24
	8,//PERIPHERAL_ID_I2S1_RX,				//25
	255,//PERIPHERAL_ID_ADC,     			//26
	255,//PERIPHERAL_ID_SOFTWARE,			//27

};

////--function declare---------------------------------------------//
void report_up_grate(void);
uint8_t Reset_FlagGet_Flash_Boot(void);
extern void AudioEffectsInit(void);
void CFG_AUDIO_EFFECT_PROCESS_HANDLE (int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int32_t);
void (*AudioEffectsProcess)(int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*, int16_t*,  int32_t) = CFG_AUDIO_EFFECT_PROCESS_HANDLE;
#if CFG_NOISE_REDUCTION_MODE_EN
void AudioEffectProcessAECDemo(int16_t *mic_in, int16_t *ref_in, int16_t *pcm_out, uint32_t n);
void AudioEffectProcessNSDemo(int16_t *mic_in, int16_t *pcm_out, uint32_t n);
uint16_t AudioUSB_GetDataRealLen(void);
#endif
void AudioClkConfig(uint32_t sample_rate, uint8_t mclk_source);
void AudioADC_ChannelSet(void);
void AudioADC_Init(void);
void AudioADC_RamCfg(void);
bool IsPcLink(void);
void AudioUSB_InfoInit(void);
void AudioUsb_SampleRateChange(void);
void AudioDAC_ClearBuff(void);
void MCPSStart(void);
void MCPSStop(void);
void SPDIFProcess(void);
void AudioI2S_Process(void);
void GlobalMclkSet(void);
void AudioUSB_DataSetX(void* StereoPcmData, void* MonoPcmData, uint16_t MaxLen);
int16_t* AudioADC_DataGetX(ADC_MODULE Module, void* Buf, uint16_t Len);
int16_t* AudioI2S_GetDataX(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen);
int16_t* AudioUSB_GetDataX(void* Buf, uint16_t MaxLen);
int16_t* AudioSPDIF_GetDataX(void *Buf,uint16_t MaxLen);
int16_t* AudioRemind_GetDataX(void* Buf, uint16_t MaxLen);
void AudioSource_Process(uint32_t Adc0, uint32_t Adc1, uint32_t Spdif);
char *GetFlashBootVer(void);
//-------gVar define----------------------------------//
int16_t* Adc0PcmData;
int16_t* Adc1PcmData;
int16_t* I2SIN0PcmData;
int16_t* I2SIN1PcmData;
int16_t* SPDIFInPcmData;
int16_t* UsbInPcmData;
int16_t* RemindInPcmData;
int16_t* Monitoring;
int16_t* Recording;
int16_t* UsbOutPcmData;

extern const uint32_t SupportSampleRateList[13];
//-------remaind var--------------------------//
#if CFG_REMIND_MIX_AUDIO_EN
remind_sound_unit	remind_sound_get;
#endif
//-----------usb init var-----------------------------//
#if CFG_USB_EN
#if CFG_USB_IN_EN
usb_audio_unit	usb_audio_get;
#endif
#if CFG_USB_OUT_EN
usb_audio_unit	usb_audio_put;
#endif
#if CFG_NOISE_REDUCTION_MODE_EN
MCU_CIRCULAR_CONTEXT	usb_fr_ns;
uint8_t usb_fr_ns_buf[512*4*3];

MCU_CIRCULAR_CONTEXT	usb_fr_adc;
uint8_t usb_fr_adc_buf[512*4*3];
#endif

extern uint8_t *ConfigDescriptor;
extern uint8_t *InterfaceNum;
extern uint8_t *gDeviceProductString;                //max length: 32bytes
extern uint8_t *gDeviceString_Manu;                  //max length: 32bytes
extern uint8_t *gDeviceString_SerialNumber;          //max length: 32bytes
extern uint8_t gConfigCurrent;                       //100ma电流配置
uint16_t gDeviceVID;
uint16_t gDevicePID;

extern uint8_t *gDeviceString_MassStor_Vendor;		  //max length: 8  bytes
extern uint8_t *gDeviceString_MassStor_Product; 	  //max length: 16 bytes
extern uint8_t *gDeviceString_MassStor_Ver;			  //max length: 4  bytes
uint32_t iso_mute_data_fram = 0;///////主要作用消除开始上传的时间，增加一段空数据上传
extern UsbAudioSpeaker_ UsbAudioSpeaker;
extern UsbAudioSpeaker_ UsbAudioMic;
#endif

void ResetFlagGet(uint8_t Flag)
{
	DBG("RstFlag = %x\n", Flag);

	if(Flag & 0x01)
	{
		DBG("power on reset\n");
	}
	if(Flag & 0x02)
	{
		DBG("pin reset\n");
	}
	if(Flag & 0x04)
	{
		DBG("watchdog reset\n");
	}
	if(Flag & 0x08)
	{
		DBG("LVD reset\n");
	}
	if(Flag & 0x10)
	{
		DBG("cpu debug reset\n");
	}
	if(Flag & 0x20)
	{
		DBG("system reset\n");
	}	
	if(Flag & 0x40)
	{
		DBG("cpu core reset\n");
	}
	DBG("\n");
}

/*
****************************************************************
*  系统主函数
*
*
****************************************************************
*/
int main(void)
{
    uint16_t RstFlag = 0;
    uint16_t len;

    (*(volatile unsigned long *) 0x40020028) |= 0x80000000;
	//此处可第1时间增加相关GPIO的控制；
    MUTE_ON();
    GPIO_PortBModeSet(GPIOB6, 0);////flash boot 打印禁止
    GPIO_PortBModeSet(GPIOB7, 0);////flash boot 打印禁止
	LedDisplayOff();
    #if CFG_LED_EN
	POWER_LED_OFF(); 
    #endif
	Chip_Init(1);

	//Clock_Config(1, 32768);
    HSOC_GPIO_CONFIG();//选择12M晶体时必须调用该函数
    Clock_Config(1, 12000000);
	#if CFG_OVER_FREQ_FOR_PRO_VER
	Clock_PllLock(600000);
	Power_LDO12Config(1250);//core 运行电压提高到1.25V
	#else
	#if CFG_SPDIF_OUT_EN
	Clock_PllLock(540672);//451584=44.1k  540672=48K
	#else
	Clock_PllLock(480000);
    #endif
    #endif

    #if FLASH_BOOT_EN
	RstFlag = Reset_FlagGet_Flash_Boot();
    #else
	RstFlag = Reset_FlagGet();
	Reset_FlagClear();
    #endif

	//如果需要使用NVM内存时，需要调用该API，第一次系统上电需要清除对NVM内存清零操作
	BACKUP_NVMInit();
	
	Clock_Module1Enable(ALL_MODULE1_CLK_SWITCH);
	Clock_Module2Enable(ALL_MODULE2_CLK_SWITCH);

	Clock_SysClkSelect(PLL_CLK_MODE);
	Clock_UARTClkSelect(PLL_CLK_MODE);
#if CFG_HDMI_IN_EN
	Clock_Timer3ClkSelect(RC_CLK_MODE);
#endif
	//Clock_Pll5ClkDivSet(8);
        #if CFG_SPDIF_OUT_EN
        Clock_Pll5ClkDivSet(9);//for spdif out,48k
        #endif
    
    #if FLASH_BOOT_EN
	Remap_DisableTcm();
    Remap_InitTcm(FLASH_ADDR+0x10000, TCM_SIZE);
    #else
    Remap_InitTcm(FLASH_ADDR, TCM_SIZE);
    #endif

    #if CFG_OVER_FREQ_FOR_PRO_VER
	SpiFlashInit(75000000, MODE_4BIT, 0, 1);
	#else
	SpiFlashInit(80000000, MODE_4BIT, 0, 1);
	#endif

    //考虑到大容量的8M flash，写之前需要Unlock，SDK默认不做加锁保护
	//用户为了增加flash 安全性，请根据自己flash大小和实际情况酌情做flash加锁保护机制
	//SpiFlashIOCtrl(IOCTL_FLASH_PROTECT, FLASH_LOCK_RANGE_HALF);//加锁保护code区域
	
	GIE_ENABLE();
	SysTickInit();

	DebugUartInit();
	DBG("\n");
	DBG("/-------------------------------------------------------------------------\n");
	DBG("|                            Karaoke dsp demo                             |\n");
	DBG("|                                                                         |\n");
	DBG("|                 Mountain View Silicon Technology Co.,Ltd.               |\n");
    DBG("|                 MV26_Karaoke_DSP_SDK_V%d.%d.%d                          |\n", CFG_SDK_MAJOR_VERSION, CFG_SDK_MINOR_VERSION, CFG_SDK_PATCH_VERSION);
	DBG("|                 Audio Effect  Lib Version: %s                           |\n", AUDIO_EFFECT_LIBRARY_VERSION);
	DBG("|                 Audio Decoder Lib Version: %s                           |\n", AUDIO_DECODER_LIBRARY_VERSION);
	DBG("|                 Driver Version: %s                                      |\n", GetLibVersionDriver());
	DBG("|                 Chipset Info: %s                                        |\n",CHIPSET_I);
	DBG("|                 Flash boot Ver:%s                          |\n",GetFlashBootVer());
	DBG("/-------------------------------------------------------------------------\n");
	#if FLASH_BOOT_EN
    report_up_grate();
    #endif
	ResetFlagGet(RstFlag);
	
	DmaChannelAutoAssociate();
	DMA_ChannelAllocTableSet(DmaChannelMap);		
	
	#if CFG_SLAVE_UART_EN
	AP80XX_SlaveUartCtrlInit();	
	#endif
	
	//watchdog
	#if CFG_WATCH_DOG_EN
	WDG_Enable(WDG_STEP_4S);
	WDG_Feed();
	#else
	WDG_Disable();
	#endif

	CtrlVarsInit();
	
	CpuVerification();
	
	#if CFG_COMMUNICATION_BY_UART
	UART1_Communication_Init((void *)CFG_UART_COMMUNIC_RX_FIFO_ADDR, CFG_UART_COMMUNIC_RX_FIFO_SIZE, (void *)CFG_UART_COMMUNIC_TX_FIFO_ADDR, CFG_UART_COMMUNIC_TX_FIFO_SIZE);
    #endif
	Communication_Effect_Init();
	
	//key
	KeyInit();
	
    #if CFG_SOFT_POWER_KEY_EN	
	WaitSoftKey();
    #else
	POWER_ON();
	#if CFG_LED_EN
	POWER_LED_ON(); 
    #endif
    #endif
	
    #if CFG_POWER_MONITOR_EN
	PowerMonitorInit();
	#endif

	//audio module
	
	#if !CFG_DYNAMIC_DMA_FIFO_EN
	
	#if (CFG_DAC0_EN && CFG_DAC1_EN)
	AudioDAC_Init(ALL, SupportSampleRateList[gCtrlVars.sys_sample_rate], (void *)CFG_AUDIO_DAC0_FIFO_ADDR, CFG_AUDIO_DAC0_FIFO_SIZE, (void *)CFG_AUDIO_DAC1_FIFO_ADDR, CFG_AUDIO_DAC1_FIFO_SIZE);
    #elif CFG_DAC0_EN
	AudioDAC_Init(DAC0, SupportSampleRateList[gCtrlVars.sys_sample_rate], (void *)CFG_AUDIO_DAC0_FIFO_ADDR, CFG_AUDIO_DAC0_FIFO_SIZE, (void *)CFG_AUDIO_DAC1_FIFO_ADDR, CFG_AUDIO_DAC1_FIFO_SIZE);
    #elif CFG_DAC1_EN
	AudioDAC_Init(DAC1, SupportSampleRateList[gCtrlVars.sys_sample_rate], (void *)CFG_AUDIO_DAC0_FIFO_ADDR, CFG_AUDIO_DAC0_FIFO_SIZE, (void *)CFG_AUDIO_DAC1_FIFO_ADDR, CFG_AUDIO_DAC1_FIFO_SIZE);
    #else
    DGB("ALL DAC OFF!\n");
    #endif
    AudioADC_Init();//don't move

    #if CFG_WATCH_DOG_EN
    WDG_Feed();
    #endif

    #if CFG_I2S0_IN_EN
	AudioI2S_RXInit(I2S0_MODULE,SupportSampleRateList[gCtrlVars.i2s0_sample_rate], (void *)CFG_AUDIO_I2S0_IN_FIFO_ADDR, CFG_AUDIO_I2S0_IN_FIFO_SIZE);
	I2S0_SlaverSraInit();
    #endif
    #if CFG_I2S1_IN_EN
	AudioI2S_RXInit(I2S1_MODULE,SupportSampleRateList[gCtrlVars.i2s1_sample_rate], (void *)CFG_AUDIO_I2S1_IN_FIFO_ADDR, CFG_AUDIO_I2S1_IN_FIFO_SIZE);
    #endif	
    #if CFG_I2S0_OUT_EN
	AudioI2S_TXInit(I2S0_MODULE,SupportSampleRateList[gCtrlVars.i2s0_sample_rate], (void *)CFG_AUDIO_I2S0_OUT_FIFO_ADDR, CFG_AUDIO_I2S0_OUT_FIFO_SIZE);
    #if CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN
	I2S0_OutSraInit();
	#endif
    #endif	
    #if CFG_I2S1_OUT_EN
	AudioI2S_TXInit(I2S1_MODULE,SupportSampleRateList[gCtrlVars.i2s1_sample_rate], (void *)CFG_AUDIO_I2S1_OUT_FIFO_ADDR, CFG_AUDIO_I2S1_OUT_FIFO_SIZE);
    #endif
	
    #if CFG_SPDIF_IN_EN
    AudioSPDIF_RXInit(gCtrlVars.spdif_in_gpio,SupportSampleRateList[gCtrlVars.spdif_sample_rate], (void *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE);
    #endif
    #if CFG_SPDIF_OUT_EN
    AudioSPDIF_TXInit(gCtrlVars.spdif_in_gpio,SupportSampleRateList[gCtrlVars.spdif_sample_rate], (void *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE);
    #endif

	#if CFG_NOISE_REDUCTION_MODE_EN
	memset(usb_fr_ns_buf, 0, sizeof(usb_fr_ns_buf));
	MCUCircular_Config(&usb_fr_ns, usb_fr_ns_buf, sizeof(usb_fr_ns_buf));
	memset(usb_fr_adc_buf, 0, sizeof(usb_fr_adc_buf));
	MCUCircular_Config(&usb_fr_adc, usb_fr_adc_buf, sizeof(usb_fr_adc_buf));
	#endif
	
    #if CFG_USB_IN_EN
	usb_audio_get.fifo_addr = (uint8_t *)CFG_AUDIO_USB_AUDIO_IN_FIFO_ADDR;
	usb_audio_get.fifo_size = CFG_AUDIO_USB_AUDIO_IN_FIFO_SIZE;
	#endif	
	#if CFG_USB_OUT_EN
	usb_audio_put.fifo_addr	= (uint8_t *)CFG_AUDIO_USB_AUDIO_OUT_FIFO_ADDR;
	usb_audio_put.fifo_size = CFG_AUDIO_USB_AUDIO_OUT_FIFO_SIZE;
    #endif	
	#if CFG_USB_IN_EN
	AudioUSB_GetInit(&usb_audio_get);
	#endif
	#if CFG_USB_OUT_EN
	AudioUSB_PutInit(&usb_audio_put);	
	#endif    

	#endif//#if !CFG_DYNAMIC_DMA_FIFO_EN
	
    #if CFG_WATCH_DOG_EN
    WDG_Feed();
    #endif

	//usb module
	#if CFG_USB_EN	
	AudioUSB_InfoInit();
	AudioUSB_ModeSet(CFG_USB_MODE);
	gCtrlVars.usb_timecounter = 0;//延时400MS后再检测USB，防止检测不到,如果到while(1)之前已有延时超过400ms 此值可设置小一点
	DelayMs(50);
	gCtrlVars.usb_link_flag = 0;////get usb status

	#endif
	
    #if CFG_REMINDSOUND_EN
    #if CFG_REMIND_MIX_AUDIO_EN
	remind_sound_get.fifo_addr = (uint8_t *)CFG_AUDIO_REMINDSOUND_FIFO_ADDR;
	remind_sound_get.fifo_size = CFG_AUDIO_REMINDSOUND_FIFO_SIZE;
	RemindSound_Get_Init(&remind_sound_get);
    #endif
	IsRemaindInitOk = sound_clips_all_crc();
	//SoundRemind(SOUND_REMIND_KAICHANG);
    #endif

    FlushMessage();    
	
	Timer2Init();//1ms timer
	
	HWDeviceDected_Init();
    #if CFG_SLAVE_I2C_EN
    IICDeviceInit();
	#endif
	AudioADC_RamCfg();

	PrintDmaUseInfo();

   // WaitMs(1000);//开机POP音大时，可延时下
	
   	gCtrlVars.EffectModeBak = gCtrlVars.EffectMode;
    AudioEffectModeSel(gCtrlVars.EffectMode);
    #if CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN 
    AudioMusic_ChannelSet(gCtrlVars.music_channel);
	#endif
	AudioDAC_ClearBuff();//注意:此函数之后到while(1)之前部分，请不要增加wait延时处理，否则会导致MIC delay变长!!!!
	MUTE_OFF();
	//clk and sample rate config
	AudioClkConfig(gCtrlVars.sample_rate, gCtrlVars.pll_clk_source);
    DBG("Start Run.................\n");
	#if CFG_REMINDSOUND_EN
	//SoundRemind(SOUND_REMIND_KAICHANG);
    #endif	
	while(1)
	{
	    #if CFG_I2S0_RESAMPLE_EN || CFG_I2S1_RESAMPLE_EN
		AudioI2S_Process();
		#endif
        #if CFG_SPDIF_IN_EN
		SPDIFProcess();
		#endif
	    #if CFG_REMIND_MIX_AUDIO_EN
		SoundReminding();
		#endif

		#if CFG_NOISE_REDUCTION_MODE_EN
		if(AudioUSB_GetDataRealLen()>= gCtrlVars.SamplesPerFrame)
		{
			UsbInPcmData = AudioUSB_GetDataX((int16_t *)CFG_AUDIO_USB_AUDIO_IN_BUF_ADDR,  gCtrlVars.SamplesPerFrame);
			AudioDAC_DataSet(DAC0, UsbInPcmData, gCtrlVars.SamplesPerFrame);
		}

		if(AudioADC_DataLenGet(ADC0_MODULE) >= gCtrlVars.SamplesPerFrame)
		{
			Adc0PcmData = AudioADC_DataGetX(ADC0_MODULE, (int16_t *)CFG_AUDIO_ADC0_BUF_ADDR, gCtrlVars.SamplesPerFrame);
			MCPSStart();
			memset(Monitoring, 0, gCtrlVars.SamplesPerFrame*4);
			AudioEffectProcessAECDemo(Adc0PcmData, Monitoring, Monitoring, gCtrlVars.SamplesPerFrame);
			AudioEffectProcessNSDemo(Monitoring, UsbOutPcmData, gCtrlVars.SamplesPerFrame);
			AudioUSB_DataSetX(UsbOutPcmData, UsbOutPcmData, gCtrlVars.SamplesPerFrame);
			MCPSStop();
		}

		#else
		if(((!gCtrlVars.pga0_att) 	 || (gCtrlVars.pga0_att	&& AudioADC_DataLenGet(ADC0_MODULE) >= gCtrlVars.SamplesPerFrame))
		&& ((!gCtrlVars.pga1_att) 	 || (gCtrlVars.pga1_att	&& AudioADC_DataLenGet(ADC1_MODULE) >= gCtrlVars.SamplesPerFrame))
        && ((!CFG_I2S0_IN_EN) || (CFG_I2S0_IN_EN && AudioI2S_GetDataLen(I2S0_MODULE) >= gCtrlVars.SamplesPerFrame))
		&& ((!CFG_I2S1_IN_EN) || (CFG_I2S1_IN_EN && AudioI2S_GetDataLen(I2S1_MODULE) >= gCtrlVars.SamplesPerFrame))
		&& ((!CFG_SPDIF_IN_EN)|| (AudioSPDIF_GetDataLen() >= gCtrlVars.SamplesPerFrame))
		&& ((!CFG_REMINDSOUND_EN) || (CFG_REMINDSOUND_EN  && RemindSound_GetDataLen() >= gCtrlVars.SamplesPerFrame))
		&& ((!CFG_USB_IN_EN) || (CFG_USB_IN_EN  && AudioUSB_GetDataLen()		    >= gCtrlVars.SamplesPerFrame)))
		{

			Adc0PcmData = AudioADC_DataGetX(ADC0_MODULE, (int16_t *)CFG_AUDIO_ADC0_BUF_ADDR, gCtrlVars.SamplesPerFrame);
			
			Adc1PcmData = AudioADC_DataGetX(ADC1_MODULE, (int16_t *)CFG_AUDIO_ADC1_BUF_ADDR, gCtrlVars.SamplesPerFrame);

            #if CFG_I2S0_IN_EN
			I2SIN0PcmData = AudioI2S_GetDataX(I2S0_MODULE, (int16_t *)CFG_AUDIO_I2S0_IN_BUF_ADDR, gCtrlVars.SamplesPerFrame);
            #endif
			
            #if CFG_I2S1_IN_EN
			I2SIN1PcmData = AudioI2S_GetDataX(I2S1_MODULE, (int16_t *)CFG_AUDIO_I2S1_IN_BUF_ADDR, gCtrlVars.SamplesPerFrame);
            #endif
			
            #if CFG_SPDIF_IN_EN
			SPDIFInPcmData = AudioSPDIF_GetDataX((int16_t *)CFG_AUDIO_SPDIF_BUF_ADDR,gCtrlVars.SamplesPerFrame);
            #endif			
			
			#if CFG_USB_IN_EN
			UsbInPcmData = AudioUSB_GetDataX((int16_t *)CFG_AUDIO_USB_AUDIO_IN_BUF_ADDR,  gCtrlVars.SamplesPerFrame);
			#endif
			
            #if CFG_REMIND_MIX_AUDIO_EN
			RemindInPcmData = AudioRemind_GetDataX((int16_t *)CFG_AUDIO_REMINDSOUND_IN_BUF_ADDR,  gCtrlVars.SamplesPerFrame);
			#endif

			AudioSource_Process(&Adc0PcmData, &Adc1PcmData,&SPDIFInPcmData);
			
			MCPSStart();
			if(AudioEffectsProcess)AudioEffectsProcess(Adc0PcmData, I2SIN0PcmData, I2SIN1PcmData, UsbInPcmData, SPDIFInPcmData, Adc1PcmData, RemindInPcmData, Monitoring, Recording, UsbOutPcmData, gCtrlVars.SamplesPerFrame);
            MCPSStop();

            //-消除可能出在极端情况下出现杂音---------//
            if( (Adc0PcmData == NULL)&&(Adc1PcmData == NULL)&&(RemindInPcmData == NULL)&&(UsbInPcmData == NULL)&&(SPDIFInPcmData == NULL)&&(I2SIN0PcmData == NULL)&&(I2SIN1PcmData == NULL))
            {
               continue;
            }
			
			#if CFG_DAC0_EN
			AudioDAC_DataSet(DAC0, (uint8_t *)Monitoring, gCtrlVars.SamplesPerFrame);
			#endif

			#if CFG_DAC1_EN
			AudioDAC_DataSet(DAC1, (uint8_t *)Recording, gCtrlVars.SamplesPerFrame);
			#endif

			#if CFG_USB_OUT_EN
			AudioUSB_DataSetX(UsbOutPcmData, Recording, gCtrlVars.SamplesPerFrame);
			#endif
			
            #if CFG_I2S0_OUT_EN
            #if CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN
			I2S0_SraInData(I2S0_MODULE, (uint8_t *)Monitoring, gCtrlVars.SamplesPerFrame);
            #else
			AudioI2S_DataSet(I2S0_MODULE, (uint8_t *)Monitoring, gCtrlVars.SamplesPerFrame);
            #endif
            #endif

            #if CFG_I2S1_OUT_EN
            AudioI2S_DataSet(I2S1_MODULE, (uint8_t *)Monitoring, gCtrlVars.SamplesPerFrame);
            #endif

            #if CFG_SPDIF_OUT_EN
            AudioSPDIF_DataSet(gCtrlVars.sample_rate, Monitoring, gCtrlVars.SamplesPerFrame );
            #endif			
		}
		#endif
		#if CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN
		I2S0_SraOutData();
        #endif
		
        #if CFG_I2S0_IN_EN
        I2S0_SlaverSraGetData();
        #endif

		#if CFG_COMMUNICATION_BY_UART
		UART1_Communication_Receive_Process();
		#endif

		#if CFG_USB_EN
		OTG_DeviceRequestProcess();
		void UsbAudioSRC(void);
		UsbAudioSRC();
		#endif

		#if CFG_WATCH_DOG_EN
		WDG_Feed();
		#endif

		HWDeviceDected();

		MiscDeviceProcess();

		KeyProcess();

        #if CFG_SLAVE_UART_EN
		AP80XX_SlaveStateCtrl();
		#endif	
		
		#if CFG_USB_HW_MICRO_ADJUST
        UsbInSampleRateAdjust();
		#endif

		#if CFG_HDMI_IN_EN
		if(gCtrlVars.music_channel == MUSIC_INPUT_TYPE_HDMI)
		{
			HDMI_CEC_Scan();
		}		
        #endif
	}

    //Just make compiler happy ^_^
    //return 0;
}
/*
****************************************************************
*  audio 相关时钟配置函数
*
*
****************************************************************
*/
void AudioClkConfig(uint32_t sample_rate, uint8_t mclk_source)
{
	MCLK_CLK_SEL  mclk_select=0;

	//CLK select///////////////////////////////////////
    #if CFG_USB_HW_MICRO_ADJUST
	if(mclk_source == 0)
	{
		if((sample_rate == 11025) || (sample_rate == 22050) || (sample_rate == 44100) || (sample_rate == 88200))
		{
			Clock_AudioPllClockSet(PLL_CLK_1,1,42*256 + 132);////for DAC0,DAC1
			mclk_select = PLL_CLOCK1;

		}
		else
		{
			Clock_AudioPllClockSet(PLL_CLK_1,1,39*256 + 16);////for DAC0,DAC1 44k=42*256 + 132  48k=39*256 + 16
			mclk_select = PLL_CLOCK1;
		}

	}
	else
	{
		Clock_AudioPllClockSet(PLL_CLK_1, PLL_CLK_GEN, 0);
		mclk_select   = GPIO_IN0;
	}

	GlobalMclkSet();

    #if CFG_USB_HW_MICRO_ADJUST
	//若I2S_IN作为master,并且USB 的CFG_SAMPLE_RATE_ADJUST使能打开，为了完善微调导致的I2S_IN卡顿问题，
	//建议I2S的mclk选择PLL_CLOCK2， 同时打开如下函数调用配置为11.2896M
    //Clock_AudioPllClockSet(PLL_CLK_2,PLL_CLK_USER_DEF,0x2A84);//11.2896M
    #endif

    #if CFG_OVER_FREQ_FOR_PRO_VER
	Clock_AudioPllClockAutoSet(PLL_CLK_2);// 12.288M
	Clock_AudioPllClockAutoSet(PLL_CLK_1);// 11.2896M
	#endif
	
	if(gCtrlVars.pga0_att)
	{
		Clock_AudioMclkSel(AUDIO_ADC0, gCtrlVars.adc0_mclk_src);
	}

	if(gCtrlVars.pga1_att)
	{
		Clock_AudioMclkSel(AUDIO_ADC1, gCtrlVars.adc1_mclk_src);
	}
	#if CFG_DAC0_EN
	Clock_AudioMclkSel(AUDIO_DAC0, gCtrlVars.dac0_mclk_src);
	#endif
	#if CFG_DAC1_EN
	Clock_AudioMclkSel(AUDIO_DAC1, gCtrlVars.dac1_mclk_src);
	#endif
    #if (CFG_I2S0_IN_EN || CFG_I2S0_OUT_EN)
	Clock_AudioMclkSel(AUDIO_I2S0, gCtrlVars.i2s0_mclk_src);
    #endif
    #if (CFG_I2S1_IN_EN || CFG_I2S1_OUT_EN)
    Clock_AudioMclkSel(AUDIO_I2S1, gCtrlVars.i2s1_mclk_src);
    #endif

    #else

	if(mclk_source == 0)
	{
		if((sample_rate == 11025) || (sample_rate == 22050) || (sample_rate == 44100) || (sample_rate == 88200))
		{
                        #if CFG_SPDIF_OUT_EN
			Clock_AudioPllClockAutoSet(PLL_CLK_1);// 12.288M
                        #endif
			Clock_AudioPllClockSet(PLL_CLK_1, PLL_CLK_GEN, 0);
			mclk_select = PLL_CLOCK1;
		}
		else
		{
			Clock_AudioPllClockSet(PLL_CLK_2, PLL_CLK_GEN, 0);
			mclk_select = PLL_CLOCK2;
		}
	}
	else
	{
		Clock_AudioPllClockSet(PLL_CLK_1, PLL_CLK_GEN, 0);
		mclk_select = GPIO_IN0;
	}
    #if CFG_SPDIF_OUT_EN
	Clock_AudioPllClockAutoSet(PLL_CLK_2);//for spdif out,48k
	//Clock_AudioPllClockSet(PLL_CLK_1, PLL_CLK_USER_DEF, 40*256+ 0*256);
	//mclk_select = PLL_CLOCK2;//48k
	#endif
	
	#if CFG_OVER_FREQ_FOR_PRO_VER
	Clock_AudioPllClockAutoSet(PLL_CLK_2);// 12.288M
	Clock_AudioPllClockAutoSet(PLL_CLK_1);// 11.2896M
	#endif
	
	GlobalMclkSet();
        #if CFG_SPDIF_OUT_EN
	gCtrlVars.adc0_mclk_src = mclk_select;
	gCtrlVars.adc1_mclk_src = mclk_select;
	gCtrlVars.dac0_mclk_src = mclk_select;
	gCtrlVars.dac1_mclk_src = mclk_select;
        #endif
	if(gCtrlVars.pga0_att)
	{
		Clock_AudioMclkSel(AUDIO_ADC0, gCtrlVars.adc0_mclk_src);
	}

	if(gCtrlVars.pga1_att)
	{
		Clock_AudioMclkSel(AUDIO_ADC1, gCtrlVars.adc1_mclk_src);
	}
	#if CFG_DAC0_EN
	Clock_AudioMclkSel(AUDIO_DAC0, gCtrlVars.dac0_mclk_src);
	#endif
	#if CFG_DAC1_EN
	Clock_AudioMclkSel(AUDIO_DAC1, gCtrlVars.dac1_mclk_src);
	#endif
    #if (CFG_I2S0_IN_EN || CFG_I2S0_OUT_EN)
	Clock_AudioMclkSel(AUDIO_I2S0, gCtrlVars.i2s0_mclk_src);
    #endif
    #if (CFG_I2S1_IN_EN || CFG_I2S1_OUT_EN)
    Clock_AudioMclkSel(AUDIO_I2S1, gCtrlVars.i2s1_mclk_src);
    #endif

    #endif///////end of CFG_USB_HW_MICRO_ADJUST

}
/*
****************************************************************
*  audio 模拟输入通道配置函数
*
*
****************************************************************
*/
void AudioADC_ChannelSet(void)
{
	AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,  (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel);
	AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel);
	AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
	AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
	AudioADC_VolSet(ADC0_MODULE, gCtrlVars.adc0_dig_l_vol, gCtrlVars.adc0_dig_r_vol);

	if(gCtrlVars.pga1_l_channel == INPUT_FMIN_LEFT)
	{
		GPIO_PortBModeSet(GPIOB7, 4); 

		#if (DBG_UART_IO == UART1_N2) && CFG_DEBUG_EN
		//#error  debug uart error
		#endif
	}
	if(gCtrlVars.pga1_r_channel == INPUT_FMIN_RIGHT)
	{
		GPIO_PortBModeSet(GPIOB6, 4); 
		#if (DBG_UART_IO == UART1_N2) && CFG_DEBUG_EN
		//#error  debug uart error
		#endif
	}
	AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
	AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
	AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
	AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
	AudioADC_VolSet(ADC1_MODULE, gCtrlVars.adc1_dig_l_vol, gCtrlVars.adc1_dig_r_vol);
     
	AudioADC_MicBias1Enable(TRUE);
	AudioADC_MicBias2Enable(TRUE);
	#if CFG_DAC_DIRECT_DRV_EP
	AudioADC_VcomConfig(0);
	#else
	AudioADC_VcomConfig(TRUE);
    #endif
	AudioADC_AGCChannelSel(ADC0_MODULE,0,0);
	AudioADC_AGCChannelSel(ADC1_MODULE,0,0);

	#if CFG_MICIN_DIFF_EN
	if(gCtrlVars.pga0_diff_en)
	{
		gCtrlVars.pga0_att = ANA_INPUT_TYPE_MIC;
		if(gCtrlVars.pga0_diff_mode == 0)///
	    {
	    	AudioADC_PGAMode(1, 1);
	    }
	    if(gCtrlVars.pga0_diff_mode == 1)///l diff input
	    {
	    	AudioADC_PGAMode(0, 1);
	    }
	    if(gCtrlVars.pga0_diff_mode == 2)///r diff input
	    {
	    	AudioADC_PGAMode(1, 0);
	    }
		if(gCtrlVars.pga0_diff_mode == 3)///l,r diff input
	    {
	    	AudioADC_PGAMode(0, 0);
	    }
		AudioADC_PGADiffGainSel(gCtrlVars.pga0_diff_l_gain, gCtrlVars.pga0_diff_r_gain);
	}
	#endif
}

/*
****************************************************************
*  audio adc初始化配置函数
*
*
****************************************************************
*/
void AudioADC_Init(void)
{
     AudioADC_AnaInit();

	 if(gCtrlVars.pga0_att)
	 {
		AudioADC_DigitalInit(ADC0_MODULE, SupportSampleRateList[gCtrlVars.adc0_sample_rate], (void *)CFG_AUDIO_ADC0_FIFO_ADDR, CFG_AUDIO_ADC0_FIFO_SIZE);
	 }
	 
	 if(gCtrlVars.pga1_att)
	 {
		AudioADC_DigitalInit(ADC1_MODULE, SupportSampleRateList[gCtrlVars.adc1_sample_rate], (void *)CFG_AUDIO_ADC1_FIFO_ADDR, CFG_AUDIO_ADC1_FIFO_SIZE);
	 }

	 AudioADC_ChannelSet();
     #if CFG_DMIC0_IN_EN
	 GPIO_PortAModeSet(GPIOA25, 6);  //GPIO DMIC0 Data
	 GPIO_PortAModeSet(GPIOA26, 9);  //GPIO DMIC0 Clock

	 AudioADC_DMICDownSampleSel(ADC0_MODULE, DOWN_SR_64);
	 AudioADC_DMICEnable(ADC0_MODULE);
	 #endif

	 #if CFG_DMIC1_IN_EN
	 GPIO_PortAModeSet(GPIOA27, 7);  //GPIO DMIC1 Clock
	 GPIO_PortAModeSet(GPIOA28, 3);  //GPIO DMIC1 Data

	 AudioADC_DMICDownSampleSel(ADC1_MODULE, DOWN_SR_64);
	 AudioADC_DMICEnable(ADC1_MODULE);
	 #endif
}
/*
****************************************************************
*  audio buffer配置函数
*
*
****************************************************************
*/
void AudioADC_RamCfg(void)
{
	Adc0PcmData       = NULL;
    Adc1PcmData       = NULL;

	I2SIN0PcmData     = CFG_I2S0_IN_EN? (int16_t *)CFG_AUDIO_I2S0_IN_BUF_ADDR 	  : NULL;
    I2SIN1PcmData     = CFG_I2S1_IN_EN? (int16_t *)CFG_AUDIO_I2S1_IN_BUF_ADDR 	  : NULL;
	
	SPDIFInPcmData    = CFG_SPDIF_IN_EN? (int16_t *)CFG_AUDIO_SPDIF_BUF_ADDR 	  : NULL;
	
    UsbInPcmData      = CFG_USB_IN_EN? (int16_t *)CFG_AUDIO_USB_AUDIO_IN_BUF_ADDR   : NULL;
	
	RemindInPcmData   = CFG_REMINDSOUND_EN? (int16_t *)CFG_AUDIO_REMINDSOUND_IN_BUF_ADDR: NULL;
	
    Monitoring	      = (int16_t *)CFG_AUDIO_VOICE_MONITOR_BUF_ADDR;
    Recording	      = (int16_t *)CFG_AUDIO_VOICE_RECORD_BUF_ADDR;

	UsbOutPcmData     = CFG_USB_OUT_STEREO_EN? (int16_t *)CFG_AUDIO_VOICE_USB_RECORD_BUF_ADDR : NULL;

	
    if(gCtrlVars.pga0_att)
    {
		AudioADC_Enable(ADC0_MODULE);
		DMA_ChannelEnable(PERIPHERAL_ID_AUDIO_ADC0_RX);
		Adc0PcmData       = (int16_t *)CFG_AUDIO_ADC0_BUF_ADDR;
    }
    
    if(gCtrlVars.pga1_att)
    {
		AudioADC_Enable(ADC1_MODULE);
		DMA_ChannelEnable(PERIPHERAL_ID_AUDIO_ADC1_RX);
		Adc1PcmData = (int16_t *)CFG_AUDIO_ADC1_BUF_ADDR;
    }
}
/*
****************************************************************
*  usb ogt初始化函数
*
*
****************************************************************
*/
void AudioUSB_InfoInit(void)
{
#if CFG_USB_EN

#if 1//若反馈某些手机通话声音走手机speaker输出，请屏蔽这里完善下
    gDeviceVID					    = 0xff01;
    gDevicePID					    = CFG_USB_MODE+1;
#else
    gDeviceVID					    = 0x1234;
    gDevicePID					    = 0x8888;
#endif
	gDeviceProductString		    = (uint8_t*)DEVICE_PRDUCT_STRING; 		//max length: 32bytes
	gDeviceString_Manu 		        = (uint8_t*)DEVICE_STRING_MANU;			    //max length: 32bytes
	gDeviceString_SerialNumber      = (uint8_t*)"20180508";					//max length: 32bytes
	
	gCtrlVars.UsbMicSampleRate	    = gCtrlVars.sample_rate;			         //USB声卡SPEAKER采样率
	gCtrlVars.UsbAudioSampleRate    = gCtrlVars.sample_rate;			         //USB声卡MIC采样率

	gCtrlVars.UsbAudioVolume        = 63;
	gCtrlVars.UsbAudioMute          = 0;
	gCtrlVars.UsbMicVolume          = 63;
	gCtrlVars.UsbMicToSpeakerVolume = 63;
	gCtrlVars.UsbMicMute            = 0;
	gCtrlVars.UsbMicToSpeakerMute   = 0;
	gCtrlVars.usb_online            = 0;
    gCtrlVars.usb_uploading         = 0;
    gCtrlVars.usb_downloading       = 0;
	gCtrlVars.usb_audio_upload_flag = 0;
	#if CFG_UPGRADE_UDISK_EN
	OTG_PortSetDetectMode(TRUE, TRUE);///,host disable  ,device enable!!!!!!!!
	#else
	OTG_PortSetDetectMode(FALSE, TRUE);///,host disable  ,device enable!!!!!!!!
	#endif
#if  CFG_USB_MODE == AUDIO_SURROUND_7
	if(gCtrlVars.vb71==0)
	{
		gDeviceProductString		    = (uint8_t*)"MV Audio Surround 7.1"; 		//max length: 32bytes
		gDeviceString_Manu 		        = (uint8_t*)DEVICE_STRING_MANU;			    //max length: 32bytes
		gDeviceString_SerialNumber      = (uint8_t*)"20180508";
	    gDeviceVID					    = 0xff07;
	    gDevicePID					    = CFG_USB_MODE+12;		//max length: 32bytes
	}
	else
	{
		gDeviceProductString		    = (uint8_t*)"MV Audio Surround 2.1"; 		//max length: 32bytes
		gDeviceString_Manu 		        = (uint8_t*)DEVICE_STRING_MANU;			    //max length: 32bytes
		gDeviceString_SerialNumber      = (uint8_t*)"20180508";					//max length: 32bytes
	    gDeviceVID					    = 0xff06;
	    gDevicePID					    = AUDIO_HID+12;
	}
#endif //end of #if  CFG_USB_MODE == AUDIO_SURROUND_7

#endif
}
/*
****************************************************************
*  usb开关函数
*
*
****************************************************************
*/
void AudioUSB_OnOff(uint8_t UsbOn)
{
#if CFG_USB_EN
	if(UsbOn)
	{
		#if 1
		OTG_DeviceConnect();
		#else
	    AudioUSB_ModeSet(CFG_USB_MODE);
	   	GPIO_PortBModeSet(GPIOB2, 5);
    	GPIO_PortBModeSet(GPIOB3, 5);
	   	AudioUSB_InfoInit();
		gCtrlVars.usb_timecounter = 0;//延时400MS后再检测USB，防止检测不到,如果到while(1)之前已有延时超过400ms 此值可设置小一点
		DelayMs(50);
		gCtrlVars.usb_link_flag = 0;////get usb status
		#endif
	}
	else
	{
		OTG_DeviceDisConnect();
		//GPIO_PortBModeSet(GPIOB2, 0);
    	//GPIO_PortBModeSet(GPIOB3, 0);
		//NVIC_DisableIRQ(Usb_IRQn);
	}
#endif
}

/*
****************************************************************
*  pc是否连接检测函数
*  要求》50MS检测一次
*
****************************************************************
*/
bool IsPcLink(void)
{
#if CFG_USB_EN

    uint32_t online;

    static uint8_t usb_timer = 100;

	if(gCtrlVars.usb_uploading)
	{
		gCtrlVars.usb_uploading--;
	}

	if(gCtrlVars.usb_downloading)
	{
		gCtrlVars.usb_downloading--;
	}

	if(gCtrlVars.usb_timecounter)
	{
		gCtrlVars.usb_timecounter--;
	}

    if(++usb_timer < 20)//20*3ms=60ms
    {
    	return gCtrlVars.usb_online;
    }
    usb_timer = 0;

	if(gCtrlVars.usb_timecounter == 0)
	{
		//online = OTG_PortDeviceIsLink();
		online = *(uint16_t*)0x4000030C;////get usb status
		if(gCtrlVars.usb_link_flag != online)
		{
			gCtrlVars.usb_link_flag = online;
			online = 1;
		}
		else
		{
			online = 0;
		}
	}
	else
	{
		return gCtrlVars.usb_online;
	}

	if(online)
	{
		if(gCtrlVars.usb_online == 0)
		{
			DBG("PC Online\n");
			//AudioUSB_ModeSet(CFG_USB_MODE);
			//gCtrlVars.usb_timecounter = 150;
		}

		gCtrlVars.usb_online = 1;////PC Online

	}
	else
	{
		if(gCtrlVars.usb_online)
		{
			DBG("PC offline\n");
			UsbAudioSpeaker.AltSet = 0;
			gCtrlVars.usb_android = 0;
		}

		gCtrlVars.usb_online =  0;////PC offline

	}

    return gCtrlVars.usb_online;

#else/// end of CFG_USB_IN_EN

    return FALSE;

#endif
}
/*
****************************************************************
*  linein 模拟输入通道配置函数
*
*
****************************************************************
*/
void AudioLinein_ChannelSet(uint8_t ChannelSel)
{
    #if CFG_LINE_IN_EN
	switch(ChannelSel)
	{
	
		case MUSIC_ANA_CHAN_LINE1://-----line1 input--只能和ADC0连接 ------------------------------//   
			if(((gCtrlVars.mic_channel & BIT(INPUT_MIC3))	== BIT(INPUT_MIC3))||
			   ((gCtrlVars.mic_channel & BIT(INPUT_MIC4))	== BIT(INPUT_MIC4)))
			{
				return;
		   	}
			gCtrlVars.line_channel = BIT(INPUT_LINEIN1_LEFT) | BIT(INPUT_LINEIN1_RIGHT);	
			
			gCtrlVars.pga0_l_channel	       = INPUT_LINEIN1_LEFT;///line1
			gCtrlVars.pga0_r_channel	       = INPUT_LINEIN1_RIGHT;///line1
			gCtrlVars.pga0_att                 = ANA_INPUT_TYPE_LINEIN;
			//gCtrlVars.pga0_l_gain			   = CFG_LINE_GAIN;
			//gCtrlVars.pga0_r_gain			   = CFG_LINE_GAIN;	
			AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,  INPUT_NONE);
	        AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT, INPUT_NONE);
			break;
			
		case MUSIC_ANA_CHAN_LINE2://-----line2 input--可以和  ADC0,ADC1  连接------------------------------//
			gCtrlVars.line_channel = BIT(INPUT_LINEIN2_LEFT) | BIT(INPUT_LINEIN2_RIGHT);
			if(((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1))||
			   ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
			{
				gCtrlVars.pga0_l_channel	  = INPUT_LINEIN2_LEFT;///line1
				gCtrlVars.pga0_r_channel	  = INPUT_LINEIN2_RIGHT;///line1
				gCtrlVars.pga0_att            = ANA_INPUT_TYPE_LINEIN;
				gCtrlVars.line2_adc_l_channel   = 0;
				gCtrlVars.line2_adc_r_channel   = 0;
		   	}
            else 
			{
				gCtrlVars.pga1_l_channel	  = INPUT_LINEIN2_LEFT;///line1
				gCtrlVars.pga1_r_channel	  = INPUT_LINEIN2_RIGHT;///line1
				gCtrlVars.pga1_att            = ANA_INPUT_TYPE_LINEIN;
				gCtrlVars.line2_adc_l_channel   = 1;
				gCtrlVars.line2_adc_r_channel   = 1;
		   	}					    
			if(gCtrlVars.pga0_att == ANA_INPUT_TYPE_LINEIN)
			{
				//gCtrlVars.pga0_l_gain			   = CFG_LINE_GAIN;
				//gCtrlVars.pga0_r_gain			   = CFG_LINE_GAIN;
				AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,  INPUT_NONE);
	            AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT, INPUT_NONE);
			}
			if(gCtrlVars.pga1_att == ANA_INPUT_TYPE_LINEIN)
			{
				//gCtrlVars.pga1_l_gain			   = CFG_LINE_GAIN;
				//gCtrlVars.pga1_r_gain			   = CFG_LINE_GAIN;
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_NONE);
	            AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_NONE);
			}
			break;
			
		case MUSIC_ANA_CHAN_LINE3://-----line3 input--只能和  ADC1	连接------------------------------//
			if(((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1))||
			   ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
			{				
				return;
		   	}
			gCtrlVars.line_channel 			   = BIT(INPUT_MIC2) | BIT(INPUT_MIC1);   
			gCtrlVars.pga1_l_channel	       = INPUT_MIC2;///line1
			gCtrlVars.pga1_r_channel	       = INPUT_MIC1;///line1
			gCtrlVars.pga1_att           	   = ANA_INPUT_TYPE_LINEIN;
			//gCtrlVars.pga1_l_gain			   = CFG_LINE_GAIN;
			//gCtrlVars.pga1_r_gain			   = CFG_LINE_GAIN;
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_NONE);
            AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_NONE);
			break;
			
		case MUSIC_ANA_CHAN_FMIN: ////-----fm input--只能和  ADC1	连接------------------------------//
			if(((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1))||
			   ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
			{		
				return;
		   	}
			gCtrlVars.line_channel 				= BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT);
            gCtrlVars.pga1_l_channel	 		= INPUT_FMIN_LEFT;///line1
            gCtrlVars.pga1_r_channel	 		= INPUT_FMIN_RIGHT;///line1
            gCtrlVars.pga1_att           		= ANA_INPUT_TYPE_LINEIN;
            gCtrlVars.pga1_l_gain			    = CFG_LINE_GAIN;
			gCtrlVars.pga1_r_gain			    = CFG_LINE_GAIN;
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_NONE);
            AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_NONE);
			break;	
			
		case MUSIC_ANA_CHAN_LINE2_FMIN:
			if(((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1))||
			   ((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
			{		
				return;
		   	}
			gCtrlVars.line_channel 				= BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT);
            gCtrlVars.pga1_l_channel	 		= INPUT_FMIN_LEFT;///line1
            gCtrlVars.pga1_r_channel	 		= INPUT_FMIN_RIGHT;///line1
            gCtrlVars.pga1_att           		= ANA_INPUT_TYPE_LINEIN;
            gCtrlVars.pga1_l_gain			    = CFG_LINE_GAIN;
			gCtrlVars.pga1_r_gain			    = CFG_LINE_GAIN;
			
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_NONE);
            AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_NONE);

			AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_FMIN_LEFT);
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_FMIN_LEFT);
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  INPUT_LINEIN2_LEFT);
			AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, INPUT_LINEIN2_RIGHT);
			break;
	}
	
	gCtrlVars.line_hw_channel       = gCtrlVars.line_channel;	

	AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,  (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel);
	AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel);
	AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
	AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
	//AudioADC_VolSet(ADC0_MODULE, gCtrlVars.adc0_dig_l_vol, gCtrlVars.adc0_dig_r_vol);	

	AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,  (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
	AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
	AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
	AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
	//AudioADC_VolSet(ADC1_MODULE, gCtrlVars.adc1_dig_l_vol, gCtrlVars.adc1_dig_r_vol);
	#endif
}

/*
****************************************************************
*  music 输入通道配置函数
*
*
****************************************************************
*/
#if CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
void AudioMusic_ChannelSet(uint8_t MusicChannelSel)
{
    static uint8_t MusicChannelSelBak = MUSIC_INPUT_TYPE_NONE;

	if(MusicChannelSelBak == MusicChannelSel)
	{
		return;
	}
	#if CFG_HDMI_IN_EN
	if(MusicChannelSelBak == MUSIC_INPUT_TYPE_HDMI)
	{		extern void HDMI_CEC_SetSystemAudioModeoff(void);
	    HDMI_CEC_TerminationARC();
	    #if 1//若从HDMI模式切换到其他模式，ARC音频声音转为电视输出，则需要打开此部分代码
	    WaitMs(200);
	    HDMI_CEC_SetSystemAudioModeoff();
		WaitMs(200);
		#endif
		HDMI_CEC_DDC_DeInit();
	}
	#endif
	MusicChannelSelBak = MusicChannelSel;
	switch(MusicChannelSel)
	{	
		case MUSIC_INPUT_TYPE_NONE:
			break;
			
		#if CFG_LINE_IN_EN
		case MUSIC_INPUT_TYPE_LINEIN1:			
			AudioLinein_ChannelSet(MUSIC_ANA_CHAN_LINE1);
			break;
		case MUSIC_INPUT_TYPE_LINEIN2:
			AudioLinein_ChannelSet(MUSIC_ANA_CHAN_LINE2);
			break;
		case MUSIC_INPUT_TYPE_LINEIN3:
			AudioLinein_ChannelSet(MUSIC_ANA_CHAN_LINE3);
			break;
		case MUSIC_INPUT_TYPE_LINEIN4:
			AudioLinein_ChannelSet(MUSIC_ANA_CHAN_FMIN);
			break;
		#endif
		
		#if CFG_OPTICAL_EN
		case MUSIC_INPUT_TYPE_OPTICAL:	
			gCtrlVars.spdif_in_gpio  = CFG_SPDIF_IO_OPTICAL;
			#if CFG_DYNAMIC_DMA_FIFO_EN
			DmaFiFoAutoAssociate();
			#else
 		    AudioSPDIF_RXInit(gCtrlVars.spdif_in_gpio,SupportSampleRateList[gCtrlVars.spdif_sample_rate], (void *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE);
			#endif
			break;
		#endif
		
		#if CFG_COAXIAL_EN
		case MUSIC_INPUT_TYPE_COAXIAL:
			gCtrlVars.spdif_in_gpio  = CFG_SPDIF_IO_COAXIAL;
			#if CFG_DYNAMIC_DMA_FIFO_EN
			DmaFiFoAutoAssociate();
			#else
		    AudioSPDIF_RXInit(gCtrlVars.spdif_in_gpio,SupportSampleRateList[gCtrlVars.spdif_sample_rate], (void *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE);
			#endif
			break;
		#endif
		
		#if CFG_HDMI_IN_EN
		case MUSIC_INPUT_TYPE_HDMI:			
			gCtrlVars.spdif_in_gpio  = CFG_SPDIF_IO_HDMI;
			#if CFG_DYNAMIC_DMA_FIFO_EN
			DmaFiFoAutoAssociate();
			#else
			AudioSPDIF_RXInit(gCtrlVars.spdif_in_gpio,SupportSampleRateList[gCtrlVars.spdif_sample_rate], (void *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE);	
			#endif			
			HDMI_CEC_DDC_Init();
	        //HDMI_ARC_Init((uint16_t *)CFG_AUDIO_SPDIF_FIFO_ADDR, CFG_AUDIO_SPDIF_FIFO_SIZE, &hdmiInPlayCt->hdmiPcmCircularBuf);
			break;
		#endif
		//case MUSIC_INPUT_TYPE_USB:
		//	break;
		//case MUSIC_INPUT_TYPE_I2S1:
		//	break;
		//case MUSIC_INPUT_TYPE_I2S2:
		//	break;
	}
	gCtrlVars.AutoRefresh = 1;
}
#endif
/*
****************************************************************
* 音源选择函数--demo
* 1，可以单独选择一个音源，或多路混合,取消
*
****************************************************************
*/
void AudioSource_Process(uint32_t Adc0, uint32_t Adc1, uint32_t Spdif)
{
     #if CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
	 uint32_t *adc0_in,*adc1_in,*spdif_in;
	 adc0_in = (uint32_t *)Adc0;
	 adc1_in = (uint32_t *)Adc1;
	 spdif_in = (uint32_t *)Spdif;

     if((gCtrlVars.music_channel == MUSIC_INPUT_TYPE_OPTICAL)
     || (gCtrlVars.music_channel == MUSIC_INPUT_TYPE_COAXIAL)
     || (gCtrlVars.music_channel == MUSIC_INPUT_TYPE_HDMI))
     {
		if(((gCtrlVars.mic_channel & BIT(INPUT_MIC1))	== BIT(INPUT_MIC1))||((gCtrlVars.mic_channel & BIT(INPUT_MIC2))	== BIT(INPUT_MIC2)))
		{
			*adc0_in = 0;
		}
		else
		{
			*adc1_in = 0;
		}
	}
	else if(gCtrlVars.music_channel == MUSIC_INPUT_TYPE_USB)
	{
		*adc0_in = 0;
		*adc1_in = 0;
		*spdif_in = 0;
	}
	else
	{
		*spdif_in = 0;
	}
    #endif
}
/*
****************************************************************
*  系统MCPS资源统计开始函数
*
*
****************************************************************
*/
void MCPSStart(void)
{
	__nds32__mtsr(0, NDS32_SR_PFMC0);
	__nds32__mtsr(1, NDS32_SR_PFM_CTL);
}
/*
****************************************************************
*  系统MCPS资源统计结束函数
*
*
****************************************************************
*/
void MCPSStop(void)
{
	uint64_t cycle_value;

	__nds32__mtsr(0, NDS32_SR_PFM_CTL);
	cycle_value = __nds32__mfsr(NDS32_SR_PFMC0);
	gCtrlVars.cpu_mips = cycle_value * (uint64_t)gCtrlVars.sample_rate /gCtrlVars.SamplesPerFrame / 1000000;
}
/*
****************************************************************
*  清除所有音频数据的缓存，仿止延时偏大
*  有关的数据通音频数据通路在此增加
*
****************************************************************
*/
void AudioDAC_ClearBuff(void)
{
	while(1)
	{
		uint16_t len,len1;
		len = 0;
		len1 = 0;
#if CFG_WATCH_DOG_EN
		WDG_Feed();
#endif
		if(gCtrlVars.pga0_att)
		{
			Adc0PcmData  = (int16_t *)CFG_AUDIO_ADC0_BUF_ADDR;
			len = AudioADC_DataGet(ADC0_MODULE, Adc0PcmData, gCtrlVars.SamplesPerFrame);
		}

		if(gCtrlVars.pga1_att)
		{
			Adc1PcmData  = (int16_t *)CFG_AUDIO_ADC1_BUF_ADDR;
			len1 =  AudioADC_DataGet(ADC1_MODULE, Adc1PcmData, gCtrlVars.SamplesPerFrame);
		}

		if( (len < 48) && (len1 < 48) )
		{
			break;
		}
	}
}


