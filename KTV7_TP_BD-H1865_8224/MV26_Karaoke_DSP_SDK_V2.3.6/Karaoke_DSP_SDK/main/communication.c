#include <stdint.h>
#include <string.h>
#include <nds32_intrinsic.h>
#include "gpio.h"
#include "uarts.h"
#include "dma.h"
#include "uarts_interface.h"
#include "timeout.h"
#include "debug.h"
#include "config.h"
#include "i2s.h"
#include "i2s_interface.h"
#include "clk.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "audio_effect.h"
#include "audio_adc.h"
#include "dac.h"
#include "audio_effect_interface.h"
#include "misc.h"
#include "communication.h"
#include "audio_effect_library.h"
#include "version.h"

uint8_t  tx_buf[256]     = {0xa5, 0x5a, 0x00, 0x00,};
//uint8_t  crypto_buff[4] = {'M','V','1','2'};

#if CFG_USB_EN

uint8_t  hid_rx_buf[256];
uint8_t  hid_tx_buf[256];

#endif

#if CFG_AUDIO_EFFECT_NS_2MIC_EN
uint8_t es_aec_param[8] = {0x65, 0x73, 0x5f, 0x6c, 0x65, 0x76, 0x65, 0x6c};//es_level
uint8_t ns_aec_param[8] = {0x6e, 0x73, 0x5f, 0x6c, 0x65, 0x76, 0x65, 0x6c};//ns_level
uint8_t micr_number[8]	= {0x6d, 0x69, 0x63, 0x20, 0x6d, 0x6f, 0x64, 0x65};
#endif

uint8_t  effect_sum		 = 0;
uint16_t effect_list[55] = {0x0};
uint32_t effect_addr[55] = {0x0};
uint16_t effect_list_addr[55] = {0x0};

uint8_t  communic_buf[512];
uint32_t communic_buf_w = 0;
uint8_t  cbuf[24];
void GlobalSampeRateSet(void);
void GlobalMclkSet(void);

const uint8_t DrcCommandLen_tab[10]={
      2,//0,//en
      2,//1,//fc
      2,//2,//mode
	  4,//3,//q[0~1]
	  6,//4,//threshold[0~2]
	  6,//5,//ratio[0~2]
	  6,//6,//attack_tc[0~2]
	  6,//7,//release_tc[0~2]
	  2,//8,//pregain1
	  2,//9,//pregain2
};
const uint8_t Drc40CommandLen_tab[11]={
      2,//0,//en
      2,//1,//mode
      2,//2,//CF type
	  2,//3,//q_l
	  2,//3,//q_h
	  4,//3,//fc[2]
	  8,//4,//threshold[4]
	  8,//5,//ratio[4]
	  8,//6,//attack_tc[4]
	  8,//7,//release_tc[4]
	  8,//8,//pregain[4]

};
const char *AudioLibVer =  AUDIO_EFFECT_LIBRARY_VERSION;

const char AudioEffectNameList[][35]=//
{
	#if CFG_NOISE_REDUCTION_MODE_EN
	#if CFG_AUDIO_EFFECT_NS_2MIC_EN
	{"AEC:Mic NS 2 MIC             "},
	#endif
	#endif

	#if !CFG_NOISE_REDUCTION_MODE_EN
	#if CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN
	{"Music:Music Noise Suppressor "},
	#endif
	#endif

	#if CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN
	{"Mic:Mic Noise Suppressor     "},
	#endif

	#if CFG_AUDIO_EFFECT_COMPANDER_EN
	{"Mic:Mic Compander      "},
	#endif
    #if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN
    {"Mic:Mic BlueNs             "},
    #endif

	#if !CFG_NOISE_REDUCTION_MODE_EN
    #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN
	{"Mic:Mic Freq Shifter       "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN
	{"Mic:Mic Howling Dector     "},
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
	//{"Mic:Mic Howling Dector Fine"},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN
	{"Mic:Mic Pitch Shifter      "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN
	{"Mic:Mic Auto Tune          "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN
	{"Mic:Mic Voice Changer      "},
	#endif
	
    #if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN
	{"Mic:Mic Voice Changer Pro  "},
    #endif

	#if CFG_AUDIO_EFFECT_MIC_ECHO_EN
	{"Mic:Mic Echo               "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_EN
	{"Mic:Mic Reverb             "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN
	{"Mic:Mic Plate Reverb       "},
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN
	{"Mic:Mic Pro Reverb         "},
	#endif
	
    #if CFG_AUDIO_EFFECT_MIC_SILENCE_DECTOR_EN
	{"Mic:Mic Silence Dector     "},
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN
	{"Music:Music Pitch Shifter Pro"},
	#endif
	
    #if CFG_AUDIO_EFFECT_VOCAL_CUT_EN
	{"Music:Music Voice Cut        "},
    #endif

	#if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN
	{"Music:Music Voice Remove     "},
    #endif

	#if CFG_AUDIO_EFFECT_CHORUS_EN
	{"Guitar:Guitar Chorus          "},
    #endif

	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
    {"Guitar:Guitar Auto Wah        "},
    #endif

    #if CFG_AUDIO_EFFECT_PINGPONG_EN
    {"Guitar:Guitar PingPong        "},
    #endif
	
    #if CFG_AUDIO_EFFECT_MUSIC_3D_EN
	{"Music:Music 3D               "},
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
	{"Music:Music Virtual Bass     "},
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN
	{"Music:Music Virtual Bass Clas"},
    #endif

    #if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
    {"Music:Music Stereo Windener  "},
    #endif
	
	#if CFG_AUDIO_EFFECT_MUSIC_DELAY_EN
	{"Music:Music Delay            "},
    #endif   

	#if CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN
	{"Music:Music Exciter          "},
    #endif   

	#if CFG_AUDIO_EFFECT_PHASE_EN
	{"Music:Music Phase            "},
    #endif   
	
	#if CFG_AUDIO_EFFECT_MUSIC_DRC_EN
	{"Music:Music Drc              "},
	#endif	
    #if CFG_AUDIO_EFFECT_MIC_DRC_EN
	{"Mic:Mic Drc                "},
    #endif	
	#if CFG_AUDIO_EFFECT_REC_DRC_EN
	{"Rec:Rec Drc                "},
    #endif
	
    #if CFG_AUDIO_EFFECT_MUSIC_EQ_EN
	{"Music:Music Out Eq           "},
    #endif	
	#if CFG_AUDIO_EFFECT_MIC_PRE_EQ_EN
	{"Mic:Mic Pre Eq             "},
    #endif	
	#if CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN
	{"Mic:Mic Bypass Eq          "},
    #endif	
	#if CFG_AUDIO_EFFECT_MIC_ECHO_EQ_EN
	{"Mic:Mic Echo Eq            "},
    #endif	
	#if CFG_AUDIO_EFFECT_MIC_REVERB_EQ_EN
	{"Mic:Mic Reverb Eq          "},
    #endif	
	#if CFG_AUDIO_EFFECT_MIC_OUT_EQ_EN
	{"Mic:Mic Out Eq             "},
    #endif	
    #if CFG_AUDIO_EFFECT_REC_EQ_EN
	{"Rec:Rec Out EQ             "},
    #endif
	
    #if CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN
	{"Music:Music Out Gain         "},
    #endif
	#if CFG_AUDIO_EFFECT_MIC_BYPASS_GAIN_CONTROL_EN
	{"Mic:Mic Bypass Gain        "},
    #endif
	#if CFG_AUDIO_EFFECT_MIC_ECHO_GAIN_CONTROL_EN
	{"Mic:Mic Echo Gain          "},
    #endif
	#if CFG_AUDIO_EFFECT_MIC_REVERB_GAIN_CONTROL_EN
	{"Mic:Mic Reverb Gain        "},
    #endif
	#if CFG_AUDIO_EFFECT_MIC_OUT_GAIN_CONTROL_EN
	{"Mic:Mic Out Gain           "},
    #endif
	#if CFG_AUDIO_EFFECT_REC_BYPASS_GAIN_CONTROL_EN
	{"Rec:Rec Bypass Gain        "},
    #endif
	#if CFG_AUDIO_EFFECT_REC_EFFECT_GAIN_CONTROL_EN
	{"Rec:Rec Effect Gain        "},
    #endif
	#if CFG_AUDIO_EFFECT_REC_AUX_GAIN_CONTROL_EN
	{"Rec:Rec Music Gain         "},
    #endif
	#if CFG_AUDIO_EFFECT_REC_REMIND_GAIN_CONTROL_EN
	{"Rec:Rec Effect Remind Gain "},
    #endif 	
	#if CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN
	{"Rec:Rec Out Gain           "},
    #endif
	#if CFG_AUDIO_EFFECT_REMIND_KEY_GAIN_CONTROL_EN
	{"Other:Key Remind Gain        "},
    #endif
	#if CFG_AUDIO_EFFECT_REMIND_EFFECT_GAIN_CONTROL_EN
	{"Other:Effect Remind Gain     "},
    #endif 
	#if CFG_AUDIO_EFFECT_I2S0_IN_GAIN_CONTROL_EN
	{"Other:I2s0 In Gain           "},
    #endif
	#if CFG_AUDIO_EFFECT_I2S1_IN_GAIN_CONTROL_EN
	{"Other:I2s1 In Gain           "},
    #endif
	#if CFG_AUDIO_EFFECT_USB_IN_GAIN_CONTROL_EN
	{"Other:Usb In Gain            "},
    #endif
	#if CFG_AUDIO_EFFECT_SPDIF_IN_GAIN_CONTROL_EN
	{"Other:Spdif In Gain          "},
	#endif
    #endif

	#if CFG_NOISE_REDUCTION_MODE_EN
	#if CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN
	{"Rec:Usb Rec Gain             "},
    #endif
	#endif
};

const uint16_t HPCList[3]={
	0xffe, //  48k��������??0Hz��˥??1.5db??
	0xFFC, //  48k��������??0Hz��˥??1.5db??
	0xFFD, //  32k��������??0Hz��˥??1.5db??
	
};

const uint32_t SupportSampleRateList[13]={
	8000,
    11025,
    12000, 
    16000, 
    22050, 
    24000, 
    32000, 
    44100, 
    48000,
//////i2s//////////////////
    88200,
    96000,
    176400,
    192000,
};

void Communication_Effect_Init(void)
{
	uint32_t i;
	uint8_t eff_addr;

	eff_addr = 0x81;

	communic_buf_w = 0;
	memset(communic_buf, 0, sizeof(communic_buf));

	effect_sum = 0;

	#if CFG_NOISE_REDUCTION_MODE_EN
	#if CFG_AUDIO_EFFECT_NS_2MIC_EN
	effect_list[effect_sum] = EFF_NS_2MIC;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.ns_2mic_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif
	#endif

	#if !CFG_NOISE_REDUCTION_MODE_EN
	#if CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN
	effect_list[effect_sum] = 5;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_expander_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif
	#endif

	#if CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN
	effect_list[effect_sum] = 5;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.mic_expander_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_COMPANDER_EN
	effect_list[effect_sum] = 41;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.mic_compander_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

    #if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN
    effect_list[effect_sum] = 32;
    effect_addr[effect_sum] = (uint32_t)&gCtrlVars.mic_blue_ns_unit;
    effect_list_addr[effect_sum] = eff_addr++;
    effect_sum ++;
    #endif


	#if !CFG_NOISE_REDUCTION_MODE_EN
    #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN
	effect_list[effect_sum] = 6;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.freq_shifter_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN
	effect_list[effect_sum] = 7;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.howling_dector_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
	//effect_list[effect_sum] = 7;
	//effect_addr[effect_sum] = (uint32_t)&gCtrlVars.howling_dector_fine_unit;
	//effect_list_addr[effect_sum] = eff_addr++;
	//effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN
	effect_list[effect_sum] = 9;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.pitch_shifter_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif	

	#if CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN
	effect_list[effect_sum] = 0;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.auto_tune_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN
	effect_list[effect_sum] = 14;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.voice_changer_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN
	effect_list[effect_sum] = 19;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.voice_changer_pro_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_ECHO_EN
	effect_list[effect_sum] = 3;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.echo_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_EN
	effect_list[effect_sum] = 10;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.reverb_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN
	effect_list[effect_sum] = 17;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.plate_reverb_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN
	effect_list[effect_sum] = 18;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.reverb_pro_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif
	
    #if CFG_AUDIO_EFFECT_MIC_SILENCE_DECTOR_EN
	effect_list[effect_sum] = 11;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.MicAudioSdct_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN
	effect_list[effect_sum] = 22;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.pitch_shifter_pro_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
	#endif
	
    #if CFG_AUDIO_EFFECT_VOCAL_CUT_EN
	effect_list[effect_sum] = 16;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.vocal_cut_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN
	effect_list[effect_sum] = 21;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.vocal_remove_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_CHORUS_EN
	effect_list[effect_sum] = 26;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.chorus_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
	effect_list[effect_sum] = 27;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.auto_wah_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum++;
    #endif
	
    #if CFG_AUDIO_EFFECT_PINGPONG_EN
	effect_list[effect_sum] = 29;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.ping_pong_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum++;
    #endif
	
	#if CFG_AUDIO_EFFECT_MUSIC_3D_EN
	effect_list[effect_sum] = 12;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_threed_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif
	
    #if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
	effect_list[effect_sum] = 13;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_vb_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
	effect_list[effect_sum] = 23;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_vb_classic_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif

	#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
    effect_list[effect_sum] = 28;
    effect_addr[effect_sum] = (uint32_t)&gCtrlVars.stereo_winden_unit;
    effect_list_addr[effect_sum] = eff_addr++;
    effect_sum++;
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_DELAY_EN
	effect_list[effect_sum] = 24;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_delay_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif    

	#if CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN
	effect_list[effect_sum] = 25;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_exciter_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif    

	#if CFG_AUDIO_EFFECT_PHASE_EN
	effect_list[effect_sum] = 20;
	effect_addr[effect_sum] = (uint32_t)&gCtrlVars.phase_control_unit;
	effect_list_addr[effect_sum] = eff_addr++;
	effect_sum ++;
    #endif    
	
	for(i = 0; i < sizeof(drc_unit_aggregate)/sizeof(drc_unit_aggregate[0]); i++)
	{
		if(DRC_DEFAULT_TABLE[0][i] == 1)
		{
			effect_list[effect_sum] = 2;
			effect_addr[effect_sum] = (uint32_t)drc_unit_aggregate[i];
			effect_list_addr[effect_sum] = eff_addr++;
			effect_sum ++;
		}
	}

	for(i = 0; i < sizeof(eq_unit_aggregate)/sizeof(eq_unit_aggregate[0]); i++)
	{
		if(EQ_DEFAULT_TABLE[0][i] == 1)
		{
			effect_list[effect_sum] = 4;
			effect_addr[effect_sum] = (uint32_t)eq_unit_aggregate[i];
			effect_list_addr[effect_sum] = eff_addr++;
			effect_sum ++;
		}
	}


	for(i = 0; i < sizeof(gain_unit_aggregate)/sizeof(gain_unit_aggregate[0]); i++)
	{
		if(GAIN_CONTROL_TABLE[0][i] == 1)
		{
			effect_list[effect_sum] = 15;
			effect_addr[effect_sum] = (uint32_t)gain_unit_aggregate[i];
			effect_list_addr[effect_sum] = eff_addr++;
			effect_sum ++;
		}
	}
	#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
	//effect_list[effect_sum] = 37;
	//effect_addr[effect_sum] = (uint32_t)&gCtrlVars.music_eq_drc_unit;
	//effect_list_addr[effect_sum] = eff_addr++;
	//effect_sum++;
	#endif

	#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
	//effect_list[effect_sum] = 37;
	//effect_addr[effect_sum] = (uint32_t)&gCtrlVars.rec_eq_drc_unit;
	//effect_list_addr[effect_sum] = eff_addr++;
	//effect_sum++;
	#endif
	#endif

	#if CFG_NOISE_REDUCTION_MODE_EN
	if(GAIN_CONTROL_TABLE[0][0] == 1)
	{
		effect_list[effect_sum] = 15;
		effect_addr[effect_sum] = (uint32_t)gain_unit_aggregate[0];
		effect_list_addr[effect_sum] = eff_addr++;
		effect_sum ++;
	}
	#endif
}


void Communication_Effect_Send(uint8_t *buf, uint32_t len)
{
#if CFG_COMMUNICATION_BY_UART
	//UART1_DMA_BlockSend(buf, len);

	DMA_CircularDataPut(PERIPHERAL_ID_UART1_TX, buf, len);
#endif

#if CFG_COMMUNICATION_BY_USB
	memcpy(hid_tx_buf, buf, 256);
#endif

}

void GetAudioLibVer(uint8_t *Buf)
{
	const char *ver;
	uint8_t count;
	ver = AudioLibVer;
	//------------------------------------//
	count = 0;
	while(*ver != '\0')
	{
	  if(*ver == '.')
	  {
		  count++;
		  ver++;
		  continue;
	  }
	  Buf[count] *= 10;
	  Buf[count] += (*ver-0x30);
	  ver++;
	}
}

void Communication_Effect_0x00(void)
{
    memset(tx_buf, 0, sizeof(tx_buf));
	tx_buf[0]  = 0xa5;
	tx_buf[1]  = 0x5a;
	tx_buf[2]  = 0x00;//��ȡͨѶ�̼��汾����Ч�汾���̼�����
	tx_buf[3]  = 0x07;
	tx_buf[4]  = 0x20;//�̼�����  (00~1f DU)  (20~3f SDK) (40~FF ����)
///////////////////////////////////////////////
	tx_buf[5]  = CFG_SDK_MAJOR_VERSION;//�̼��汾??V1
	tx_buf[6]  = CFG_SDK_MINOR_VERSION;//�̼��汾??V11
	tx_buf[7]  = CFG_SDK_PATCH_VERSION;//�̼��汾??V0
////////////////////////////////
	GetAudioLibVer(&tx_buf[8]);
	tx_buf[11] = 0x16;
	Communication_Effect_Send(tx_buf, 12);
}

void Comm_Effect_0x01(uint8_t *buf)
{
	uint16_t TmpData;
		switch(buf[0])
		{
			case 0:////system mode {buf[1] =0 standby mode} {buf[1] =1 sleep mode} value= enum
			    memcpy(&TmpData, &buf[1], 2);
    		    TmpData = TmpData > 1? 1 : TmpData;
    		    gCtrlVars.sys_mode =  TmpData;
				break;

			case 1:////system reset {buf[1] =0 standby mode} {buf[1] =1 reset mode} value= enum
			    memcpy(&TmpData, &buf[1], 2);
    		    TmpData = TmpData > 1? 1 : TmpData;
    		    gCtrlVars.sys_reset =  TmpData;
				break;

    		case 2:////system sample rate enable value= bool
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 1? 1 : TmpData;
				gCtrlVars.sys_sample_rate_en =  TmpData;
    			break;
			case 3:////system sample rate set value= enum
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 8? 8 : TmpData;
				gCtrlVars.sys_sample_rate =  TmpData;
				break;

    		case 4:///System MCLK source enable value= bool
    		    memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 1? 1 : TmpData;
				gCtrlVars.sys_mclk_src_en =  TmpData;
    			break;

    		case 5:///System MCLK source select value= enum
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 4? 4 : TmpData;
				gCtrlVars.mclk_source =  TmpData;
				AudioClkConfig(gCtrlVars.sample_rate, gCtrlVars.pll_clk_source);
    			break;
	 }
}
void Communication_Effect_0x01(uint8_t *buf, uint32_t len)
{
	uint16_t i,k;
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x01;
		tx_buf[3]  = 1+6*2;
		tx_buf[4]  = 0xff;
		
		memcpy(&tx_buf[5],  &gCtrlVars.sys_mode, 2);
		memcpy(&tx_buf[7],  &gCtrlVars.sys_reset, 2);

		memcpy(&tx_buf[9], &gCtrlVars.sys_sample_rate_en, 2);
		memcpy(&tx_buf[11], &gCtrlVars.sys_sample_rate, 2);
		memcpy(&tx_buf[13], &gCtrlVars.sys_mclk_src_en, 2);
		memcpy(&tx_buf[15], &gCtrlVars.mclk_source, 2);

		tx_buf[5 + 6*2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 6*2);
	}
	else
	{
		switch(buf[0])
		{
		    case 0xff:
				buf++;
				for(i = 0; i < 6; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_Effect_0x01(&cbuf[0]);

					buf += 2;
				}
		    	 break;
			default:
				Comm_Effect_0x01(buf);
				break;
		}
	}
}

void Communication_Effect_0x02(void)///systme ram
{
    memset(tx_buf, 0, sizeof(tx_buf));
    gCtrlVars.UsedRamSize = (DynamicStartAddr-0x20000000)/1024;
	
	tx_buf[0]  = 0xa5;
	tx_buf[1]  = 0x5a;
	tx_buf[2]  = 0x02;
	tx_buf[3]  = 1 +  1 + 2*3 ;
	tx_buf[4]  = 0xff;

	memcpy(&tx_buf[5], &gCtrlVars.UsedRamSize, 2);
	memcpy(&tx_buf[7], &gCtrlVars.cpu_mips, 2);

	memcpy(&tx_buf[9], &gCtrlVars.AutoRefresh, 1);
	if(gCtrlVars.AutoRefresh)  gCtrlVars.AutoRefresh--;

	memcpy(&tx_buf[10], &gCtrlVars.CpuMaxFreq, 2);


	tx_buf[12] = 0x16;
	Communication_Effect_Send(tx_buf, 13);
}


void Communication_Effect_0xfc(buf, len)//user define tag
{
	uint8_t slen,ret;
	memset(tx_buf, 0, sizeof(tx_buf));
	tx_buf[0]  = 0xa5;
	tx_buf[1]  = 0x5a;
	tx_buf[2]  = 0xfc;//control
	tx_buf[3]  = 7;//len=data_size+index
	tx_buf[4]  = 0xff;///index

	
{
		uint8_t u_fw_len = sizeof(USER_BT_VER) - 1;
		uint8_t i = 0;
		for (i = 0; i < u_fw_len; i ++){
			tx_buf[5 + i] = USER_BT_VER[i];
		}

		tx_buf[3]   =1 + u_fw_len;
		tx_buf[5 + u_fw_len] = 0x16; 

		Communication_Effect_Send(tx_buf, u_fw_len + 6);
		
	}	
}

void Comm_PGA0_0x03(uint8_t * buf)
{
	uint16_t TmpData;

	switch(buf[0])///ADC0 PGA
	{
		case 0:///line1 Left en?
			Line_Enable(INPUT_LINEIN1_LEFT,buf[1]);
			{
				AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel);
			}
			break;
	
		case 1://line1 Right en?
			Line_Enable(INPUT_LINEIN1_RIGHT,buf[1]);
			{
				AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel);
			}
			break;
			
		case 2:///line2 Left en?
			if(gCtrlVars.line2_adc_l_channel==0)
			{
				Line_Enable(INPUT_LINEIN2_LEFT,buf[1]);
				{
					AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel);
				}
			}
			break;
	
		case 3://line2 Right en?
			if(gCtrlVars.line2_adc_r_channel==0)
			{
				Line_Enable(INPUT_LINEIN2_RIGHT,buf[1]);
				{
					AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel);
				}
			}
			break;
			
		case 4:///mic4 en?
			Mic_Enable(INPUT_MIC4,buf[1]);
			//if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC4)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{			
				AudioADC_PGASel(ADC0_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel);
			}
			break;
	
		case 5:////mic3 en ?
			Mic_Enable(INPUT_MIC3,buf[1]);
			//if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC3)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{				
				AudioADC_PGASel(ADC0_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel);
			}
			break;
			
		case 6:///line1 Left gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line1_l_gain =TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN1_LEFT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{
				if( gCtrlVars.line_channel & BIT(INPUT_LINEIN1_LEFT) )
				{
					gCtrlVars.pga0_l_gain =   63 - gCtrlVars.line1_l_gain;
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
				}
			}
			break;
	
		case 7://////line1 Right gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line1_r_gain =TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN1_RIGHT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{			
				if( gCtrlVars.line_channel & BIT(INPUT_LINEIN1_RIGHT) )
				{	          
					gCtrlVars.pga0_r_gain =  63 - gCtrlVars.line1_r_gain;
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
				}
			}
			break;
			
		case 8:///line2 Left gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line2_0_l_gain =TmpData;
			if(gCtrlVars.line2_adc_l_channel==0)
			{
				#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
				if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN2_LEFT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
				#endif
				{	
					if( gCtrlVars.line_channel & BIT(INPUT_LINEIN2_LEFT))
					{	
						gCtrlVars.pga0_l_gain = 63 - gCtrlVars.line2_0_l_gain;
						AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
					}
				}
			}		
			break;
	
		case 9:///line2 Right gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line2_0_r_gain = TmpData;
			if(gCtrlVars.line2_adc_r_channel==0)
			{
				#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
				if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN2_RIGHT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
				#endif
				{	
					if( gCtrlVars.line_channel & BIT(INPUT_LINEIN2_RIGHT))
					{
						gCtrlVars.pga0_r_gain = 63 - gCtrlVars.line2_0_r_gain;
						AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
					}
				}
			}
			break;
		case 10://mic4 gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.mic4_l_gain =TmpData;
			if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC4)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC4))
				{	         
					gCtrlVars.pga0_l_gain =   63 - gCtrlVars.mic4_l_gain;
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
				}
			}
			break;
	
		case 11://mic4 gain boost
			buf[1] = buf[1] > 4? 4 : buf[1];
			gCtrlVars.mic4_l_boost =  buf[1];
			if( buf[1] == 0)	  buf[1] =	4;
			else if( buf[1] == 4) buf[1] =	3;
			else				  buf[1] -= 1;
			if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC4)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC4))
				{
					gCtrlVars.pga0_l_boost = buf[1]; 
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_l_channel, (uint16_t)gCtrlVars.pga0_l_gain, gCtrlVars.pga0_l_boost);
				}
			}
			break;
		case 12://mic3 gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.mic3_r_gain =  TmpData;
			if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC3)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC3))
				{			
					gCtrlVars.pga0_r_gain = 63 - gCtrlVars.mic3_r_gain; 
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
				}
			}
			break;
	
		case 13:///mic3 gain boost
			buf[1] = buf[1] > 4? 4 : buf[1];
			gCtrlVars.mic3_r_boost =  buf[1];
			if( buf[1] == 0)	  buf[1] =	4;
			else if( buf[1] == 4) buf[1] =	3;
			else				  buf[1] -= 1;
			if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC3)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC3))
				{				
					gCtrlVars.pga0_r_boost = buf[1]; 
					AudioADC_PGAGainSet(ADC0_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga0_r_channel, (uint16_t)gCtrlVars.pga0_r_gain, gCtrlVars.pga0_r_boost);
				}
			}
			break;
		case 14://pga0 zero cross
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			gCtrlVars.pga0_zero_cross = TmpData;
			if(gCtrlVars.pga0_zero_cross==0)
			{
				AudioADC_PGAZeroCrossEnable(ADC0_MODULE, 0, 0);
			}
			else if(gCtrlVars.pga0_zero_cross==1)
			{
				AudioADC_PGAZeroCrossEnable(ADC0_MODULE, 1, 0);
			}		
			else if(gCtrlVars.pga0_zero_cross==2)
			{
				AudioADC_PGAZeroCrossEnable(ADC0_MODULE, 0, 1);
			}
			else if(gCtrlVars.pga0_zero_cross==3)
			{
				AudioADC_PGAZeroCrossEnable(ADC0_MODULE, 1, 1);
			}				
			break;	
	   case 15:///PGA0 different mode set 0=L,R, 1=L1+R1,2=L2+R2
		    memcpy(&TmpData, &buf[1], 2);
		    TmpData = TmpData > 2? 2 : TmpData;
		    gCtrlVars.pga0_diff_mode = TmpData;
            if(!gCtrlVars.pga0_diff_en)
        	{
        		gCtrlVars.pga0_diff_mode = 0;
        	}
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
			if(gCtrlVars.pga0_diff_mode == 3)///l+r diff input
		    {
		    	AudioADC_PGAMode(0, 0);
		    }
		    break;
	   case 16:///PGA0 different left gain
		    memcpy(&TmpData, &buf[1], 2);
		    TmpData = TmpData > 3? 3 : TmpData;
		    gCtrlVars.pga0_diff_l_gain = TmpData;
		    AudioADC_PGADiffGainSel(gCtrlVars.pga0_diff_l_gain, gCtrlVars.pga0_diff_r_gain);
		    break;
	   case 17:///PGA0 different right gain  0db,6db,10db,15db
		    memcpy(&TmpData, &buf[1], 2);
		    TmpData = TmpData > 3? 3 : TmpData;
			gCtrlVars.pga0_diff_r_gain = TmpData;
		    AudioADC_PGADiffGainSel(gCtrlVars.pga0_diff_l_gain, gCtrlVars.pga0_diff_r_gain);
		    break;
		default:
			break;
	}
}
//-----------------------------------//
void Communication_Effect_0x03(uint8_t *buf, uint32_t len)////ADC0 PGA
{
	uint16_t TmpData;
	uint16_t i,k;
	

	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x03;//cmd
		tx_buf[3]  = 1+18*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;///all paramgs

		if(gCtrlVars.line_channel & BIT(INPUT_LINEIN1_LEFT))
		{
			tx_buf[5]  = 0x01;
		}

		if(gCtrlVars.line_channel & BIT(INPUT_LINEIN1_RIGHT))
		{
			tx_buf[7]  = 0x01;
		}	

		if(gCtrlVars.line2_adc_l_channel == 0)
		{
			if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_LEFT))
			{
				tx_buf[9]  = 0x01;
			}
		}
		
		if(gCtrlVars.line2_adc_r_channel == 0)
		{		
			if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_RIGHT))
			{
				tx_buf[11]  = 0x01;
			}
		}

		if(gCtrlVars.mic_channel & BIT(INPUT_MIC4))
		{
			tx_buf[13]  = 0x01;
		}

		if(gCtrlVars.mic_channel & BIT(INPUT_MIC3))
		{
			tx_buf[15]  = 0x01;
		}

		TmpData =  gCtrlVars.line1_l_gain;////Line1 left gain
		memcpy(&tx_buf[17], &TmpData, 2);

		TmpData =  gCtrlVars.line1_r_gain;////Line1 right gain
		memcpy(&tx_buf[19], &TmpData, 2);

		///line2=pga0
		TmpData = gCtrlVars.line2_0_l_gain;////Line2 left gain
		memcpy(&tx_buf[21], &TmpData, 2);

		TmpData = gCtrlVars.line2_0_r_gain;////Line2 right gain
		memcpy(&tx_buf[23], &TmpData, 2);

		TmpData = gCtrlVars.mic4_l_gain;////mic4 gain
		memcpy(&tx_buf[25], &TmpData, 2);

		tx_buf[27] = gCtrlVars.mic4_l_boost;////mic4 boost gain

		TmpData =  gCtrlVars.mic3_r_gain;////mic3 gain
		memcpy(&tx_buf[29], &TmpData, 2);

		tx_buf[31] = gCtrlVars.mic3_r_boost;////mic3 boost gain

		TmpData = gCtrlVars.pga0_zero_cross;////adc0 zero cross gain
		memcpy(&tx_buf[33], &TmpData, 2);

		TmpData = gCtrlVars.pga0_diff_mode;////pga0 different mode set
		memcpy(&tx_buf[35], &TmpData, 2);

		TmpData = gCtrlVars.pga0_diff_l_gain;////pga0 different gain l
		memcpy(&tx_buf[37], &TmpData, 2);

		TmpData = gCtrlVars.pga0_diff_r_gain;////pga0 different gain r
		memcpy(&tx_buf[39], &TmpData, 2);

		tx_buf[5 + 18*2]  = 0x16;

		Communication_Effect_Send(tx_buf, 6 + 18*2);
	}
	else
	{
		switch(buf[0])///ADC0 PGA
		{
			case 0xff:

				buf++;

				for(i = 0; i < 18; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_PGA0_0x03(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_PGA0_0x03(buf);
				break;
		}
	}
}

void Comm_ADC0_0x04(uint8_t * buf)
{
	uint16_t TmpData;
	bool leftEn,rightEn;
	leftEn  = FALSE;
	rightEn = FALSE;
	
	switch(buf[0])///adc0 digital set
	{
		case 0://ADC0 en?
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			gCtrlVars.adc0_dig_channel_en = TmpData;
		
			if(gCtrlVars.adc0_dig_channel_en == 0) 
			{
				AudioADC_LREnable(ADC0_MODULE, 0, 0);
			}
			else if(gCtrlVars.adc0_dig_channel_en == 1) 
			{
				AudioADC_LREnable(ADC0_MODULE, 1, 0);
			}
			else if(gCtrlVars.adc0_dig_channel_en == 2) 
			{
				AudioADC_LREnable(ADC0_MODULE, 0, 1);
			}
			else if(gCtrlVars.adc0_dig_channel_en == 3) 
			{
				AudioADC_LREnable(ADC0_MODULE, 1, 1);
			}
			break;
		
		case 1:///ADC0 mute? 
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			
			if(TmpData == 0) 
			{
				gCtrlVars.adc0_dig_l_mute = 0;
				gCtrlVars.adc0_dig_r_mute = 0;			 
			}
			else if(TmpData == 1) 
			{
				gCtrlVars.adc0_dig_l_mute = 1;
			}
			else if(TmpData == 2) 
			{
				gCtrlVars.adc0_dig_r_mute = 2;
			}
			else if(TmpData == 3) 
			{
				gCtrlVars.adc0_dig_l_mute = 1;
				gCtrlVars.adc0_dig_r_mute = 2;
			}
			gCtrlVars.adc0_dig_mute = gCtrlVars.adc0_dig_l_mute + gCtrlVars.adc0_dig_r_mute;

			if(gCtrlVars.adc0_dig_l_mute) leftEn =TRUE;
			if(gCtrlVars.adc0_dig_r_mute) rightEn =TRUE;
			AudioADC_DigitalMute(ADC0_MODULE, leftEn, rightEn);
			break;
	
		case 2://adc0 dig vol left
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.adc0_dig_l_vol = TmpData;
			AudioADC_VolSetChannel(ADC0_MODULE, CHANNEL_LEFT,(uint16_t)gCtrlVars.adc0_dig_l_vol);
			break;
	
		case 3://adc0 dig vol right
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.adc0_dig_r_vol = TmpData;
			AudioADC_VolSetChannel(ADC0_MODULE, CHANNEL_RIGHT, (uint16_t)gCtrlVars.adc0_dig_r_vol);
			break;
	
		case 4://adc0 sample rate
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.adc0_sample_rate = TmpData;
			GlobalSampeRateSet();
			AudioADC_SampleRateSet(ADC0_MODULE, SupportSampleRateList[gCtrlVars.adc0_sample_rate]);
			break;	
			
		case 5://adc0 LR swap
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 0) gCtrlVars.adc0_lr_swap = 1;
			else			gCtrlVars.adc0_lr_swap = 0;
			if( gCtrlVars.adc0_lr_swap)
			{
				AudioADC_ChannelSwap(ADC0_MODULE, 1);
			}
			else
			{
				AudioADC_ChannelSwap(ADC0_MODULE, 0);
			}
			break;	
	
		 case 6://adc0 hight pass
			memcpy(&gCtrlVars.adc0_dc_blocker, &buf[1], 2);	
			if(gCtrlVars.adc0_dc_blocker > 2 )
			{
				gCtrlVars.adc0_dc_blocker = 2;  
			}
			if(gCtrlVars.pga0_att)
			{
				AudioADC_HighPassFilterConfig(ADC0_MODULE, HPCList[gCtrlVars.adc0_dc_blocker]);
			}
			break;	
			
		case 7://adc0 fade time
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 255) TmpData = 0;///default dis
			gCtrlVars.adc0_fade_time = (uint8_t)TmpData;
			if(gCtrlVars.adc0_fade_time==0)
			{
				AudioADC_FadeDisable(ADC0_MODULE);
			}
			else
			{
				AudioADC_FadeEnable(ADC0_MODULE);
				AudioADC_FadeTimeSet(ADC0_MODULE, gCtrlVars.adc0_fade_time);
			}
			break;
		case 8://adc0 mclk src
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.adc0_mclk_src = TmpData;
			GlobalMclkSet();
			//-----------------------------------------//
			if(gCtrlVars.pga0_att)
			{
				Clock_AudioMclkSel(AUDIO_ADC0, (MCLK_CLK_SEL)gCtrlVars.adc0_mclk_src);
			}
		   break;
		case 9://hpc0 en
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.adc0_dc_blocker_en = TmpData;
			//-----------------------------------------//
			if(gCtrlVars.pga0_att)
			{
				if(gCtrlVars.adc0_dc_blocker_en)
				{
					AudioADC_HighPassFilterSet(ADC0_MODULE, TRUE);
				}
				else
				{
					AudioADC_HighPassFilterSet(ADC0_MODULE, FALSE);
				}
			}
			break;			
		 default:
		   break;
		}

}
void Communication_Effect_0x04(uint8_t *buf, uint32_t len)////ADC0 DIGITAL
{

	uint16_t i,k;

	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x04;
		tx_buf[3]  = 1+10*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;

		memcpy(&tx_buf[5], &gCtrlVars.adc0_dig_channel_en, 2);
		
		memcpy(&tx_buf[7], &gCtrlVars.adc0_dig_mute, 2);
		
		memcpy(&tx_buf[9], &gCtrlVars.adc0_dig_l_vol, 2);
		
		memcpy(&tx_buf[11], &gCtrlVars.adc0_dig_r_vol, 2);
		
		memcpy(&tx_buf[13], &gCtrlVars.adc0_sample_rate, 2);
		
		tx_buf[15]  = gCtrlVars.adc0_lr_swap;

		memcpy(&tx_buf[17], &gCtrlVars.adc0_dc_blocker, 2);
		
		tx_buf[19]  = gCtrlVars.adc0_fade_time;
		
		memcpy(&tx_buf[21], &gCtrlVars.adc0_mclk_src, 2);

		memcpy(&tx_buf[23], &gCtrlVars.adc0_dc_blocker_en, 2);////adc0 hpc en

		tx_buf[25] = 0x16;
		Communication_Effect_Send(tx_buf, 26);///25+3*4+1
	}
	else
	{
		switch(buf[0])///ADC0 PGA
		{
			case 0xff:

				buf++;

				for(i = 0; i < 10; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_ADC0_0x04(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_ADC0_0x04(buf);
				break;
		}
	}
}

void Comm_AGC0_0x05(uint8_t * buf)
{
	uint16_t TmpData;
	switch(buf[0])//ADC0 AGC
	{
		case 0://AGC {buf[1]=0 dis} {buf[1]=1 left en} {buf[1]=2 right en} {buf[1]=3 left+right en}
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			gCtrlVars.agc0_mode = TmpData;
			if(gCtrlVars.agc0_mode == 0)
			{
				AudioADC_AGCChannelSel(ADC0_MODULE,0,0);
			}
			if(gCtrlVars.agc0_mode == 1)
			{
				AudioADC_AGCChannelSel(ADC0_MODULE,1,0);
			}
			if(gCtrlVars.agc0_mode == 2)
			{
				AudioADC_AGCChannelSel(ADC0_MODULE,0,1);
			}
			if(gCtrlVars.agc0_mode == 3)
			{
				AudioADC_AGCChannelSel(ADC0_MODULE,1,1);
			}
			break;
			
		case 1://MAX level 
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc0_max_level = TmpData;
			AudioADC_AGCMaxLevel(ADC0_MODULE,(uint8_t)gCtrlVars.agc0_max_level);
			break;
		case 2://target level
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc0_target_level = TmpData;
			AudioADC_AGCTargetLevel(ADC0_MODULE,(uint8_t)gCtrlVars.agc0_target_level);
			break;
		case 3://max gain
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 63) TmpData = 63;
			gCtrlVars.agc0_max_gain = TmpData;
			TmpData = 63 - gCtrlVars.agc0_max_gain;
			AudioADC_AGCMaxGain(ADC0_MODULE,(uint8_t)TmpData);
			break;
		case 4://min gain
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 63) TmpData = 63;
			gCtrlVars.agc0_min_gain = TmpData;
			TmpData = 63 - gCtrlVars.agc0_min_gain;
			AudioADC_AGCMinGain(ADC0_MODULE,(uint8_t)TmpData);
			break;
		case 5://gain offset
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 15) TmpData = 15;
			gCtrlVars.agc0_gainoffset = TmpData;
			AudioADC_AGCGainOffset(ADC0_MODULE,(uint8_t)gCtrlVars.agc0_gainoffset);
			break;
		case 6://fram time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc0_fram_time = TmpData;
			AudioADC_AGCFrameTime(ADC0_MODULE,(uint16_t)gCtrlVars.agc0_fram_time);
			break;
		case 7://hold time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc0_hold_time = TmpData;
			AudioADC_AGCHoldTime(ADC0_MODULE,(uint32_t)gCtrlVars.agc0_hold_time);
			break;
		case 8://attack time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc0_attack_time = TmpData;
			AudioADC_AGCAttackStepTime(ADC0_MODULE,(uint16_t)gCtrlVars.agc0_attack_time);
			break;
		case 9://dacay time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc0_decay_time = TmpData;
			AudioADC_AGCDecayStepTime(ADC0_MODULE,(uint16_t)gCtrlVars.agc0_decay_time);
			break;
		case 10://nosie gain en
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.agc0_noise_gate_en = TmpData;
			AudioADC_AGCNoiseGateEnable(ADC0_MODULE,(bool)gCtrlVars.agc0_noise_gate_en);
			break;
		case 11://nosie thershold
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc0_noise_threshold = TmpData;
			AudioADC_AGCNoiseThreshold(ADC0_MODULE,(uint8_t)gCtrlVars.agc0_noise_threshold);
			break;
		case 12://nosie gate mode
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.agc0_noise_gate_mode = TmpData;	
			AudioADC_AGCNoiseGateMode(ADC0_MODULE,(uint8_t)gCtrlVars.agc0_noise_gate_mode);
			break;
		case 13://nosie gate hold time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc0_noise_time = TmpData;
			AudioADC_AGCNoiseHoldTime(ADC0_MODULE,(uint16_t)gCtrlVars.agc0_noise_time);
			break;
		default:
			break;
	}

}
void Communication_Effect_0x05(uint8_t *buf, uint32_t len)///ADC0 AGC
{
	uint16_t i,k;
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x05;
		tx_buf[3]  = 1 + 14*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
        memcpy(&tx_buf[5], &gCtrlVars.agc0_mode, 2);
		memcpy(&tx_buf[7], &gCtrlVars.agc0_max_level, 2);
		memcpy(&tx_buf[9], &gCtrlVars.agc0_target_level, 2);
		memcpy(&tx_buf[11], &gCtrlVars.agc0_max_gain, 2);
		memcpy(&tx_buf[13], &gCtrlVars.agc0_min_gain, 2);
		memcpy(&tx_buf[15], &gCtrlVars.agc0_gainoffset, 2);
		memcpy(&tx_buf[17], &gCtrlVars.agc0_fram_time, 2);
		memcpy(&tx_buf[19], &gCtrlVars.agc0_hold_time, 2);
		memcpy(&tx_buf[21], &gCtrlVars.agc0_attack_time, 2);
		memcpy(&tx_buf[23], &gCtrlVars.agc0_decay_time, 2);
		memcpy(&tx_buf[25], &gCtrlVars.agc0_noise_gate_en, 2);
		memcpy(&tx_buf[27], &gCtrlVars.agc0_noise_threshold, 2);
		memcpy(&tx_buf[29], &gCtrlVars.agc0_noise_gate_mode, 2);
		memcpy(&tx_buf[31], &gCtrlVars.agc0_noise_time, 2);
	
		tx_buf[33] = 0x16;

		Communication_Effect_Send(tx_buf, 34);
	}
	else
	{
		switch(buf[0])///ADC0 AGC
		{
			case 0xff:

				buf++;

				for(i = 0; i < 14; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_AGC0_0x05(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_AGC0_0x05(buf);
				break;
		}

	}

}
/////
void Comm_PGA1_0x06(uint8_t * buf)
{
	uint16_t TmpData;

	switch(buf[0])//ADC1 PGA
	{
		case 0:///line3 Left en?
			Line_Enable(INPUT_LINEIN3_LEFT,buf[1]);
			{
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
			}
			break;
	
		case 1://line3 Right en?
			Line_Enable(INPUT_LINEIN3_RIGHT,buf[1]);
			{			
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
			}
			break;
			
		case 2:///line2 Left en?
			if(gCtrlVars.line2_adc_l_channel==1)
			{
				Line_Enable(INPUT_LINEIN2_LEFT,buf[1]);
				{			   
					AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
				}
			}
			break;
	
		case 3://line2 Right en?
			if(gCtrlVars.line2_adc_r_channel==1)
			{
				Line_Enable(INPUT_LINEIN2_RIGHT,buf[1]);
				{			   
					AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
				}
			}
			break;
		case 4:///fm Left en?
			Line_Enable(INPUT_FMIN_LEFT,buf[1]);
			{			
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
			}
			break;
	
		case 5://fm Right en?
			Line_Enable(INPUT_FMIN_RIGHT,buf[1]);
			{				
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
			}
			break;	
			
		case 6:///mic2 en?
			Mic_Enable(INPUT_MIC2,buf[1]);
			//if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC2)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_LEFT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel);
			}
			break;
	
		case 7:////mic1 en ?
			Mic_Enable(INPUT_MIC1,buf[1]);
			//if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC1)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{			
				AudioADC_PGASel(ADC1_MODULE, CHANNEL_RIGHT,(AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel);
			}
			break;
			
		case 8:///line3 Left gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line3_l_gain = TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN3_LEFT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{
				if(gCtrlVars.line_channel & BIT(INPUT_LINEIN3_LEFT))
				{
					gCtrlVars.pga1_l_gain = 63 - gCtrlVars.line3_l_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
				}
			}
			break;
	
		case 9://////line3 Right gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line3_r_gain = TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN3_RIGHT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{		
				if( gCtrlVars.line_channel & BIT(INPUT_LINEIN3_RIGHT)) 
				{	
					gCtrlVars.pga1_r_gain = 63 - gCtrlVars.line3_r_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
				}
			}
			break;
			
		case 10:///line2 Left gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line2_1_l_gain = TmpData;
			if(gCtrlVars.line2_adc_l_channel==1)
			{
				#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
				if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN2_LEFT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
				#endif
				{	
					if( gCtrlVars.line_channel & BIT(INPUT_LINEIN2_LEFT))
					{	             
						gCtrlVars.pga1_l_gain = 63 - gCtrlVars.line2_1_l_gain;
						AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
					}
				}
			}			
			break;
	
		case 11:///line2 Right gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.line2_1_r_gain = TmpData;
			if(gCtrlVars.line2_adc_r_channel==1)
			{
				#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
				if( (gCtrlVars.line_hw_channel & BIT(INPUT_LINEIN2_RIGHT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
				#endif
				{	
					if( gCtrlVars.line_channel & BIT(INPUT_LINEIN2_RIGHT))
					{	             
						gCtrlVars.pga1_r_gain = 63 - gCtrlVars.line2_1_r_gain;
						AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
					}
				}
			}
			break;
			
		case 12:///fm Left gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.fm_l_gain = TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_FMIN_LEFT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{	
				if( gCtrlVars.line_channel & BIT(INPUT_FMIN_LEFT))
				{		         
					gCtrlVars.pga1_l_gain = 63 - gCtrlVars.fm_l_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
				}
			}
			break;
	
		case 13://////fm Right gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.fm_r_gain = TmpData;
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_FMIN_RIGHT)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{	
				if(gCtrlVars.line_channel & BIT(INPUT_FMIN_RIGHT))
				{		         
					gCtrlVars.pga1_r_gain = 63 - TmpData;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
				}
			}
			break;
			
		case 14://mic2 gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.mic2_l_gain = TmpData;
            if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC2)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC2))
				{		
					gCtrlVars.pga1_l_gain = 63 - gCtrlVars.mic2_l_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
				}
			}
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_MIC2)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{
				if(gCtrlVars.line_channel & BIT(INPUT_MIC2))
				{
					gCtrlVars.pga1_l_gain = 63 - gCtrlVars.mic2_l_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
				}
			}
			break;
	
		case 15://mic2 gain boost
			buf[1] = buf[1] > 4? 4 : buf[1];
			gCtrlVars.mic2_l_boost = buf[1];
			if( buf[1] == 0)	  buf[1] =	4;
			else if( buf[1] == 4) buf[1] =	3;
			else				  buf[1] -= 1;
			if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC2)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC2))
				{
					gCtrlVars.pga1_l_boost = buf[1]; 
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_LEFT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_l_channel, (uint16_t)gCtrlVars.pga1_l_gain, gCtrlVars.pga1_l_boost);
				}
			}
			break;
			
		case 16://mic1 gain
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 63? 63 : TmpData;
			gCtrlVars.mic1_r_gain = TmpData; 
            if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC1)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC1))
				{			
					gCtrlVars.pga1_r_gain = 63 - gCtrlVars.mic1_r_gain; 
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
				}
			}
			#if !CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN
			if( (gCtrlVars.line_hw_channel & BIT(INPUT_MIC1)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			#endif
			{		
				if( gCtrlVars.line_channel & BIT(INPUT_MIC1)) 
				{	
					gCtrlVars.pga1_r_gain = 63 - gCtrlVars.mic1_r_gain;
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
				}
			}
			break;
	
		case 17:///mic1 gain boost
			buf[1] = buf[1] > 4? 4 : buf[1];
			gCtrlVars.mic1_r_boost = buf[1];
			if( buf[1] == 0)	  buf[1] =	4;
			else if( buf[1] == 4) buf[1] =	3;
			else				  buf[1] -= 1;
            if( (gCtrlVars.mic_hw_channel & BIT(INPUT_MIC1)) != 0 )//////Ӳ���Ѿ�����ͨ���ſ�??
			{	
				if(gCtrlVars.mic_channel & BIT(INPUT_MIC1))
				{			
					gCtrlVars.pga1_r_boost = buf[1]; 
					AudioADC_PGAGainSet(ADC1_MODULE, CHANNEL_RIGHT, (AUDIO_ADC_INPUT)gCtrlVars.pga1_r_channel, (uint16_t)gCtrlVars.pga1_r_gain, gCtrlVars.pga1_r_boost);
				}
			}
			break;
		case 18://pga1 zero cross
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			gCtrlVars.pga1_zero_cross = TmpData;
			if(gCtrlVars.pga1_zero_cross==0)
			{
				AudioADC_PGAZeroCrossEnable(ADC1_MODULE, 0, 0);
			}
			else if(gCtrlVars.pga1_zero_cross==1)
			{
				AudioADC_PGAZeroCrossEnable(ADC1_MODULE, 1, 0);
			}		
			else if(gCtrlVars.pga1_zero_cross==2)
			{
				AudioADC_PGAZeroCrossEnable(ADC1_MODULE, 0, 1);
			}
			else if(gCtrlVars.pga1_zero_cross==3)
			{
				AudioADC_PGAZeroCrossEnable(ADC1_MODULE, 1, 1);
			}
			break;

		default:
			break;
	}
}

void Communication_Effect_0x06(uint8_t *buf, uint32_t len)////ADC1 PGA
{
	uint16_t TmpData;

	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x06;//cmd
		tx_buf[3]  = 1 + 19*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;///all paramgs	

		if(gCtrlVars.line2_adc_l_channel == 1)
		{
			if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_LEFT))
			{
				tx_buf[9]  = 0x01;
			}
		}
		
	   if(gCtrlVars.line2_adc_r_channel == 1)
		{

			if(gCtrlVars.line_channel & BIT(INPUT_LINEIN2_RIGHT))
			{
				tx_buf[11]  = 0x01;
			}
		}

		if(gCtrlVars.line_channel & BIT(INPUT_FMIN_LEFT))
		{
			tx_buf[13]  = 0x01;
		}

		if(gCtrlVars.line_channel & BIT(INPUT_FMIN_RIGHT))
		{
			tx_buf[15]  = 0x01;
		}

		if((gCtrlVars.mic_channel & BIT(INPUT_MIC2)) ||
		   (gCtrlVars.line_channel & BIT(INPUT_MIC2)) ||
		   (gCtrlVars.line_channel & BIT(INPUT_LINEIN3_LEFT)))
		{
			tx_buf[17]  = 0x01;
		}

		if((gCtrlVars.mic_channel & BIT(INPUT_MIC1)) ||
		   (gCtrlVars.line_channel & BIT(INPUT_MIC1)) ||
		   (gCtrlVars.line_channel & BIT(INPUT_LINEIN3_RIGHT)))
		{
			tx_buf[19]  = 0x01;
		}


		TmpData =gCtrlVars.line3_l_gain;////Line3 left gain
		memcpy(&tx_buf[21], &TmpData, 2);
		
		TmpData =gCtrlVars.line3_r_gain;////Line3 right gain
		memcpy(&tx_buf[23], &TmpData, 2);


		TmpData = gCtrlVars.line2_1_l_gain;////Line2 left gain
		memcpy(&tx_buf[25], &TmpData, 2);

		TmpData = gCtrlVars.line2_1_r_gain;////Line2 right gain
		memcpy(&tx_buf[27], &TmpData, 2);

			
		TmpData =gCtrlVars.fm_l_gain;////fm left gain
		memcpy(&tx_buf[29], &TmpData, 2);
		
		TmpData = gCtrlVars.fm_r_gain;////fm right gain
		memcpy(&tx_buf[31], &TmpData, 2);


    	TmpData =gCtrlVars.mic2_l_gain;////mic2 gain
    	memcpy(&tx_buf[33], &TmpData, 2);
    		
        tx_buf[35] = gCtrlVars.mic2_l_boost;////mic2 boost gain
	 		
   		TmpData = gCtrlVars.mic1_r_gain;////mic1 gain
		memcpy(&tx_buf[37], &TmpData, 2);

		tx_buf[39] = gCtrlVars.mic1_r_boost;////mic1 boost gain
		 
        TmpData = gCtrlVars.pga1_zero_cross;////adc1 zero cross gain
		memcpy(&tx_buf[41], &TmpData, 2);
		
		tx_buf[5 + 19*2]  = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 19*2);
	}
	else
	{
		switch(buf[0])///adc1 digital set
		{
			case 0xff:
				buf++;
				for(i = 0; i < 19; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_PGA1_0x06(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_PGA1_0x06(buf);
				break;
		}

	}

}

void Comm_ADC1_0x07(uint8_t * buf)
{
	uint16_t TmpData;
    bool leftEn,rightEn;
	leftEn  = FALSE;
	rightEn = FALSE;	
	switch(buf[0])///adc1 digital set
	{
		case 0://ADC1 en?
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			gCtrlVars.adc1_dig_channel_en = TmpData;
				
			if(gCtrlVars.adc1_dig_channel_en == 0) 
			{
				AudioADC_LREnable(ADC1_MODULE, 0, 0);
			}
			else if(gCtrlVars.adc1_dig_channel_en == 1) 
			{
				AudioADC_LREnable(ADC1_MODULE, 1, 0);
			}
			else if(gCtrlVars.adc1_dig_channel_en == 2) 
			{
				AudioADC_LREnable(ADC1_MODULE, 0, 1);
			}
			else if(gCtrlVars.adc1_dig_channel_en == 3) 
			{
				AudioADC_LREnable(ADC1_MODULE, 1, 1);
			}
			
			break;
		
		case 1:///ADC1 mute?
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 3? 3 : TmpData;
			if(TmpData == 0) 
			{
				gCtrlVars.adc1_dig_l_mute = 0;
				gCtrlVars.adc1_dig_r_mute = 0;
			}
			else if(TmpData == 1) 
			{
				gCtrlVars.adc1_dig_l_mute = 1;
			}
			else if(TmpData == 2) 
			{
				gCtrlVars.adc1_dig_r_mute = 2;
			}
			else if(TmpData == 3) 
			{
				gCtrlVars.adc1_dig_l_mute = 1;
				gCtrlVars.adc1_dig_r_mute = 2;
			}
			gCtrlVars.adc1_dig_mute = gCtrlVars.adc1_dig_l_mute + gCtrlVars.adc1_dig_r_mute;
			if(gCtrlVars.adc1_dig_l_mute)  leftEn =TRUE;
			if(gCtrlVars.adc1_dig_r_mute)  rightEn =TRUE;
			AudioADC_DigitalMute(ADC1_MODULE, leftEn, rightEn);
			break;
	
		case 2://adc1 dig vol left
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.adc1_dig_l_vol = TmpData;
			AudioADC_VolSetChannel(ADC1_MODULE, CHANNEL_LEFT, (uint16_t)gCtrlVars.adc1_dig_l_vol);
			break;
	
		case 3://adc1 dig vol right
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.adc1_dig_r_vol = TmpData;
			AudioADC_VolSetChannel(ADC1_MODULE, CHANNEL_RIGHT, (uint16_t)gCtrlVars.adc1_dig_r_vol);
			break;
	
		case 4://adc1 sample rate
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 8) TmpData = 8;
			gCtrlVars.adc1_sample_rate = TmpData;
			GlobalSampeRateSet();
			AudioADC_SampleRateSet(ADC1_MODULE, SupportSampleRateList[gCtrlVars.adc1_sample_rate]);
			break;	
			
		case 5://adc1 LR swap
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 0) gCtrlVars.adc1_lr_swap = 1;
			else			gCtrlVars.adc1_lr_swap = 0;
			AudioADC_ChannelSwap(ADC1_MODULE, gCtrlVars.adc1_lr_swap);
			break;	
	
		 case 6://adc1 hight pass
			memcpy(&gCtrlVars.adc1_dc_blocker, &buf[1], 2);	
			if(gCtrlVars.pga1_att)
			{
				AudioADC_HighPassFilterConfig(ADC1_MODULE, HPCList[gCtrlVars.adc1_dc_blocker]);
			}
			break;	
			
		case 7://adc1 fade time
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 255) TmpData = 0;///default dis
			gCtrlVars.adc1_fade_time = (uint8_t)TmpData;
			if(gCtrlVars.adc1_fade_time==0)
			{
				AudioADC_FadeDisable(ADC1_MODULE);
			}
			else
			{
				AudioADC_FadeEnable(ADC1_MODULE);
				AudioADC_FadeTimeSet(ADC1_MODULE, gCtrlVars.adc1_fade_time);
			}
			break;
		case 8://adc1 mclk src
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.adc1_mclk_src = TmpData;
			GlobalMclkSet();
			//-----------------------------------------//
			if(gCtrlVars.pga1_att)
			{
				Clock_AudioMclkSel(AUDIO_ADC1, (MCLK_CLK_SEL)gCtrlVars.adc1_mclk_src);
			}
		   break;	
		case 9://hpc1 en
			memcpy(&TmpData, &buf[1], 2);	
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.adc1_dc_blocker_en = TmpData;
			//-----------------------------------------//
			if(gCtrlVars.pga1_att)
			{
				if(gCtrlVars.adc1_dc_blocker_en)
				{
					AudioADC_HighPassFilterSet(ADC1_MODULE, TRUE);
				}
				else
				{
					AudioADC_HighPassFilterSet(ADC1_MODULE, FALSE);
				}
			}
			break;
		default:
			break;
	}

}

void Communication_Effect_0x07(uint8_t *buf, uint32_t len)///ADC1 DIGITAL
{
	uint16_t i,k;
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x07;
		tx_buf[3]  =  1 + 10*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;

		memcpy(&tx_buf[5], &gCtrlVars.adc1_dig_channel_en, 2);
		
		memcpy(&tx_buf[7], &gCtrlVars.adc1_dig_mute, 2);
		
		memcpy(&tx_buf[9], &gCtrlVars.adc1_dig_l_vol, 2);
		
		memcpy(&tx_buf[11], &gCtrlVars.adc1_dig_r_vol, 2);
		
		memcpy(&tx_buf[13], &gCtrlVars.adc1_sample_rate, 2);
		
		tx_buf[15]  = gCtrlVars.adc1_lr_swap;

		memcpy(&tx_buf[17], &gCtrlVars.adc1_dc_blocker, 2);
		
		tx_buf[19]  = gCtrlVars.adc1_fade_time;
		
		memcpy(&tx_buf[21], &gCtrlVars.adc1_mclk_src, 2);

		memcpy(&tx_buf[23], &gCtrlVars.adc1_dc_blocker_en, 2);////adc1 hpc en

		tx_buf[25]  = 0x16;
		Communication_Effect_Send(tx_buf, 26);///25+3*4+1
	}
	else
	{
		switch(buf[0])///adc1 digital set
		{
			case 0xff:
				buf++;
				for(i = 0; i < 10; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_ADC1_0x07(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_ADC1_0x07(buf);
				break;
		}
	}
}

void Comm_AGC1_0x08(uint8_t * buf)
{
	uint16_t TmpData;
	switch(buf[0])//ADC1 AGC
	{
		case 0://AGC {buf[1]=0 dis} {buf[1]=1 left en} {buf[1]=2 right en} {buf[1]=3 left+right en}
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			gCtrlVars.agc1_mode = TmpData;
			if(gCtrlVars.agc1_mode == 0)
			{
				AudioADC_AGCChannelSel(ADC1_MODULE,0,0);
			}
			if(gCtrlVars.agc1_mode == 1)
			{
				AudioADC_AGCChannelSel(ADC1_MODULE,1,0);
			}
			if(gCtrlVars.agc1_mode == 2)
			{
				AudioADC_AGCChannelSel(ADC1_MODULE,0,1);
			}
			if(gCtrlVars.agc1_mode == 3)
			{
				AudioADC_AGCChannelSel(ADC1_MODULE,1,1);
			}
			break;
			
		case 1://MAX level 
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc1_max_level = TmpData;
			AudioADC_AGCMaxLevel(ADC1_MODULE,(uint8_t)gCtrlVars.agc1_max_level);
			break;
		case 2://target level
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc1_target_level = TmpData;
			AudioADC_AGCTargetLevel(ADC1_MODULE,(uint8_t)gCtrlVars.agc1_target_level);
			break;
		case 3://max gain
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 63) TmpData = 63;
			gCtrlVars.agc1_max_gain = TmpData;
			TmpData = 63 - gCtrlVars.agc1_max_gain;
			AudioADC_AGCMaxGain(ADC1_MODULE,(uint8_t)TmpData);
			break;
		case 4://min gain
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 63) TmpData = 63;
			gCtrlVars.agc1_min_gain = TmpData;
			TmpData = 63 - gCtrlVars.agc1_min_gain;
			AudioADC_AGCMinGain(ADC1_MODULE,(uint8_t)TmpData);
			break;
		case 5://gain offset
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 15) TmpData = 15;
			gCtrlVars.agc1_gainoffset = TmpData;
			AudioADC_AGCGainOffset(ADC1_MODULE,(uint8_t)gCtrlVars.agc1_gainoffset);
			break;
		case 6://fram time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc1_fram_time = TmpData;
			AudioADC_AGCFrameTime(ADC1_MODULE,(uint16_t)gCtrlVars.agc1_fram_time);
			break;
		case 7://hold time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc1_hold_time = TmpData;
			AudioADC_AGCHoldTime(ADC1_MODULE,(uint32_t)gCtrlVars.agc1_hold_time);
			break;
		case 8://attack time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc1_attack_time = TmpData;
			AudioADC_AGCAttackStepTime(ADC1_MODULE,(uint16_t)gCtrlVars.agc1_attack_time);
			break;
		case 9://dacay time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc1_decay_time = TmpData;
			AudioADC_AGCDecayStepTime(ADC1_MODULE,(uint16_t)gCtrlVars.agc1_decay_time);
			break;
		case 10://nosie gain en
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.agc1_noise_gate_en = TmpData;
			AudioADC_AGCNoiseGateEnable(ADC1_MODULE,(bool)gCtrlVars.agc1_noise_gate_en);
			break;
		case 11://nosie thershold
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 31) TmpData = 31;
			gCtrlVars.agc1_noise_threshold = TmpData;
			AudioADC_AGCNoiseThreshold(ADC1_MODULE,(uint8_t)gCtrlVars.agc1_noise_threshold);
			break;
		case 12://nosie gate mode
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.agc1_noise_gate_mode = TmpData;	
			AudioADC_AGCNoiseGateMode(ADC1_MODULE,(uint8_t)gCtrlVars.agc1_noise_gate_mode);
			break;
		case 13://nosie gate hold time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4096) TmpData = 4096;
			gCtrlVars.agc1_noise_time = TmpData;
			AudioADC_AGCNoiseHoldTime(ADC1_MODULE,(uint16_t)gCtrlVars.agc1_noise_time);
			break;
		default:
			break;
	}

}

void Communication_Effect_0x08(uint8_t *buf, uint32_t len)////ADC1 AGC
{
	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x08;
		tx_buf[3]  = 1 + 14*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
        memcpy(&tx_buf[5], &gCtrlVars.agc1_mode, 2);
		memcpy(&tx_buf[7], &gCtrlVars.agc1_max_level, 2);
		memcpy(&tx_buf[9], &gCtrlVars.agc1_target_level, 2);
		memcpy(&tx_buf[11], &gCtrlVars.agc1_max_gain, 2);
		memcpy(&tx_buf[13], &gCtrlVars.agc1_min_gain, 2);
		memcpy(&tx_buf[15], &gCtrlVars.agc1_gainoffset, 2);
		memcpy(&tx_buf[17], &gCtrlVars.agc1_fram_time, 2);
		memcpy(&tx_buf[19], &gCtrlVars.agc1_hold_time, 2);
		memcpy(&tx_buf[21], &gCtrlVars.agc1_attack_time, 2);
		memcpy(&tx_buf[23], &gCtrlVars.agc1_decay_time, 2);
		memcpy(&tx_buf[25], &gCtrlVars.agc1_noise_gate_en, 2);
		memcpy(&tx_buf[27], &gCtrlVars.agc1_noise_threshold,2);
		memcpy(&tx_buf[29], &gCtrlVars.agc1_noise_gate_mode, 2);
		memcpy(&tx_buf[31], &gCtrlVars.agc1_noise_time, 2);
	
		tx_buf[33] = 0x16;

		Communication_Effect_Send(tx_buf, 34);
	}
	else
	{
		switch(buf[0])///adc1 agc
		{
			case 0xff:
				buf++;
				for(i = 0; i < 14; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_AGC1_0x08(&cbuf[0]);

					buf += 2;
				}
				break;
			  default:
				Comm_AGC1_0x08(buf);
				break;
		}
	}
}

void Comm_DAC0_0x09(uint8_t * buf)
{
    uint16_t TmpData;
	
	switch(buf[0])////DAC0 set
	{
		case 0://DAC0 en
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.dac0_en = TmpData&0x03;
            #if CFG_DAC0_EN
         	if(gCtrlVars.dac0_en)	AudioDAC_ChannelEnable(DAC0);
 			else                    AudioDAC_ChannelEnable(DAC0);	
            #endif
			break;	
        case 1:
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 8) TmpData = 8;
			gCtrlVars.dac0_sample_rate = TmpData;
			GlobalSampeRateSet();
			AudioDAC_SampleRateSet(DAC0,SupportSampleRateList[gCtrlVars.dac0_sample_rate]);
			break;	
        case 2:///dac0 mute
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			if(TmpData==0)
			{
				gCtrlVars.dac0_dig_l_mute = 0;
				gCtrlVars.dac0_dig_r_mute = 0;
				AudioDAC_DigitalMute(DAC0, 0, 0);
			}
			else if(TmpData==1)
			{
				gCtrlVars.dac0_dig_l_mute = 1;
				AudioDAC_DigitalMute(DAC0, 1, 0);
			}
			else if(TmpData==2)
			{
				gCtrlVars.dac0_dig_r_mute = 2;
				AudioDAC_DigitalMute(DAC0, 0, 1);
			}
			else if(TmpData==3)
			{
				gCtrlVars.dac0_dig_l_mute = 1;
				gCtrlVars.dac0_dig_r_mute = 2;				 
				AudioDAC_DigitalMute(DAC0, 1, 1);
			}				
		    gCtrlVars.dac0_dig_mute = gCtrlVars.dac0_dig_l_mute + gCtrlVars.dac0_dig_r_mute;
			break;					
		case 3:////dac0 L volume
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.dac0_dig_l_vol = TmpData;
			AudioDAC_VolSet(DAC0, gCtrlVars.dac0_dig_l_vol, gCtrlVars.dac0_dig_r_vol);
			break;

		case 4:////dac0 R volume
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.dac0_dig_r_vol = TmpData;
			AudioDAC_VolSet(DAC0, gCtrlVars.dac0_dig_l_vol, gCtrlVars.dac0_dig_r_vol);
			break;
        case 5:///DAC0 dither
            memcpy(&TmpData, &buf[1], 2);
            gCtrlVars.dac0_dither = TmpData;
			if(gCtrlVars.dac0_dither) AudioDAC_DitherEnable(DAC0);
			else                         AudioDAC_DitherDisable(DAC0);              
            break;

		case 6:///dac0 scramble
            memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
            gCtrlVars.dac0_scramble = TmpData;
			if(gCtrlVars.dac0_scramble == 0)
			{
				AudioDAC_ScrambleDisable(DAC0);
			}
			else
			{
				AudioDAC_ScrambleEnable(DAC0);
				AudioDAC_ScrambleModeSet(DAC0,(SCRAMBLE_MODULE)gCtrlVars.dac0_scramble);
			}
            break;
			
        case 7:///dac0 stere mode
            if(buf[1] > 4) buf[1] = 4;
            gCtrlVars.dac0_out_mode = buf[1];
			AudioDAC_DoutModeSet(gCtrlVars.dac0_out_mode);
            break; 
		case 8:///dac0 pause
            gCtrlVars.dac0_pause_en = buf[1] &0x01;
			if(gCtrlVars.dac0_pause_en) AudioDAC_Pause(DAC0);
			else                        AudioDAC_Run(DAC0);
            break;
		case 9:///dac0 sample mode
            gCtrlVars.dac0_sample_mode = buf[1] & 0x01;
			AudioDAC_EdgeSet(DAC0,gCtrlVars.dac0_sample_mode);
            break; 
		case 10:///dac0 scf mute
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			gCtrlVars.dac0_scf_mute = TmpData;
			if(gCtrlVars.dac0_scf_mute==0)
			{
				AudioDAC_SCFMute(DAC0,0,0);
			}
			else if(gCtrlVars.dac0_scf_mute==1)
			{
				AudioDAC_SCFMute(DAC0,1,0);
			}
			else if(gCtrlVars.dac0_scf_mute==2)
			{
				AudioDAC_SCFMute(DAC0,0,1);
			}
			else if(gCtrlVars.dac0_scf_mute==3)
			{
				AudioDAC_SCFMute(DAC0,1,1);
			}				
            break; 
			
         case 11:///dac0 fade time
            gCtrlVars.dac0_fade_time = buf[1];
			if(gCtrlVars.dac0_fade_time==0)
			{
				AudioDAC_FadeDisable(DAC0);
			}
			else
			{
				AudioDAC_FadeEnable(DAC0);

				AudioDAC_FadeTimeSet(DAC0,gCtrlVars.dac0_fade_time);
			}
            break; 	
			
		 case 12:///dac0 zero num
			if(buf[1] > 7) buf[1] = 7;
            gCtrlVars.dac0_zeros_number = buf[1];
			AudioDAC_ZeroNumSet(DAC0,gCtrlVars.dac0_zeros_number);
            break;	
         case 13:///dac0 mclk src
			memcpy(&TmpData, &buf[1], 2);	
		    if(TmpData > 4) TmpData = 4;
			gCtrlVars.dac0_mclk_src = TmpData;
			GlobalMclkSet();
			Clock_AudioMclkSel(AUDIO_DAC0, (MCLK_CLK_SEL)gCtrlVars.dac0_mclk_src);
            break;				
		default:
			break;
	}
}

void Communication_Effect_0x09(uint8_t *buf, uint32_t len)///DAC0
{
	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x09;
		tx_buf[3]  = 1 + 14*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
 	    memcpy(&tx_buf[5], &gCtrlVars.dac0_en, 2);

		memcpy(&tx_buf[7], &gCtrlVars.dac0_sample_rate, 2);

        memcpy(&tx_buf[9], &gCtrlVars.dac0_dig_mute, 2);
		
		memcpy(&tx_buf[11], &gCtrlVars.dac0_dig_l_vol, 2);
		
		memcpy(&tx_buf[13], &gCtrlVars.dac0_dig_r_vol, 2);

		memcpy(&tx_buf[15], &gCtrlVars.dac0_dither, 2);

		memcpy(&tx_buf[17], &gCtrlVars.dac0_scramble, 2);

		memcpy(&tx_buf[19], &gCtrlVars.dac0_out_mode, 2);

		memcpy(&tx_buf[21], &gCtrlVars.dac0_pause_en, 2);

		tx_buf[23]  = gCtrlVars.dac0_sample_mode;

		memcpy(&tx_buf[25], &gCtrlVars.dac0_scf_mute, 2);

		tx_buf[27]  = gCtrlVars.dac0_fade_time;

		tx_buf[29]  = gCtrlVars.dac0_zeros_number;

		memcpy(&tx_buf[31], &gCtrlVars.dac0_mclk_src, 2);

		tx_buf[33] = 0x16;
 
		Communication_Effect_Send(tx_buf,34);

	}
	else
	{
		switch(buf[0])///dac0
		{
			case 0xff:
				buf++;
				for(i = 0; i < 14; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_DAC0_0x09(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_DAC0_0x09(buf);
				break;
		}
	}
}

void Comm_DAC1_0x0A(uint8_t * buf)
{
    uint16_t TmpData;
	
	switch(buf[0])////DAC1 set
	{
		case 0://dac1 en
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.dac1_en = TmpData&0x03;
            #if CFG_DAC1_EN
        	if(gCtrlVars.dac1_en)	AudioDAC_ChannelEnable(DAC1);
			else                    AudioDAC_ChannelEnable(DAC1);	
            #endif			
			break;	
			
        case 1://dac1 sample rate
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 8) TmpData = 8;
			gCtrlVars.dac1_sample_rate = TmpData;
			GlobalSampeRateSet();
			AudioDAC_SampleRateSet(DAC1,SupportSampleRateList[gCtrlVars.dac1_sample_rate]);
			break;	
			
        case 2://dac1 mute
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.dac1_dig_mute = TmpData;
			
			if(gCtrlVars.dac1_dig_mute==0)
			{
				AudioDAC_DigitalMute(DAC1, 0, 0);
			}
		    else if(gCtrlVars.dac1_dig_mute==1)
			{
				AudioDAC_DigitalMute(DAC1, 1, 0);
			}		
			break;		
			
		case 3://dac1 L volume
			memcpy(&TmpData, &buf[1], 2);
			TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			gCtrlVars.dac1_dig_vol = TmpData;
			AudioDAC_VolSet(DAC1, gCtrlVars.dac1_dig_vol, gCtrlVars.dac1_dig_vol);
			break;

		case 4:///dac1 L Volume, DAC1 only L
			//memcpy(&TmpData, &buf[1], 4);
			//TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
			//gCtrlVars.dac1_dig_vol = TmpData;
			//AudioDAC_VolSet(DAC1, gCtrlVars.dac1_dig_vol, gCtrlVars.dac1_dig_vol);
			break;
			
        case 5:///dac1 dither
            memcpy(&TmpData, &buf[1], 2);
            gCtrlVars.dac1_dither = TmpData;
			if(gCtrlVars.dac1_dither==0) AudioDAC_DitherDisable(DAC1);
			else                         AudioDAC_DitherEnable(DAC1);              
            break;

		case 6:///dac1 scramble
            memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
            gCtrlVars.dac1_scramble = TmpData;
			if(gCtrlVars.dac1_scramble == 0)
			{
				AudioDAC_ScrambleDisable(DAC1);
			}
			else
			{
				AudioDAC_ScrambleEnable(DAC1);
				AudioDAC_ScrambleModeSet(DAC1,(SCRAMBLE_MODULE)gCtrlVars.dac1_scramble);
			}
            break;
			
        case 7:///dac1 stere mode, DAC1 only mono
            if(buf[1] > 4) buf[1] = 4;
            gCtrlVars.dac1_out_mode = buf[1];
			//AudioDAC_DoutModeSet(gCtrlVars.dac1_out_mode);
            break; 
			
		case 8:///dac1 pause
            gCtrlVars.dac1_pause_en = buf[1] &0x01;
			if(gCtrlVars.dac1_pause_en) AudioDAC_Pause(DAC1);
			else                        AudioDAC_Run(DAC1);
            break;
			
		case 9:///dac1 sample mode
            gCtrlVars.dac1_sample_mode = buf[1] & 0x01;
			AudioDAC_EdgeSet(DAC1,gCtrlVars.dac1_sample_mode);
            break; 
			
		case 10:///dac1 scf mute
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			gCtrlVars.dac1_scf_mute = TmpData;
			if(gCtrlVars.dac1_scf_mute==0)
			{
				AudioDAC_SCFMute(DAC1,0,0);
			}
			else if(gCtrlVars.dac1_scf_mute==1)
			{
				AudioDAC_SCFMute(DAC1,1,1);
			}
			else if(gCtrlVars.dac1_scf_mute==2)
			{
				AudioDAC_SCFMute(DAC1,1,1);
			}
			else if(gCtrlVars.dac1_scf_mute==3)
			{
				AudioDAC_SCFMute(DAC1,1,1);
			}				
            break; 
			
         case 11:///dac1 fade time
            gCtrlVars.dac1_fade_time = buf[1];
			if(gCtrlVars.dac0_fade_time==0)
			{
				AudioDAC_FadeDisable(DAC1);
			}
			else
			{
				AudioDAC_FadeEnable(DAC1);

				AudioDAC_FadeTimeSet(DAC1,gCtrlVars.dac1_fade_time);
			}
            break; 	
			
		 case 12:///dac1 zero num
			if(buf[1] > 7) buf[1] = 7;
            gCtrlVars.dac1_zeros_number = buf[1];
			AudioDAC_ZeroNumSet(DAC1,gCtrlVars.dac1_zeros_number);
            break;	
			
         case 13:///dac1 mclk src
			memcpy(&TmpData, &buf[1], 2);	
		    if(TmpData > 4) TmpData = 4;
			gCtrlVars.dac1_mclk_src = TmpData;
			GlobalMclkSet();
			Clock_AudioMclkSel(AUDIO_DAC1, (MCLK_CLK_SEL)gCtrlVars.dac1_mclk_src);
            break;
			
		default:
			break;
	}

}

void Communication_Effect_0x0A(uint8_t *buf, uint32_t len)//DACX
{
	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x0a;
		tx_buf[3]  = 1 + 14*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
 	    memcpy(&tx_buf[5], &gCtrlVars.dac1_en, 2);

	    memcpy(&tx_buf[7], &gCtrlVars.dac1_sample_rate, 2);

        memcpy(&tx_buf[9], &gCtrlVars.dac1_dig_mute, 2);
		
		memcpy(&tx_buf[11], &gCtrlVars.dac1_dig_vol, 2);
		
		memcpy(&tx_buf[13], &gCtrlVars.dac1_dig_vol, 2);

		memcpy(&tx_buf[15], &gCtrlVars.dac1_dither, 2);

		memcpy(&tx_buf[17], &gCtrlVars.dac1_scramble, 2);

		memcpy(&tx_buf[19], &gCtrlVars.dac1_out_mode, 2);

		memcpy(&tx_buf[21], &gCtrlVars.dac1_pause_en, 2);

		tx_buf[23]  = gCtrlVars.dac1_sample_mode;

		memcpy(&tx_buf[25], &gCtrlVars.dac1_scf_mute, 2);

		tx_buf[27]  = gCtrlVars.dac1_fade_time;

		tx_buf[29]  = gCtrlVars.dac1_zeros_number;

		memcpy(&tx_buf[31], &gCtrlVars.dac1_mclk_src, 2);

		tx_buf[33] = 0x16;
		
		Communication_Effect_Send(tx_buf,34);
	}
	else
	{
		switch(buf[0])///dac1
		{
			case 0xff:
				buf++;
				for(i = 0; i < 14; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_DAC1_0x0A(&cbuf[0]);

					buf += 2;
				}
				break;
			  default:
				Comm_DAC1_0x0A(buf);
				break;
		}
	}
}

void Comm_I2S0_0x0B(uint8_t * buf)
{
    uint16_t TmpData;

	switch(buf[0])////i2s0  set
	{
		case 0://I2S0 TX EN
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.i2s0_tx_en = TmpData&0x01;
		    #if CFG_I2S0_OUT_EN
		    if(gCtrlVars.i2s0_tx_en)
		    {
		        #if CFG_DYNAMIC_DMA_FIFO_EN
				DmaFiFoAutoAssociate();
				#else
		        DMA_CircularConfig(PERIPHERAL_ID_I2S0_TX, CFG_AUDIO_I2S0_OUT_FIFO_SIZE/2, (void *)CFG_AUDIO_I2S0_OUT_FIFO_ADDR, CFG_AUDIO_I2S0_OUT_FIFO_SIZE);
		        DMA_ChannelEnable(PERIPHERAL_ID_I2S0_TX);
		    	I2S_ModuleTxEnable(I2S0_MODULE);
				#endif
		    }
			else
			{
				DMA_ChannelDisable(PERIPHERAL_ID_I2S0_TX);
				I2S_ModuleTxDisable(I2S0_MODULE);
			}
			#else
			gCtrlVars.i2s0_tx_en = 0;
			DBG("I2S0 Out Macro disable,But Set Enable!!!!!\n");
			#endif
			break;	
			
        case 1://I2S0 RX EN
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.i2s0_rx_en = TmpData&0x01;
		    #if CFG_I2S0_IN_EN
		    if(gCtrlVars.i2s0_rx_en)
		    {
		    	#if CFG_DYNAMIC_DMA_FIFO_EN
				DmaFiFoAutoAssociate();
				#else
		        DMA_CircularConfig(PERIPHERAL_ID_I2S0_RX, CFG_AUDIO_I2S0_IN_FIFO_SIZE/2, (void *)CFG_AUDIO_I2S0_IN_FIFO_ADDR, CFG_AUDIO_I2S0_IN_FIFO_SIZE);
		        DMA_ChannelEnable(PERIPHERAL_ID_I2S0_RX);
		    	I2S_ModuleRxEnable(I2S0_MODULE);
				#endif
		    }
			else
			{
				DMA_ChannelDisable(PERIPHERAL_ID_I2S0_RX);
				I2S_ModuleRxDisable(I2S0_MODULE);
			}
			#else
			gCtrlVars.i2s0_rx_en = 0;
			DBG("I2S0 In Macro disable,But Set Enable!!!!!\n");
			#endif
			break;	
			
        case 2:///I2S0 sample rate
            memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 12) TmpData = 12;
			gCtrlVars.i2s0_sample_rate = TmpData;
			GlobalSampeRateSet();
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			I2S_SampleRateSet(I2S0_MODULE, SupportSampleRateList[gCtrlVars.i2s0_sample_rate]);
			#endif
			break;	
			
		case 3://I2S0 mclk src
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.i2s0_mclk_src = TmpData;
			GlobalMclkSet();
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			Clock_AudioMclkSel(AUDIO_I2S0, (MCLK_CLK_SEL)gCtrlVars.i2s0_mclk_src);
			#endif
			break;

		case 4:///I2S0 master slave
			memcpy(&TmpData, &buf[1], 2);
		    gCtrlVars.i2s0_work_mode = TmpData&0x01;
		    #if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			if(gCtrlVars.i2s0_work_mode)
			{
			    
			    I2S0_SlaveMode();
				
				I2S_SetSlaveMode(I2S0_MODULE, gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}
			else
			{
			    I2S0_MasterMode();
				
				I2S_SetMasterMode(I2S0_MODULE,gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}

			GlobalMclkSet();

			Clock_AudioMclkSel(AUDIO_I2S0, (MCLK_CLK_SEL)gCtrlVars.i2s0_mclk_src);

			#endif
			break;
			
        case 5:///I2S0 word lenght
            memcpy(&TmpData, &buf[1], 2);
		    gCtrlVars.i2s0_word_len = TmpData&0x01;
		    #if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			if(gCtrlVars.i2s0_work_mode)
			{
				I2S_SetSlaveMode(I2S0_MODULE, gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}
			else
			{
				I2S_SetMasterMode(I2S0_MODULE,gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}
			#endif
            break;

		case 6:///I2S0 stereo mono
		    gCtrlVars.i2s0_mono = buf[1]&0x01;
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
		    I2S_MonoModeSet(I2S0_MODULE,gCtrlVars.i2s0_mono);
			#endif
            break;
			
        case 7:///I2S0 fade time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 255) TmpData = 0;
			gCtrlVars.i2s0_fade_time = TmpData;
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			if(gCtrlVars.i2s0_fade_time==0)
			{
				I2S_FadeDisable(I2S0_MODULE);
			}
			else
			{
				I2S_FadeEnable(I2S0_MODULE);
				I2S_FadeTimeSet(I2S0_MODULE,gCtrlVars.i2s0_fade_time);
			}
			#endif
			break; 
			
		case 8:///i2s0 format
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.i2s0_format = TmpData;
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			if(gCtrlVars.i2s0_work_mode)
			{
				I2S_SetSlaveMode(I2S0_MODULE, gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}
			else
			{
				I2S_SetMasterMode(I2S0_MODULE,gCtrlVars.i2s0_format, gCtrlVars.i2s0_word_len);
			}
			#endif
			break;
			
         case 9:///i2s0 bclk invert
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.i2s0_bclk_invert_en = TmpData;
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			I2S_BclkInvertSet(I2S0_MODULE,(bool)gCtrlVars.i2s0_bclk_invert_en);
			#endif
			break;
			
         case 10:///i2s0 bclk invert
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 1) TmpData = 1;
			gCtrlVars.i2s0_lrclk_invert_en = TmpData;
			#if CFG_I2S0_OUT_EN || CFG_I2S0_IN_EN
			I2S_LrclkInvertSet(I2S0_MODULE,(bool)gCtrlVars.i2s0_lrclk_invert_en);
			#endif
			break;
			
		default:
			break;
	}
}

void Communication_Effect_0x0B(uint8_t *buf, uint32_t len)////I2S0
{
	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x0b;
		tx_buf[3]  = 1 + 11*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
		memcpy(&tx_buf[5], &gCtrlVars.i2s0_tx_en, 2);
		memcpy(&tx_buf[7], &gCtrlVars.i2s0_rx_en, 2);
		memcpy(&tx_buf[9], &gCtrlVars.i2s0_sample_rate, 2);

		memcpy(&tx_buf[11], &gCtrlVars.i2s0_mclk_src, 2);
		memcpy(&tx_buf[13], &gCtrlVars.i2s0_work_mode, 2);
		memcpy(&tx_buf[15], &gCtrlVars.i2s0_word_len, 2);

		tx_buf[17]  = gCtrlVars.i2s0_mono;
		
		memcpy(&tx_buf[19], &gCtrlVars.i2s0_fade_time, 2);

		memcpy(&tx_buf[21], &gCtrlVars.i2s0_format, 2);

		memcpy(&tx_buf[23], &gCtrlVars.i2s0_bclk_invert_en, 2);

		memcpy(&tx_buf[25], &gCtrlVars.i2s0_lrclk_invert_en, 2);

		tx_buf[27] = 0x16;
		
		Communication_Effect_Send(tx_buf,28);
	}
	else
	{
		switch(buf[0])///dac1
		{
			case 0xff:
				buf++;
				for(i = 0; i < 11; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_I2S0_0x0B(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_I2S0_0x0B(buf);
				break;
		}
	}
}

void Comm_I2S1_0x0C(uint8_t * buf)
{
    uint16_t TmpData;
	
	switch(buf[0])////i2s1  set
	{
		case 0:///I2S1 TX EN
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.i2s1_tx_en = TmpData&0x01;
		    #if CFG_I2S1_OUT_EN
		    if(gCtrlVars.i2s1_tx_en)
		    {
		    	#if CFG_DYNAMIC_DMA_FIFO_EN
				DmaFiFoAutoAssociate();
				#else
		        DMA_CircularConfig(PERIPHERAL_ID_I2S1_TX, CFG_AUDIO_I2S1_OUT_FIFO_SIZE/2, (void *)CFG_AUDIO_I2S1_OUT_FIFO_ADDR, CFG_AUDIO_I2S1_OUT_FIFO_SIZE);
		        DMA_ChannelEnable(PERIPHERAL_ID_I2S1_TX);
		    	I2S_ModuleTxEnable(I2S1_MODULE);
				#endif
		    }
			else
			{
				DMA_ChannelDisable(PERIPHERAL_ID_I2S1_TX);
				I2S_ModuleTxDisable(I2S1_MODULE);
			}			
			#else
			gCtrlVars.i2s1_tx_en = 0;
			DBG("I2S1 Out Macro disable,But Set Enable!!!!!\n");
			#endif
			break;	
			
        case 1:///I2S1 RX EN
			memcpy(&TmpData, &buf[1], 2);
			gCtrlVars.i2s1_rx_en = TmpData&0x01;
		    #if CFG_I2S1_IN_EN
			if(gCtrlVars.i2s1_rx_en)
			{
				#if CFG_DYNAMIC_DMA_FIFO_EN
				DmaFiFoAutoAssociate();
				#else
				DMA_CircularConfig(PERIPHERAL_ID_I2S1_RX, CFG_AUDIO_I2S1_IN_FIFO_SIZE/2, (void *)CFG_AUDIO_I2S1_IN_FIFO_ADDR, CFG_AUDIO_I2S1_IN_FIFO_SIZE);
				DMA_ChannelEnable(PERIPHERAL_ID_I2S1_RX);
				I2S_ModuleRxEnable(I2S1_MODULE);
				#endif
			}
			else
			{
				DMA_ChannelDisable(PERIPHERAL_ID_I2S1_RX);
				I2S_ModuleRxDisable(I2S1_MODULE);
			}
            #else
			gCtrlVars.i2s1_rx_en = 0;
			DBG("I2S1 In Macro disable,But Set Enable!!!!!\n");
			#endif			
			break;	
			
        case 2:///I2S1 sample rate
            memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 12) TmpData = 12;
			gCtrlVars.i2s1_sample_rate = TmpData;
			GlobalSampeRateSet();
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			I2S_SampleRateSet(I2S1_MODULE, SupportSampleRateList[gCtrlVars.i2s1_sample_rate]);
			#endif
			break;	
			
		case 3://I2S1 mclk src
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.i2s1_mclk_src = TmpData;
			GlobalMclkSet();
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			Clock_AudioMclkSel(AUDIO_I2S1, (MCLK_CLK_SEL)gCtrlVars.i2s1_mclk_src);
			#endif
			break;

		case 4:///I2S1 master slave
			memcpy(&TmpData, &buf[1], 2);
		    gCtrlVars.i2s1_work_mode = TmpData&0x01;
		    #if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			if(gCtrlVars.i2s1_work_mode)
			{
			    I2S1_SlaveMode();
				
				I2S_SetSlaveMode(I2S1_MODULE, gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}
			else
			{		   
			    I2S1_MasterMode();
				
				I2S_SetMasterMode(I2S1_MODULE,gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}

			GlobalMclkSet();

			Clock_AudioMclkSel(AUDIO_I2S1, (MCLK_CLK_SEL)gCtrlVars.i2s1_mclk_src);

			#endif
			break;
			
        case 5:///I2S1 word lenght
            memcpy(&TmpData, &buf[1], 2);
		    gCtrlVars.i2s1_word_len = TmpData;
		    #if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			if(gCtrlVars.i2s1_work_mode)
			{
				I2S_SetSlaveMode(I2S1_MODULE, gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}
			else
			{
				I2S_SetMasterMode(I2S1_MODULE,gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}            
			#endif
            break;

		case 6:///I2S1 stereo mono
		    gCtrlVars.i2s1_mono = buf[1]&0x01;
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
		    I2S_MonoModeSet(I2S1_MODULE,gCtrlVars.i2s1_mono);
			#endif
            break;
			
        case 7:///I2S1 fade time
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 255) TmpData = 0;
			gCtrlVars.i2s1_fade_time = TmpData;
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			if(gCtrlVars.i2s1_fade_time==0)
			{
				I2S_FadeDisable(I2S1_MODULE);
			}
			else
			{
				I2S_FadeEnable(I2S1_MODULE);
				I2S_FadeTimeSet(I2S1_MODULE,gCtrlVars.i2s1_fade_time);
			}
			#endif
             break; 
			
        case 8:///i2s1 format
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 4) TmpData = 4;
			gCtrlVars.i2s1_format = TmpData;
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
			if(gCtrlVars.i2s1_work_mode)
			{
				I2S_SetSlaveMode(I2S1_MODULE, gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}
			else
			{
				I2S_SetMasterMode(I2S1_MODULE,gCtrlVars.i2s1_format, gCtrlVars.i2s1_word_len);
			}
			#endif
			break;
			
         case 9:///i2s1 bclk invert
            memcpy(&TmpData, &buf[1], 2);
            if(TmpData > 1) TmpData = 1;
            gCtrlVars.i2s0_bclk_invert_en = TmpData;
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
            I2S_BclkInvertSet(I2S0_MODULE,(bool)gCtrlVars.i2s1_bclk_invert_en);
			#endif
            break;
			
         case 10:///i2s1 bclk invert
            memcpy(&TmpData, &buf[1], 2);
            if(TmpData > 1) TmpData = 1;
            gCtrlVars.i2s1_lrclk_invert_en = TmpData;
			#if CFG_I2S1_OUT_EN || CFG_I2S1_IN_EN
            I2S_LrclkInvertSet(I2S1_MODULE,(bool)gCtrlVars.i2s1_lrclk_invert_en);
			#endif
            break;	
			
		default:
			break;
	}
}

void Communication_Effect_0x0C(uint8_t *buf, uint32_t len)////I2S1
{
	uint16_t i,k;
	
	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x0c;
		tx_buf[3]  = 1 + 11*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;
		
		memcpy(&tx_buf[5], &gCtrlVars.i2s1_tx_en, 2);
		memcpy(&tx_buf[7], &gCtrlVars.i2s1_rx_en, 2);
   		memcpy(&tx_buf[9], &gCtrlVars.i2s1_sample_rate, 2);
		memcpy(&tx_buf[11], &gCtrlVars.i2s1_mclk_src, 2);
		memcpy(&tx_buf[13], &gCtrlVars.i2s1_work_mode, 2);
		memcpy(&tx_buf[15], &gCtrlVars.i2s1_word_len, 2);

		tx_buf[17]  = gCtrlVars.i2s1_mono;
		
		memcpy(&tx_buf[19], &gCtrlVars.i2s1_fade_time, 2);

		memcpy(&tx_buf[21], &gCtrlVars.i2s1_format, 2);

		memcpy(&tx_buf[23], &gCtrlVars.i2s1_bclk_invert_en, 2);

		memcpy(&tx_buf[25], &gCtrlVars.i2s1_lrclk_invert_en, 2);

		tx_buf[27] = 0x16;
		
		Communication_Effect_Send(tx_buf,28);
	}
	else
	{
		switch(buf[0])///I2S1
		{
			case 0xff:
				buf++;
				for(i = 0; i < 11; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_I2S1_0x0C(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_I2S1_0x0C(buf);
				break;
		}
	}
}

void Comm_SPDIF_0x0D(uint8_t * buf)
{
    uint16_t TmpData;
	switch(buf[0])////i2s1  set
	{
		case 0:///Enable TX,RX 0=disable,1=rx,2=tx
			memcpy(&TmpData, &buf[1], 2);
		    #if CFG_SPDIF_IN_EN			
			if(TmpData > 1) TmpData = 1;
		    gCtrlVars.spdif_en = TmpData;
			#elif CFG_SPDIF_OUT_EN
			if(TmpData > 2) TmpData = 2;		    
			if(TmpData < 2) TmpData = 0;		    
			gCtrlVars.spdif_en = TmpData;
            #else
			gCtrlVars.spdif_en = 0;
			DBG("SPDIF IN Macro disable,But Set Enable!!!!!\n");
			#endif
			break;
		case 1:///sample rate, only TX mode valid
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 12) TmpData = 12;
            #if CFG_SPDIF_OUT_EN
			gCtrlVars.spdif_sample_rate = TmpData;
            #endif
			break;
		case 2:///channel mode
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 2) TmpData = 2;
			gCtrlVars.spdif_channel_mode = TmpData;
			break;
		case 3:///gpio select 0=A25(in),1=A26(in),2=A27(in/out),3=A28(in),
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData > 3) TmpData = 3;
			gCtrlVars.spdif_in_gpio = TmpData;
			break;
		case 4:///SPDIF status 0=unlock, 1=lock
			//gCtrlVars.spdif_lock_status;
			break;			
	}
}

void Communication_Effect_0x0D(uint8_t *buf, uint32_t len)////SPDIF
{
	uint16_t i,k;

	if(len == 0) //ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x0d;
		tx_buf[3]  = 1 + 5*2;//1 + len * sizeof(int16)
		tx_buf[4]  = 0xff;

		memcpy(&tx_buf[5], &gCtrlVars.spdif_en, 2);
		memcpy(&tx_buf[7], &gCtrlVars.spdif_sample_rate, 2);
   		memcpy(&tx_buf[9], &gCtrlVars.spdif_channel_mode, 2);
   		memcpy(&tx_buf[11], &gCtrlVars.spdif_in_gpio, 2);
		memcpy(&tx_buf[13], &gCtrlVars.spdif_lock_status, 2);

		tx_buf[15] = 0x16;

		Communication_Effect_Send(tx_buf,16);
	}
	else
	{
		switch(buf[0])///spdif
		{
			case 0xff:
				buf++;
				for(i = 0; i < 4; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_SPDIF_0x0D(&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_SPDIF_0x0D(buf);
				break;
		}
	}
}

uint8_t user_rx_data[32];
uint32_t user_offset;
uint8_t user_rLen;
uint8_t *pUserData;
uint8_t user_write_buff[128];//���������?
uint8_t MV_UserReadData(void)//OK = TURE, FAIL= FALSE
{
	uint8_t i;
	 pUserData = (uint8_t*)user_write_buff;//osPortMallocFromEnd(4096);// fifo
	if(pUserData != NULL)
	{
		memset(pUserData, 0, 128);
	}
	else
	{
		return FALSE;
	}
    if(user_offset%4096)
    {

    	return FALSE;
    }

	SpiFlashRead(user_offset, pUserData, 128, 200);
	DBG("[Read ] ");
	for(i = 0; i < user_rLen; i++)
	{
		DBG("%02x ",pUserData[i]);
	}
	DBG("\n");
               DBG("[Read ] Flash Adder:%lu\n",user_offset);
	return TRUE;
}

uint8_t MV_UserWriteData(void)//OK = TURE, FAIL= FALSE
{
	uint8_t i;
	 pUserData = (uint8_t*)user_write_buff;//osPortMallocFromEnd(4096);// fifo
	if(pUserData != NULL)
	{
		memset(pUserData, 0, 128);
	}
	else
	{
		return FALSE;
	}
    if(user_offset%4096)
    {

    	return FALSE;
    }
	//SpiFlashRead(user_offset, pUserData, 128, 200);
    //SpiFlashErase(SECTOR_ERASE, (user_offset / 4096), 1);
    DBG("[Write ] Flash Adder:%lu\n",user_offset);
	DBG("[Write ] ");
	for(i = 0; i < user_rLen; i++)
	{
		pUserData[i] = user_rx_data[i];
		DBG("%02x ",user_rx_data[i]);
	}
	DBG("\n");
	//SpiFlashWrite(user_offset, pUserData, 128, 1);
	//DelayMs(50);
	SpiFlashRead(user_offset, pUserData, 128, 100);
	DBG("[Read ] ");
	for(i = 0; i < user_rLen; i++)
	{
		DBG("%02x ",pUserData[i]);
	}
	DBG("\n");

	if(memcmp(pUserData,user_rx_data,user_rLen/2) != 0)
	{
      return FALSE;
	}
	else
	{
		return TRUE;
	}
}
uint8_t MacToAsiic(uint8_t hex)
{
	hex &= 0x0f;

	if(hex < 10)
	{
		hex = 0x30+hex;
	}
	else if(hex < 16)
	{
		hex = hex - 10;
		hex = hex +'A';
	}
	else
	{
		hex = 0xff;
	}
	return hex;
}
//uint8_t mac_addr[6];
void BtGetInfo(uint8_t *bt_info,uint8_t type);
void Communication_Effect_0x11(uint8_t *buf, uint32_t len)
{
#define CFG_USER_MAJOR_VERSION  CFG_SDK_MAJOR_VERSION//Major
#define CFG_USER_MINOR_VERSION  CFG_SDK_MINOR_VERSION//minor//
#define CFG_USER_PATCH_VERSION  CFG_SDK_PATCH_VERSION//revision
#define USER_DATA_ADDR          0x1ff000
	uint8_t sLen,ret,i;
	user_offset = USER_DATA_ADDR;
	user_rLen =  32;

	if((len==0x01) && (buf[0]==0x02))//read user data 37
	{
        ret = MV_UserReadData();
        pUserData = (uint8_t*)user_write_buff;//osPortMallocFromEnd(4096);// fifo
		sLen = 0;

		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[sLen++]  = 0xa5;
		tx_buf[sLen++]  = 0x5a;
		tx_buf[sLen++]  = 0x11;
		tx_buf[sLen++]  = 0x28;//len
		tx_buf[sLen++]  = 0x02;//index

		tx_buf[sLen++]  = (uint8_t)(user_offset>>16);//
		tx_buf[sLen++]  = (uint8_t)(user_offset>>8);//
		tx_buf[sLen++] =  (uint8_t)user_offset;//

		tx_buf[sLen++]  = user_rLen;//data Len


		for(i = 0; i < user_rLen; i++)
		{
			tx_buf[sLen++] = pUserData[i];
		}

        //-------------------------------------------------//
		tx_buf[sLen++]  = 0xff;//reserv
		tx_buf[sLen++]  = 0xff;//reserv
		tx_buf[sLen++] =  0xff;// reserv
		//-----------------------------------//
		tx_buf[sLen++] = 0x16;
		Communication_Effect_Send(tx_buf, sLen);
	}
	else if(len==0x25)//write user data 37
	{
		//a5 5a 11 25 01 1f e0 00 12 11 22 33 44 55 66 77 88 99 00 00 00 00 00 00 00 00 00 00 00 ff ff ff ff ff ff ff ff ff ff ff ff 16
		//7 Bytes��1 Byte��Index��+1 Byte��DataLength��+2 Bytes��WriteResult��+ 3 Bytes(3��0xFF��reserved��
		//----------------------------------------------------------------
		//DataLength ---> д����ݳ���?
		//WriteResult ---> д��ݵĽ��
		//WriteResult Case 1:��¼OK����OK(0x4F,0x4B)
		//WriteResult Case 2:��¼NG����NG(0x4E,0x47)
		//Index ---> 0x01

//		user_offset =   (uint32_t) buf[1]<<16;
//		user_offset |=  (uint32_t) buf[2]<<8;
//		user_offset |=  (uint32_t) buf[3];


		user_rLen  = buf[4];

		for(sLen= 0; sLen < 32; sLen++)
		{
		   user_rx_data[sLen]= buf[sLen+5];
		}

        //DBG("offse:%08x   data_len:%02d\n",user_offset,user_rLen);
        ret = MV_UserWriteData();

		sLen = 0;

		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[sLen++]  = 0xa5;
		tx_buf[sLen++]  = 0x5a;
		tx_buf[sLen++]  = 0x11;
		tx_buf[sLen++]  = 0x08;//

		tx_buf[sLen++]  = 0x01;//index

		tx_buf[sLen++]  = user_rLen;//Len

		if(ret)
		{
		    tx_buf[sLen++]  = 0x4f;//result OK    = 4F 4B
		    tx_buf[sLen++]  = 0x4b;//result Fail  = 4E 47
		}
		else
		{
		    tx_buf[sLen++]  = 0x4e;//result OK    = 4F 4B
		    tx_buf[sLen++]  = 0x47;//result Fail  = 4E 47
		}

		tx_buf[sLen++]  = 0xff;//reserv
		tx_buf[sLen++]  = 0xff;//reserv
		tx_buf[sLen++] =  0xff;// reserv
		//-----------------------------------//
		tx_buf[sLen++] = 0x16;
		Communication_Effect_Send(tx_buf, sLen);
	}
	#ifdef CFG_APP_BT_MODE_EN
	else if((len==0x01) && (buf[0]==0x03))//read bt ,ble name prinfBtConfigParams
	{
		sLen = 0;
		memset(tx_buf, 0, sizeof(tx_buf));

		tx_buf[sLen++]  = 0xa5;
		tx_buf[sLen++]  = 0x5a;
		tx_buf[sLen++]  = 0x11;
		tx_buf[sLen++]  = 85;//len
		//--------------------//
		tx_buf[sLen++]  = 0x03;//index
		tx_buf[sLen++]  = 80;//bt name len

		memset(user_write_buff, 0, sizeof(user_write_buff));
		BtGetInfo(user_write_buff,0);
		memcpy((tx_buf+sLen),user_write_buff,80);
		sLen += 80;
		//--resvered------------------------------//
		tx_buf[sLen++]  = 0xff;//
		tx_buf[sLen++]  = 0xff;//
		tx_buf[sLen++]  = 0xff;//
		//---------------//
		tx_buf[sLen++] = 0x16;
		Communication_Effect_Send(tx_buf, sLen);
	}
	else if((len==0x01) && (buf[0]==0x04))//read bt ,ble mac prinfBtConfigParams
	{
		sLen = 0;
		memset(tx_buf, 0, sizeof(tx_buf));

		tx_buf[sLen++]  = 0xa5;
		tx_buf[sLen++]  = 0x5a;
		tx_buf[sLen++]  = 0x11;
		tx_buf[sLen++]  = 17;//len
		//--------------------//
		tx_buf[sLen++]  = 0x04;//index
		tx_buf[sLen++]  = 12;//bt mac len
		//-----------------------------------////flash mac˳��: NAP-UAP-LAP
		memset(user_write_buff, 0, sizeof(user_write_buff));
		BtGetInfo(user_write_buff,1);
		memcpy((tx_buf+sLen),user_write_buff,12);
		sLen += 12;
		//--resvered------------------------------//
		tx_buf[sLen++]  = 0xff;//
		tx_buf[sLen++]  = 0xff;//
		tx_buf[sLen++]  = 0xff;//
		//---------------//
		tx_buf[sLen++] = 0x16;
		Communication_Effect_Send(tx_buf, sLen);
	}
	#endif
	else if(len==0x00)//get ver
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0]  = 0xa5;
		tx_buf[1]  = 0x5a;
		tx_buf[2]  = 0x11;
		tx_buf[3]  = 0x07;
		tx_buf[4]  = 0x20;//20=kmic 21=O26  30=B1X
		tx_buf[5]  = CFG_USER_MAJOR_VERSION;//Major
		tx_buf[6]  = CFG_USER_MINOR_VERSION;//minor//
		tx_buf[7]  = CFG_USER_PATCH_VERSION;//revision

		tx_buf[8]  = 0xaa;//reserv Major
		tx_buf[9]  = 0xbb;//reserv minor
		tx_buf[10]  = 0xcc;//reserv revision
		//-----------------------------------//
		tx_buf[11] = 0x16;
		Communication_Effect_Send(tx_buf, 12);
		sLen = 12;
	}
	else
	{
		tx_buf[0] = 0x11;
		sLen = 1;
		Communication_Effect_Send(tx_buf, 1);
	}

	DBG("\nRx-->");
	DBG("A5 5A 11 %02X ",(uint8_t)len);

	for(i=0; i <len; i++)
	 {
	    DBG("%02X ",buf[i]);
	 }

	DBG("\nTx-->");
	for(i=0; i <sLen; i++)
	 {
	    DBG("%02X ",tx_buf[i]);
	 }
	DBG("\n");
}

void Communication_Effect_0xfd(uint8_t *buf, uint8_t len)//user define tag
{
	memset(tx_buf, 0, sizeof(tx_buf));
	#ifdef CFG_FUNC_DOWNDLOAD_EFF_TO_FLASH
	extern uint8_t eff_save_en;
	eff_save_en = 1;
	#endif
}

void Communication_Effect_0x80(uint8_t *buf, uint32_t len)
{
	memset(tx_buf, 0, sizeof(tx_buf));
    if(buf[0] == 0)
	{
		
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = 0x80;
		tx_buf[3] = effect_sum * 2 + 2;
		tx_buf[4]  = 0x00;///index
		tx_buf[5] = effect_sum;

		memcpy(&tx_buf[6], effect_list, effect_sum * 2);
		tx_buf[6 + effect_sum * 2] = 0x16;

		Communication_Effect_Send(tx_buf, 7 + effect_sum * 2);
	}
	else
	{
		uint16_t i;

		if( (buf[0] <= effect_sum ) && (buf[0] > 0 ) )///////(A5 5A 80 01 00 16=EFF_0)(A5 5A 80 01 01 16=EFF_1)
		{
			//DBG("Effect Name:%s\n",&AudioEffectNameList[buf[0]-1][0]);
			tx_buf[0]  = 0xa5;
			tx_buf[1]  = 0x5a;
			tx_buf[2]  = 0x80;
			tx_buf[3]  = 25 * 1 + 1;//len
			tx_buf[4]  = buf[0];///audio effect number

			tx_buf[30]  = 0x16;

			for(i = 0; i < 25; i++)
			{
				tx_buf[i + 5] = AudioEffectNameList[buf[0]-1][i];
			}

			Communication_Effect_Send(tx_buf, 31);
	  
		}///end of if(buf[0] < effect_sum )
				}
}

void Communication_Effect_0xff(uint8_t *buf, uint32_t len)
{
    uint32_t TmpData;
	memset(tx_buf, 0, sizeof(tx_buf));
    if(len == 0)
	{
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = 0xff;
		tx_buf[3] = 3;

		tx_buf[4] = 0;//index0
		tx_buf[5] = (uint8_t)gCtrlVars.crypto_en;
		tx_buf[6] = 0;
		tx_buf[7]  = 0x16;///
		Communication_Effect_Send(tx_buf, 8);
	}
	else
	{
	    tx_buf[0] = 0xa5;
	    tx_buf[1] = 0x5a;
		tx_buf[2] = 0xFF;
		tx_buf[3] = 3;
		tx_buf[4] = 1;//index1	
		if(gCtrlVars.password != TmpData)
		{	   
			tx_buf[5] = 0;///passwrod err
		}
		else
		{
		    tx_buf[5] = 1;///passwrod ok		
		}
		tx_buf[7] = 0x16;
		Communication_Effect_Send(tx_buf, 8);
	}	

	
}

#if CFG_AUDIO_EFFECT_NS_2MIC_EN
void Communication_Effect_NS2Mic(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ns2micUnit *p = (ns2micUnit *)addr;
	uint16_t TmpData = 0;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[4] = 0xF0;
		memcpy(&tx_buf[5], &p->enable, 2);
		tx_buf[7] = 0x2;//????
		tx_buf[8] = sizeof(ns_aec_param);//???????
		memcpy(&tx_buf[9], ns_aec_param, tx_buf[8]);
		tx_buf[9+tx_buf[8]] = 0x02;//???????
		tx_buf[9+tx_buf[8]+1] = 0x0;
		tx_buf[9+tx_buf[8]+2] = 0x0;
		tx_buf[9+tx_buf[8]+3] = 0x5;
		tx_buf[9+tx_buf[8]+4] = 0x0;
		memcpy(&tx_buf[9+tx_buf[8]+5], &p->ns_level, 2);

		tx_buf[16+tx_buf[8]]  = sizeof(micr_number);
		memcpy(&tx_buf[17+tx_buf[8]], micr_number, tx_buf[16+tx_buf[8]]);
		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]]   = 0x2;//???????
		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+1] = 0x1;
		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+2] = 0x0;
		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+3] = 0x2;
		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+4] = 0x0;
		memcpy(&tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+5], &p->mic_num, 2);

		tx_buf[17+tx_buf[8]+tx_buf[16+tx_buf[8]]+7] = 0x16;
		tx_buf[3] = 17+tx_buf[8]+tx_buf[16+tx_buf[8]]+6-4+1;
		Communication_Effect_Send(tx_buf, 17+tx_buf[8]+tx_buf[16+tx_buf[8]]+8);
	}
	else//set
	{
		switch(buf[0])//??????
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectNs2MicInit(p);
						TmpData = p->enable;
					}
				}

				p->enable = TmpData;
				if(p->mic_num == 2)
				{
					if(p->bf_ct == NULL || p->aec1_ct == NULL || p->aec2_ct == NULL) p->enable = 0;
					else		p->enable = p->enable;
				}
				else
				{
					if(p->aec1_ct == NULL) p->enable = 0;
					else p->enable = p->enable;
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_NS_2MIC);
				break;

			case 1:
				memcpy(&p->ns_level, &buf[1], 2);
				if(p->enable)
				{
					AudioEffectNs2MicInit(p);
				}
				break;

			case 2:
				memcpy(&p->mic_num, &buf[1], 2);
				if(p->enable)
				{
					AudioEffectsDeInit();
					AudioEffectsInit();
				}
				break;

			case 0xf0:
				memcpy(&TmpData, &buf[1], 2);
				memcpy(&p->ns_level, &buf[buf[4]+5+5], 2);
				memcpy(&p->mic_num, &buf[buf[4]+6+7+buf[buf[4]+5+7]+5], 2);
				if(!p->enable)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectNs2MicInit(p);
						TmpData = p->enable;
					}
				}
				p->enable = TmpData;
				#if 0
				if(p->mic_num == 2)
				{
					if(p->bf_ct == NULL || p->aec1_ct == NULL || p->aec2_ct == NULL) p->enable = 0;
					else p->enable = p->enable;
				}

				else
				{
					if(p->aec1_ct == NULL) p->enable = 0;
					else	p->enable = p->enable;
				}

				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_NS_2MIC);
				#endif
				break;
			default:
				break;
		}
	}
}
#endif
void Communication_Effect_GainControl(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	GainControlUnit *p = (GainControlUnit *)addr;
	uint16_t TmpData=0;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 1 + 3*2;//1 + len * sizeof(int16);
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->mute, 2);
		memcpy(&tx_buf[9], &p->gain, 2);

		tx_buf[11] = 0x16;
		Communication_Effect_Send(tx_buf, 12);
	}
	else//set
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&p->enable, &buf[1], 2);
				break;

			case 1:
				memcpy(&p->mute, &buf[1], 2);
				break;

			case 2:
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 0x3fff? 0x3fff : TmpData;
				p->gain = TmpData;
				break;

			case 0xff:
			    memcpy(&TmpData,&buf[1], 2);
			    p->enable = TmpData;
				
		        memcpy(&TmpData, &buf[3],2);
				p->mute = TmpData;
			
		        memcpy(&TmpData, &buf[5],2);
				p->gain = TmpData;
				
				break;
			default:
				break;
		}
	  }
}

void Comm_Effect_AutoTune(AutoTuneUnit *p, uint8_t *buf)
{
	uint16_t TmpData;
	uint16_t i;
	AutoTuneUnit *addr = p;

	switch(buf[0])//2?��y??
	{
		case 0:
			memcpy(&TmpData, &buf[1], 2);
			 
			if(!p->enable)
			{
				p->enable = TmpData;
				if(p->enable)
				{
					AudioEffectAutoTuneInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					TmpData = p->enable;
				}					
			}
			
			p->enable = TmpData;
			
            if(p->ct == NULL) p->enable = 0;
			if(!p->enable) mv_ram_free((uint32_t)addr, EFF_AUTO_TUNE);
			break;
	
		case 1:
			memcpy(&TmpData, &buf[1], 2);
			for(i = 0; i < 13; i++)
			{
				if(buf[1] == AutoTuneKeyTbl[i]) 
				{
					if(TmpData != p->key)
					{
						p->key = TmpData;
						AudioEffectAutoTuneInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					}
					break;
				}
			}
			break;
	
		case 2:
			memcpy(&TmpData, &buf[1], 2);
			for(i = 0; i < 3; i++)
			{
				if(buf[1] == AutoTuneSnapTbl[i]) 
				{
					p->snap_mode = TmpData;
					break;
				}
			}
			break;
			
		case 3:
			memcpy(&TmpData, &buf[1], 2);
			if(TmpData>2) TmpData = 2;
			p->pitch_accuracy = TmpData;
			break;
			
		default:
			break;
	}

}

void Communication_Effect_AutoTune(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	AutoTuneUnit *p = (AutoTuneUnit *)addr;

	uint32_t i,k;
    memset(tx_buf, 0, sizeof(tx_buf));
	if(len == 0)//ask
	{
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 1 + 4*2;
		tx_buf[4] = 0xff;
		
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->key, 2);
		memcpy(&tx_buf[9], &p->snap_mode, 2);
        memcpy(&tx_buf[11], &p->pitch_accuracy, 2);
		tx_buf[13] = 0x16;
		Communication_Effect_Send(tx_buf, 14);
	}
	else//set
	{
		switch(buf[0])//2?��y??
		{
			case 0xff:
				buf++;
				for(i = 0; i < 4; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}

					Comm_Effect_AutoTune(p,&cbuf[0]);

					buf += 2;
				}
				break;
			default:
				Comm_Effect_AutoTune(p,buf);
				break;
		}
	}
}

void Communication_Effect_PitchShifter(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	PitchShifterUnit *p = (PitchShifterUnit *)addr;
	uint16_t TmpData16;
	int16_t TmpDataS16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 1 + 2*2;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->semitone_steps, 2);

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else//set
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectPitchShifterInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				
				p->enable = TmpData16;
				
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PITCH);
				break;

			case 1:
				memcpy(&TmpDataS16, &buf[1], 2);
				TmpDataS16 = TmpDataS16 > 120? 120:TmpDataS16;
				TmpDataS16 = TmpDataS16 < -120? -120:TmpDataS16;
				if(p->semitone_steps != TmpDataS16)
				{
					p->semitone_steps = TmpDataS16;
					AudioEffectPitchShifterConfig(p);
				}
				break;

			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				memcpy(&TmpDataS16, &buf[3], 2);
				TmpDataS16 = TmpDataS16 > 120? 120:TmpDataS16;
				TmpDataS16 = TmpDataS16 < -120? -120:TmpDataS16;
				
				if(p->enable != TmpData16)
				{
					if(!p->enable)
					{
						p->enable = TmpData16;
						AudioEffectPitchShifterInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}
					p->enable = TmpData16;
				}
				if(p->semitone_steps != TmpDataS16)
				{
    				if(p->enable)
    				{
    					p->semitone_steps = TmpDataS16;
    					AudioEffectPitchShifterConfig(p);
    				}
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PITCH);
				break;
			default:
				break;
		}
	}
}

void Communication_Effect_PitchShifterPro(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	PitchShifterProUnit *p = (PitchShifterProUnit *)addr;
	uint16_t TmpData16;
	int16_t TmpDataS16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 1 + 2*2;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->semitone_steps, 2);

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else//set
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectPitchShifterProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				
				p->enable = TmpData16;
				
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PITCH_PRO);
				break;

			case 1:
				memcpy(&TmpDataS16, &buf[1], 2);
				TmpDataS16 = TmpDataS16 > 120? 120:TmpDataS16;
				TmpDataS16 = TmpDataS16 < -120? -120:TmpDataS16;
				if(p->semitone_steps != TmpDataS16)
				{
					p->semitone_steps = TmpDataS16;
					AudioEffectPitchShifterProConfig(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				memcpy(&TmpDataS16, &buf[3], 2);
				TmpDataS16 = TmpDataS16 > 120? 120:TmpDataS16;
				TmpDataS16 = TmpDataS16 < -120? -120:TmpDataS16;
				
				if(p->enable != TmpData16)
				{
					if(!p->enable)
					{
						p->enable = TmpData16;
						AudioEffectPitchShifterProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}
					p->enable = TmpData16;
				}
				if(p->semitone_steps != TmpDataS16)
				{
    				if(p->enable)
    				{
    					p->semitone_steps = TmpDataS16;
						AudioEffectPitchShifterProConfig(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
    				}
				}
				 if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PITCH_PRO);
				break;
			default:
				break;
		}
	}
}

void Comm_Effect_Reverb(ReverbUnit *p, uint8_t * buf)
{
	int16_t TmpData16;
	//uint16_t i;
	ReverbUnit *addr = p;

	switch(buf[0])//2?��y??
	{
		case 0:
			memcpy(&TmpData16, &buf[1], 2);
			if(!p->enable)
			{
				p->enable = TmpData16;
				
				if(p->enable)
				{
					AudioEffectReverbInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					TmpData16 = p->enable;
				}				
			}
			p->enable = TmpData16;
			if(p->ct == NULL) p->enable = 0;
			if(!p->enable) mv_ram_free((uint32_t)addr, EFF_REVERB);
			break;
	
		case 1:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 200)
			{
				TmpData16 = 200;
			}
			if(p->dry_scale != TmpData16 )
			{
				p->dry_scale = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
	
		case 2:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 300)
			{
				TmpData16 = 300;
			}
			if(p->wet_scale != TmpData16)
			{
				p->wet_scale = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
	
		case 3:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 100)
			{
				TmpData16 = 100;
			}
			if(p->width_scale != TmpData16)
			{
				p->width_scale = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
	
		case 4:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 100)
			{
				TmpData16 = 100;
			}
			if(p->roomsize_scale != TmpData16)
			{
				p->roomsize_scale = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
	
		case 5:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 100)
			{
				TmpData16 = 100;
			}
			if( p->damping_scale != TmpData16)
			{
				p->damping_scale = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
	
		case 6:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 1)
			{
				TmpData16 = 1;
			}
			if(p->mono != TmpData16)
			{
				p->mono = TmpData16;
				AudioEffectReverbConfig(p);
			}
			break;
		}
}

void Communication_Effect_Reverb(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ReverbUnit *p = (ReverbUnit *)addr;
	int16_t TmpData16;
	uint16_t i,k;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 7 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->dry_scale, 2);
		memcpy(&tx_buf[9], &p->wet_scale,2);
		memcpy(&tx_buf[11], &p->width_scale, 2);
		memcpy(&tx_buf[13], &p->roomsize_scale, 2);
		memcpy(&tx_buf[15], &p->damping_scale, 2);
		memcpy(&tx_buf[17], &p->mono, 2);


		tx_buf[5+7*2] = 0x16;
		Communication_Effect_Send(tx_buf, 7*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0xff:
				buf++;
				for(i = 0; i < 7; i++)
				{
					cbuf[0] = i;////id

					for(k = 0; k < 2; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}
					Comm_Effect_Reverb(p,&cbuf[0]);

					buf += 2;
				}
				break;				
			default:
				Comm_Effect_Reverb(p,buf);
				break;
		}
	}
}

void Communication_Effect_SilenceDector(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	SilenceDetectorUnit *p = (SilenceDetectorUnit *)addr;
	uint16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] =2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->level, 2);

		tx_buf[5 + 2 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectSilenceDectorInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_SILENCE_DETOR);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_ThreeD(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ThreeDUnit *p = (ThreeDUnit *)addr;
	int16_t TmpData16;
	
	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->intensity, 2);

		tx_buf[5 + 2 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectThreeDInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_THREED);
				break;
			case 1:				
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->intensity != TmpData16)
				{
					p->intensity = TmpData16;
					AudioEffectThreeDInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
			case 0xff:
	
				memcpy(&TmpData16, &buf[1], 2);
			    p->enable = TmpData16;
			
			    memcpy(&TmpData16, &buf[3], 2);
				p->intensity = TmpData16;
				
				if(p->enable)
				{
					AudioEffectThreeDInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_THREED);
				break;
			default:
				break;
		}
	}

}
void Communication_Effect_ThreeDPlus(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_MUSIC_3D_PLUS_EN
	ThreeDPlusUnit *p = (ThreeDPlusUnit *)addr;
	int16_t TmpData16;
	int16_t TmpDataS16;
	
	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->intensity, 2);
		tx_buf[5 + 2 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectThreeDPlusInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						if(p->enable)
						{
							IsEffectChange = 1;				
						}
					}
					else
					{
						IsEffectChange = 1;
					}
				}
				break;
			case 1:				
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->intensity != TmpData16)
				{
					p->intensity = TmpData16;
					AudioEffectThreeDPlusInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
			    memcpy(&TmpDataS16, &buf[3], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectThreeDPlusInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						if(p->enable)
						{
							IsEffectChange = 1;				
						}
					}
					else
					{
						IsEffectChange = 1;
					}
				}
				if(p->intensity != TmpDataS16)
				{
					p->intensity = TmpDataS16;
    				if(p->enable)
    				{
						AudioEffectThreeDPlusInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
    				}
				}
				break;
			default:
				break;
		}
	}
#endif
}

void Communication_Effect_VB(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VBUnit *p = (VBUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 4 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->f_cut, 2);
		memcpy(&tx_buf[9], &p->intensity, 2);
		memcpy(&tx_buf[11], &p->enhanced, 2);

		tx_buf[5 + 4 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 4 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					
					if(p->enable)
					{
						AudioEffectVBInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VB);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 300)
				{
					TmpData16 = 300;
				}
				else if(TmpData16 < 30)
				{
					TmpData16 = 30;
				}
				if(p->f_cut != TmpData16)
				{
					p->f_cut = TmpData16;
					AudioEffectVBInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
		    case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->intensity != TmpData16)
				{
					p->intensity = TmpData16;
					//AudioEffectVBInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
		    case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 1)
				{
					TmpData16 = 1;
				}
				if( p->enhanced != TmpData16)
				{
					p->enhanced = TmpData16;
					//AudioEffectVBInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				p->f_cut = TmpData16;
				
			    memcpy(&TmpData16, &buf[5], 2);
				p->intensity = TmpData16;
				
			    memcpy(&TmpData16, &buf[7], 2);
				p->enhanced = TmpData16;
				
				if(p->enable)
				{
					AudioEffectVBInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VB);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_VBSurround(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VBSurrounddUnit *p = (VBSurrounddUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 4 * 2 + 1;
		tx_buf[4] = 0xff;

		memcpy(&tx_buf[5], &p->enable, 2);

		tx_buf[6] = 0x16;
		Communication_Effect_Send(tx_buf, 7);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:

				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectVBSurroundInit(p,0, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VB_SURROUND);
				break;
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;

			   if(p->enable)
				{
				   AudioEffectVBSurroundInit(p, 0, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VB_SURROUND);
				break;
			default:
				break;
		}
	}

}


void Communication_Effect_VBClassic(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VBClassicUnit *p = (VBClassicUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 3 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->f_cut, 2);
		memcpy(&tx_buf[9], &p->intensity, 2);

		tx_buf[5 + 3 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 3 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					
					if(p->enable)
					{
						AudioEffectVBClassicInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VBCLASSIC);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 300)
				{
					TmpData16 = 300;
				}
				else if(TmpData16 < 30)
				{
					TmpData16 = 30;
				}
				if(p->f_cut != TmpData16)
				{
					p->f_cut = TmpData16;
					AudioEffectVBClassicInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
		    case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->intensity != TmpData16)
				{
					p->intensity = TmpData16;
					AudioEffectVBClassicInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				p->f_cut = TmpData16;
				
			    memcpy(&TmpData16, &buf[5], 2);
				p->intensity = TmpData16;
				
				if(p->enable)
				{
					AudioEffectVBClassicInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VBCLASSIC);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_StereoWindener(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	StereoWindenUnit *p = (StereoWindenUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->shaping, 2);

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:			
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					
					if(p->enable)
					{
						AudioEffectStereoWidenerInit(p,gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_STEREO_WIDEN);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 1)
				{
					TmpData16 = 1;
				}
				p->shaping  = TmpData16;
				if(p->enable)
				{
					AudioEffectStereoWidenerInit(p,gCtrlVars.sample_rate);
				}
				break;

			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;

				memcpy(&TmpData16, &buf[3], 2);
				p->shaping = TmpData16;

				if(p->enable)
				{
					AudioEffectStereoWidenerInit(p,gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_STEREO_WIDEN);
				break;
			default:
				break;
		}
	}
#endif
}

void Communication_Effect_Delay(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	PcmDelayUnit *p = (PcmDelayUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 4 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->delay, 2);
		memcpy(&tx_buf[9], &p->max_delay, 2);
		memcpy(&tx_buf[11], &p->high_quality, 2);

		tx_buf[5 + 2 * 4] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 4);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					
					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
						if(p->delay_samples != p->max_delay_samples)
				    	{
				    		//p->max_delay_samples = p->delay_samples;
				    		AudioEffectsDeInit();
							AudioEffectsInit();
				    	}
						else
						{
							AudioEffectPcmDelayInit(p,gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);		
						}
						TmpData16 = p->enable;
					}
				}
                if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PCM_DELAY);
				break;

			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->delay != TmpData16)
				{
					p->delay = TmpData16;
					
					if(p->delay > p->max_delay)
					{
						p->delay = p->max_delay;
					}

					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;

				}
				break;
				
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->max_delay != TmpData16)
				{
					p->max_delay = TmpData16;
					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
			    		AudioEffectsDeInit();
						AudioEffectsInit();
					}
				}
				break;
				
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->high_quality != TmpData16)
				{					
					p->high_quality = TmpData16;

					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}
					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
			    		AudioEffectsDeInit();
						AudioEffectsInit();
					}
				}
				break;
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				p->delay = TmpData16;					

				memcpy(&TmpData16, &buf[5], 2);
				p->max_delay = TmpData16;
				
				memcpy(&TmpData16, &buf[7], 2);
				p->high_quality = TmpData16;								

				if(p->high_quality)
				{
					if(p->max_delay > 1000)
					{
						p->max_delay = 1000;
					}
				}
				else
				{
					if(p->max_delay > 3000)
					{
						p->max_delay = 3000;
					}
				}
				p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
				p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
				p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;				
				
				if(p->enable)
				{
					AudioEffectPcmDelayInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PCM_DELAY);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_HarmonicExciter(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ExciterUnit *p = (ExciterUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 4 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->f_cut, 2);
		memcpy(&tx_buf[9], &p->dry, 2);
		memcpy(&tx_buf[11], &p->wet, 2);

		tx_buf[5 + 2 * 4] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 4);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					
					if(p->enable)
					{
						AudioEffectExciterInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EXCITER);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 10000)
				{
					TmpData16 = 1000;
				}
				if (TmpData16 < 300)
				{
					TmpData16 = 300;
				}
				if(p->f_cut != TmpData16)
				{
					p->f_cut = TmpData16;
					AudioEffectExciterInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				break;	
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->dry != TmpData16)
				{
					p->dry = TmpData16;
				}
				break;	
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 80;
				}
				if(p->wet != TmpData16)
				{
					p->wet = TmpData16;
				}
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				p->f_cut = TmpData16;	

				memcpy(&TmpData16, &buf[5], 2);
				p->dry = TmpData16;	

				memcpy(&TmpData16, &buf[7], 2);
				p->wet = TmpData16;	
				
				if(p->enable)
				{
					AudioEffectExciterInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EXCITER);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_Vocal_Cut(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VocalCutUnit *p = (VocalCutUnit *)addr;
	uint16_t TmpData16;


	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->wetdrymix, 2);

		tx_buf[5 + 2 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectVocalCutInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOCALCUT);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				p->wetdrymix = TmpData16;
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				p->wetdrymix = TmpData16;				
				
				if(p->enable)
				{
					AudioEffectVocalCutInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOCALCUT);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_Vocal_Remove(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VocalRemoveUnit *p = (VocalRemoveUnit *)addr;
	uint16_t TmpData16;


	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 3 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->lower_freq, 2);
		memcpy(&tx_buf[9], &p->higher_freq, 2);

		tx_buf[5 + 2 * 3] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 3);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectVocalRemoveInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOCALREMOVE);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 20000)
				{
					TmpData16 = 200;
				}
				p->lower_freq = TmpData16;
				break;			
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 20000)
				{
					TmpData16 = 15000;
				}
				p->higher_freq = TmpData16;
				break;		
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				if(TmpData16 > 20000)
				{
					TmpData16 = 200;
				}
				p->lower_freq = TmpData16;

				memcpy(&TmpData16, &buf[5], 2);
				if(TmpData16 > 20000)
				{
					TmpData16 = 15000;
				}
				p->higher_freq = TmpData16;
				
				if(p->enable)
				{
					AudioEffectVocalRemoveInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOCALREMOVE);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_Chorus(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ChorusUnit *p = (ChorusUnit *)addr;
	uint16_t TmpData16;


	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 7 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->delay_length, 2);
		memcpy(&tx_buf[9], &p->mod_depth, 2);		
		memcpy(&tx_buf[11], &p->mod_rate, 2);
		memcpy(&tx_buf[13], &p->feedback, 2);
		memcpy(&tx_buf[15], &p->dry, 2);
        memcpy(&tx_buf[17], &p->wet, 2);
		tx_buf[5 + 2 * 7] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 7);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectChorusInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_CHORUS);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 25)
				{
					TmpData16 = 13;
				}
				p->delay_length = TmpData16;
				break;			
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > p->delay_length)
				{
					TmpData16 = p->delay_length;
				}
				p->mod_depth = TmpData16;
				break;		
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 1000)
				{
					TmpData16 = 1000;
				}
				p->mod_rate = TmpData16;
				break;
			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 50)
				{
					TmpData16 = 30;
				}
				p->feedback = TmpData16;
				break;			
			case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 90;
				}
				p->dry = TmpData16;
				break;		
			case 6:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 60;
				}
				p->wet = TmpData16;
				break;		
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				if(TmpData16 > 25)
				{
					TmpData16 = 13;
				}
				p->delay_length = TmpData16;

				memcpy(&TmpData16, &buf[5], 2);
				if(TmpData16 > 24)
				{
					TmpData16 = 3;
				}
				p->mod_depth = TmpData16;

				memcpy(&TmpData16, &buf[7], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 10;
				}
				p->mod_rate = TmpData16;

				memcpy(&TmpData16, &buf[9], 2);
				if(TmpData16 > 50)
				{
					TmpData16 = 30;
				}
				p->feedback = TmpData16;

				memcpy(&TmpData16, &buf[11], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 90;
				}
				p->dry = TmpData16;

				memcpy(&TmpData16, &buf[13], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 60;
				}
				p->wet = TmpData16;
				
				if(p->enable)
				{
					AudioEffectChorusInit(p,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_CHORUS);
				break;
			default:
				break;
		}
	}

}

void Communication_Effect_Phase(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	PhaseControlUnit *p = (PhaseControlUnit *)addr;
	uint16_t TmpData16;


	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->phase_difference, 2);

		tx_buf[5 + 2 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 2 * 2);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&p->enable, &buf[1], 2);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 1)
				{
					TmpData16 = 0;
				}
				p->phase_difference = TmpData16;
				break;	
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;
			
				memcpy(&TmpData16, &buf[3], 2);
				if(TmpData16 > 1)
				{
					TmpData16 = 0;
				}
				p->phase_difference = TmpData16;				
				break;
			default:
				break;
		}
	}
}

void Communication_Effect_PlateReverb(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	PlateReverbUnit *p = (PlateReverbUnit *)addr;
	uint16_t TmpData16;
	int16_t TmpDataS16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 8 * 2 + 1;
		tx_buf[4] = 0xff;
	
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->highcut_freq, 2);
		memcpy(&tx_buf[9], &p->modulation_en, 2);
		memcpy(&tx_buf[11], &p->predelay, 2);
		memcpy(&tx_buf[13], &p->diffusion, 2);
		memcpy(&tx_buf[15], &p->decay, 2);
		memcpy(&tx_buf[17], &p->damping, 2);
		memcpy(&tx_buf[19], &p->wetdrymix, 2);


		tx_buf[5+8*2] = 0x16;
		Communication_Effect_Send(tx_buf, 8*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(!p->enable)
				{
					 p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectPlateReverbInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData16 = p->enable;
					}				
				}
				 p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PLATE_REVERB);
				break;

			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > gCtrlVars.sample_rate/2)
				{
					TmpData16 = gCtrlVars.sample_rate/2;
				}
				if(p->highcut_freq != TmpData16)
				{
					p->highcut_freq = TmpData16;
					AudioEffectPlateReverbInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 2:
				memcpy(&TmpDataS16, &buf[1], 2);
				if(TmpDataS16 > 1)
				{
					TmpDataS16 = 1;
				}
				if(TmpDataS16 < 0)
				{
					TmpData16 = 0;
				}				
				if(p->modulation_en != TmpDataS16)
				{
					p->modulation_en = TmpDataS16;
					AudioEffectPlateReverbInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 4410)
				{
					TmpData16 = 4410;
				}
				if(p->predelay != TmpData16)
				{
					p->predelay = TmpData16;
					AudioEffectPlateReverbConfig(p);
				}
				break;

			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->diffusion != TmpData16)
				{
					p->diffusion = TmpData16;
					AudioEffectPlateReverbConfig(p);
				}
				break;

			case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->decay != TmpData16)
				{
					p->decay = TmpData16;
					AudioEffectPlateReverbConfig(p);
				}
				break;

			case 6:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 10000)
				{
					TmpData16 = 10000;
				}
				if(p->damping != TmpData16)
				{
					p->damping = TmpData16;
					AudioEffectPlateReverbConfig(p);
				}
				break;

			case 7:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->wetdrymix != TmpData16)
				{
					p->wetdrymix = TmpData16;
					AudioEffectPlateReverbConfig(p);
				}
				break;
				
			case 0xff:
				
				memcpy(&TmpDataS16, &buf[1], 2);
				p->enable = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[3], 2);
				p->highcut_freq = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[5], 2);
				p->modulation_en = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[7], 2);
				p->predelay = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[9], 2);
				p->diffusion = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[11], 2);
				p->decay = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[13], 2);
				p->damping = TmpDataS16;
				
				memcpy(&TmpDataS16, &buf[15], 2);
				p->wetdrymix = TmpDataS16;

				if(p->enable)
				{
					AudioEffectPlateReverbInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					AudioEffectPlateReverbConfig(p);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PLATE_REVERB);
				break;
			default:
				break;
		}
	}
}

void Comm_Effect_ReverbPro(ReverbProUnit *p, uint8_t *buf)
{
	int16_t TmpDataS16;

    switch(buf[0])
    	{
          case 0:
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 if(!p->enable)
        	 {
        		 p->enable = TmpDataS16;
        		 
        		 if(p->enable)
        		 {
        			 AudioEffectReverbProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
        			 TmpDataS16 = p->enable;
        		 }			 
        	 }
        	 p->enable = TmpDataS16;
        	 if(!p->enable) mv_ram_free((uint32_t)p, EFF_REVERB_PRO);
        	 break;
        
         case 1://dry -70 to +10db
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->dry = TmpDataS16;
        	 break;
        
         case 2://wet -70 to +10dbmemcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->wet = TmpDataS16;
        	 break;
        
         case 3://erwet -70 to +10dbmemcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->erwet = TmpDataS16;
        	 break;
        
         case 4://erfactor 50 to 250%memcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	  p->erfactor = TmpDataS16;
        	 break;
        
         case 5://erwitdh -100 to 100%memcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->erwidth = TmpDataS16;
        	 break;
        
         case 6://ertolate 0 to 100%memcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->ertolate = TmpDataS16;
        	 break;
        
         case 7://rt60 100 to 15000msmemcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	  p->rt60 = TmpDataS16;
        	 break;
         
         case 8://delay 0 to 100msmemcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->delay = TmpDataS16;
        	 break;
         case 9://width 0 to 100%memcpy
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->width = TmpDataS16;
        	 break;
         case 10:////wander 10 to 60%
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->wander = TmpDataS16;
        	 break;
         case 11://spin 0 to 1000%
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->spin = TmpDataS16;
        	 break;
         case 12://inputlpf 200hz to 18000hz
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->inputlpf = TmpDataS16;
        	 break;
         case 13:////damplpf 200hz to 18000hz
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->damplpf = TmpDataS16;
        	 break;
         case 14:////basslpf 50hz to 1050hz
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->basslpf = TmpDataS16;
        	 break;
         case 15:////bassb 0 to 50%
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->bassb = TmpDataS16;
        	 break;
        case 16:////outputlpf 200hz to 18000hz
        	 memcpy(&TmpDataS16, &buf[1], 2);
        	 p->outputlpf = TmpDataS16;
        	 break;
    	}
}

void Communication_Effect_ReverbPro(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ReverbProUnit *p = (ReverbProUnit *)addr;
	uint16_t i,k;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 17 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5],  &p->enable, 2);
		memcpy(&tx_buf[7],  &p->dry, 2);
		memcpy(&tx_buf[9],  &p->wet, 2);
		memcpy(&tx_buf[11], &p->erwet, 2);
		memcpy(&tx_buf[13], &p->erfactor, 2);
		memcpy(&tx_buf[15], &p->erwidth, 2);
		memcpy(&tx_buf[17], &p->ertolate, 2);
		memcpy(&tx_buf[19], &p->rt60, 2);
		memcpy(&tx_buf[21], &p->delay, 2);
		memcpy(&tx_buf[23], &p->width, 2);
		memcpy(&tx_buf[25], &p->wander, 2);
		memcpy(&tx_buf[27], &p->spin, 2);
		memcpy(&tx_buf[29], &p->inputlpf, 2);
		memcpy(&tx_buf[31], &p->damplpf, 2);
		memcpy(&tx_buf[33], &p->basslpf, 2);
		memcpy(&tx_buf[35], &p->bassb, 2);
		memcpy(&tx_buf[37], &p->outputlpf, 2);

		tx_buf[5 + 17 * 2] = 0x16;
		Communication_Effect_Send(tx_buf, 6 + 17 * 2);
	}
	else
	{
		switch(buf[0])//
		{

			case 0xff:
					buf++;
					for(i = 0; i < 17; i++)
					{
						cbuf[0] = i;////id
				
						for(k = 0; k < 2; k++)
						{
							cbuf[ k + 1] = (uint8_t)buf[k];
						}
				
						Comm_Effect_ReverbPro(p,&cbuf[0]);
				
						buf += 2;
					}
					break;
				default:
					Comm_Effect_ReverbPro(p,buf);
					break;

		}

		AudioEffectReverProbConfig(p,gCtrlVars.sample_rate);
	}
}

void Communication_Effect_PingPong(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{

#if CFG_AUDIO_EFFECT_PINGPONG_EN
	PingPongUnit *p = (PingPongUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 6 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->attenuation, 2);
		memcpy(&tx_buf[9], &p->delay, 2);
		memcpy(&tx_buf[11], &p->high_quality, 2);
		memcpy(&tx_buf[13], &p->wetdrymix, 2);
        memcpy(&tx_buf[15], &p->max_delay, 2);
		tx_buf[5+6*2] = 0x16;
		Communication_Effect_Send(tx_buf, 6*2 + 6);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	

					if(p->enable)
					{
						if(p->delay_samples != p->max_delay_samples)
				    	{
				    		//p->max_delay_samples = p->delay_samples;
				    		AudioEffectsDeInit();
							AudioEffectsInit();
				    	}
						else
						{
							AudioEffectPingPongInit(p,gCtrlVars.sample_rate);
						}
						TmpData16 = p->enable;
					}
				}
                if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PINGPONG);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);

				TmpData16 = TmpData16 == 0? 1 : TmpData16;

				if(p->attenuation != TmpData16)
				{
					p->attenuation = TmpData16;
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->delay != TmpData16)
				{
					p->delay = TmpData16;
					
					if(p->delay > p->max_delay)
					{
						p->delay = p->max_delay;
					}

					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;
				}
				break;	
				
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->high_quality != TmpData16)
				{					
					p->high_quality = TmpData16;

					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}
					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
			    		AudioEffectsDeInit();
						AudioEffectsInit();
					}
				}
				break;
				
			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				p->wetdrymix = TmpData16;
				break;
				
			case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->max_delay != TmpData16)
				{
					p->max_delay = TmpData16;
					if(p->high_quality)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
			    		AudioEffectsDeInit();
						AudioEffectsInit();
					}
				}
				break;
				
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16;

				memcpy(&TmpData16, &buf[3], 2);
				p->attenuation = TmpData16;

				memcpy(&TmpData16, &buf[5], 2);
				p->delay = TmpData16;

				memcpy(&TmpData16, &buf[7], 2);
				p->high_quality = TmpData16;

				memcpy(&TmpData16, &buf[9], 2);
				p->wetdrymix = TmpData16;

				memcpy(&TmpData16, &buf[5], 2);
				p->max_delay = TmpData16;

				if(p->high_quality)
				{
					if(p->max_delay > 1000)
					{
						p->max_delay = 1000;
					}
				}
				else
				{
					if(p->max_delay > 3000)
					{
						p->max_delay = 3000;
					}
				}
				p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
				p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
				p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;
				
				if(p->enable)
				{
					AudioEffectPingPongInit(p,gCtrlVars.sample_rate);
				}
				break;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_PINGPONG);
			default:
				break;
		}
	}
#endif

}

void Communication_Effect_Flanger(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_FLANGER_EN
	FlangerUnit *p = (FlangerUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 7 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->delay_length, 2);
		memcpy(&tx_buf[9], &p->mod_depth, 2);
		memcpy(&tx_buf[11], &p->mod_rate, 2);
		memcpy(&tx_buf[13], &p->feedback, 2);
		memcpy(&tx_buf[15], &p->dry, 2);
		memcpy(&tx_buf[17], &p->wet, 2);

		tx_buf[19] = 0x16;
		Communication_Effect_Send(tx_buf, 20);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectFlangerInit(p,  gCtrlVars.sample_rate);
					}
				}
                if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FLANGER);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->delay_length != TmpData16)
				{
					if((TmpData16 > 15) || (TmpData16 < 1))
					{
						TmpData16 = 1;
					}
					p->delay_length = TmpData16;
					if(p->enable)
					{
						AudioEffectFlangerInit(p,  gCtrlVars.sample_rate);
					}
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->mod_depth != TmpData16)
				{
					if(TmpData16 > p->delay_length)
					{
						TmpData16 = p->delay_length;
					}
					p->mod_depth = TmpData16;
					if(p->enable)
					{
						AudioEffectFlangerInit(p,  gCtrlVars.sample_rate);
					}
				}
				break;
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->mod_rate != TmpData16)
				{
					if(TmpData16 > 1000)
					{
						TmpData16 = 1000;
					}
					p->mod_rate = TmpData16;
					if(p->enable)
					{
						AudioEffectFlangerInit(p,  gCtrlVars.sample_rate);
					}
				}
				break;

			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->feedback != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->feedback = TmpData16;
				}
				break;
			case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->dry != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->dry = TmpData16;
				}
			case 6:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->wet != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->wet = TmpData16;
				}
				break;

			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->delay_length, &buf[3], 2);
             	if((p->delay_length > 15) || (p->delay_length < 1))
				 {
				    p->delay_length = 1;
				 }

             	memcpy(&p->mod_depth, &buf[5], 2);
				if(p->mod_depth > p->delay_length)
				{
					p->mod_depth = p->delay_length;
				}

				memcpy(&p->mod_rate, &buf[7], 2);
			    if(p->mod_rate > 1000)
				 {
				   p->mod_rate = 1000;
				 }

			    memcpy(&p->feedback, &buf[9], 2);
				if(p->feedback > 100)
				 {
					 p->feedback = 100;
				 }

				memcpy(&p->dry, &buf[11], 2);
			   if(p->dry > 100)
				 {
					p->dry = 100;
				 }

			   memcpy(&p->wet, &buf[13], 2);
				if(p->wet >100)
				{
					p->wet = 100;
				}

				if(p->enable)
				{
					AudioEffectFlangerInit(p,  gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FLANGER);
				break;
			default:
				break;
		}
	}
#endif

}


void Communication_Effect_Overdrive(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	OverdriveUnit *p = (OverdriveUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->threshold_compression, 2);
		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectOverdriveInit(p,  gCtrlVars.sample_rate);
					}
				}
                if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_OVERDRIVER);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->threshold_compression != TmpData16)
				{
					if((TmpData16 > 10923) || (TmpData16 < 4096))
					{
						TmpData16 = 10923;
					}
					p->threshold_compression = TmpData16;
					if(p->enable)
					{
						AudioEffectOverdriveInit(p,  gCtrlVars.sample_rate);
					}
				}
				break;
			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->threshold_compression, &buf[3], 2);
             	if((p->threshold_compression > 10923) || (p->threshold_compression < 4096))
				 {
				    p->threshold_compression = 10923;
				 }

				if(p->enable)
				{
					AudioEffectOverdriveInit(p,  gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_OVERDRIVER);
				break;
			default:
				break;
		}
	}
#endif

}

void Communication_Effect_OverdrivePoly(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_OVERDRIVER_POLY_EN
	OverdrivePolyUnit *p = (OverdrivePolyUnit *)addr;
	uint16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 3 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->gain, 2);
		memcpy(&tx_buf[9], &p->out_level, 2);
		tx_buf[11] = 0x16;
		Communication_Effect_Send(tx_buf, 12);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectOverdrivePolyInit(p,  gCtrlVars.sample_rate);
					}
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_OVERDRIVER_POLY);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->gain != TmpData16)
				{
					if(TmpData16 > 48)
					{
						TmpData16 = 48;
					}
					p->gain = TmpData16;

				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->out_level != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->out_level = TmpData16;
				}
				break;
			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->gain, &buf[3], 2);
				if(p->gain > 48)
				 {
					p->gain = 48;
				 }
				memcpy(&p->out_level, &buf[5], 2);
				if(p->out_level > 100)
				 {
					p->out_level = 100;
				 }

				if(p->enable)
				{
					AudioEffectOverdrivePolyInit(p,  gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_OVERDRIVER_POLY);
				break;
			default:
				break;
		}
	}
#endif

}

void Communication_Effect_Distortion(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_DISTORTION_EN
	DistortionUnit *p = (DistortionUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 4 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->gain, 2);
		memcpy(&tx_buf[9], &p->dry, 2);
		memcpy(&tx_buf[11], &p->wet, 2);

		tx_buf[13] = 0x16;
		Communication_Effect_Send(tx_buf, 14);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectDistortionExpInit(p,  gCtrlVars.sample_rate);
					}
				}
                if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_DISTORTION);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->gain != TmpData16)
				{
					if(TmpData16 > 48)
					{
						TmpData16 = 18;
					}
					p->gain = TmpData16;
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->dry != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->dry = TmpData16;
				}
				break;
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->wet != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->wet = TmpData16;
				}
				break;

			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->gain, &buf[3], 2);
             	if(p->gain > 48)
				 {
				    p->gain = 18;
				 }

             	memcpy(&p->dry, &buf[5], 2);
				if(p->dry > 100)
				{
					p->dry = 100;
				}

				memcpy(&p->wet, &buf[7], 2);
			    if(p->wet > 100)
				 {
				   p->wet = 100;
				 }

				if(p->enable)
				{
					AudioEffectDistortionExpInit(p,  gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_DISTORTION);
				break;
			default:
				break;
		}
	}
#endif

}
void Communication_Effect_DistortionDS1(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_DISTORTION_DS1_EN
	DistortionDS1Unit *p = (DistortionDS1Unit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 3 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->distortion_level, 2);
		memcpy(&tx_buf[9], &p->out_level, 2);

		tx_buf[11] = 0x16;
		Communication_Effect_Send(tx_buf, 12);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectDistortionDS1Init(p,  gCtrlVars.sample_rate);
					}
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_DISTORTION_1);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->distortion_level != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->distortion_level = TmpData16;
					AudioEffectDistortionDS1Configer(p);
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->out_level != TmpData16)
				{
					if(TmpData16 > 100)
					{
						TmpData16 = 100;
					}
					p->out_level = TmpData16;
				}
				break;
			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->distortion_level, &buf[3], 2);
             	if(p->distortion_level > 100)
				 {
				    p->distortion_level = 100;
				 }

             	memcpy(&p->out_level, &buf[5], 2);
				if(p->out_level > 100)
				{
					p->out_level = 100;
				}

				if(p->enable)
				{
					AudioEffectDistortionDS1Init(p,  gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_DISTORTION_1);
				break;
			default:
				break;
		}
	}
#endif //end of CFG_AUDIO_EFFECT_DISTORTION_DS1_EN

}

void Communication_Effect_Compander(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_COMPANDER_EN
	CompanderUnit *p = (CompanderUnit *)addr;
	int16_t TmpData16;
	uint8_t init_en =0;
	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 7 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->threshold, 2);
		memcpy(&tx_buf[9], &p->ratio_below, 2);
		memcpy(&tx_buf[11], &p->ratio_above, 2);
		memcpy(&tx_buf[13], &p->attack_time, 2);
		memcpy(&tx_buf[15], &p->release_time, 2);
		memcpy(&tx_buf[17], &p->pregain, 2);

		tx_buf[19] = 0x16;
		Communication_Effect_Send(tx_buf, 20);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectCompanderInit(p, p->channel, gCtrlVars.sample_rate);
					}
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_COMPADER);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->threshold != TmpData16)
				{
					p->threshold = TmpData16;
					if((p->threshold < -9000)||(p->threshold > 0))
					{
						p->threshold = -4000;
					}
					init_en = 1;
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->ratio_below != TmpData16)
				{
					p->ratio_below = TmpData16;
					if(p->ratio_below < 1)
					{
						p->ratio_below = 1;
					}
					if(p->ratio_below >10000)
					{
						p->ratio_below = 10000;
					}
					init_en = 1;
				}
				break;
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->ratio_above != TmpData16)
				{
					p->ratio_above = TmpData16;
					if(p->ratio_above < 1)
					{
						p->ratio_above = 1;
					}
					if(p->ratio_above >10000)
					{
						p->ratio_above = 10000;
					}
					init_en = 1;
				}
				break;
			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->attack_time != TmpData16)
				{
					p->attack_time = TmpData16;
					if(p->attack_time  >32767)
					{
						p->attack_time = 5;
					}
					init_en = 1;
				}
				break;
			case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->release_time != TmpData16)
				{
					p->release_time = TmpData16;
					if(p->release_time  >32767)
					{
						p->release_time = 100;
					}
					init_en = 1;
				}
				break;
			case 6:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->pregain != TmpData16)
				{
					p->pregain = TmpData16;
					if(p->pregain < -7200)
					{
						p->pregain = 7200;
					}
					if(p->pregain >1800)
					{
						p->pregain = 1800;
					}
				}
				break;
			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->threshold,    &buf[3],2);
				if((p->threshold < -9000)||(p->threshold > 0))
				{
					p->threshold = -4000;
				}
				memcpy(&p->ratio_below,  &buf[5],2);
				if((p->ratio_below < 1)||(p->ratio_below >10000))
				{
					p->ratio_below = 100;
				}
				memcpy(&p->ratio_above,  &buf[7],2);
				if((p->ratio_above < 1)||(p->ratio_above >10000))
				{
					p->ratio_above = 100;
				}
				memcpy(&p->attack_time,  &buf[9],2);
				if(p->attack_time  >32767)
				{
					p->attack_time = 5;
				}
				memcpy(&p->release_time, &buf[11],2);
				if(p->release_time  >32767)
				{
					p->release_time = 100;
				}
				memcpy(&p->pregain,      &buf[13],2);
				if((p->pregain < -7200)||(p->pregain >1800))
				{
					p->pregain = 0;
				}


				if(p->enable)
				{
					AudioEffectCompanderInit(p, p->channel, gCtrlVars.sample_rate);
				}

				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_COMPADER);
				break;
			default:
				break;
		}

		if((init_en)&&(p->enable))
		{
			AudioEffectCompanderInit(p, p->channel, gCtrlVars.sample_rate);
			init_en = 0;
		}
	}
#endif

}

void Communication_Effect_LowLevelCompressor(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_LOW_LEVEL_COMPRESSOR_EN
	LowLevelCompressorUnit *p = (LowLevelCompressorUnit *)addr;
	int16_t TmpData16;
	uint8_t init_en =0;
	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 5 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->threshold, 2);
		memcpy(&tx_buf[9], &p->gain, 2);
		memcpy(&tx_buf[11], &p->attack_time, 2);
		memcpy(&tx_buf[13], &p->release_time, 2);
		tx_buf[15] = 0x16;
		Communication_Effect_Send(tx_buf, 16);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;

					if(p->enable)
					{
						AudioEffectLowLevelCompressorInit(p, p->channel, gCtrlVars.sample_rate);
					}
				}
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_LOWLEVEL_COMPRESS);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->threshold != TmpData16)
				{
					p->threshold = TmpData16;
					if(p->threshold < -9600)
					{
						p->threshold = -9600;
					}
					if(p->threshold > 0)
					{
						p->threshold = 0;
					}
					init_en = 1;
				}
				break;
			case 2:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->gain != TmpData16)
				{
					p->gain = TmpData16;
					if(p->gain >4800)
					{
						p->gain = 4800;
					}
					init_en = 1;
				}
				break;
			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->attack_time != TmpData16)
				{
					p->attack_time = TmpData16;
					if(p->attack_time  >32767)
					{
						p->attack_time = 32767;
					}
					init_en = 1;
				}
				break;
			case 4:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->release_time != TmpData16)
				{
					p->release_time = TmpData16;
					if(p->release_time  >32767)
					{
						p->release_time = 32767;
					}
					init_en = 1;
				}
				break;
			case 0xff:
				memcpy(&p->enable, &buf[1], 2);
				p->enable = p->enable&0x01;

				memcpy(&p->threshold,    &buf[3],2);
				if((p->threshold < -9600)||(p->threshold > 0))
				{
					p->threshold = -6400;
				}
				memcpy(&p->gain,  &buf[5],2);
				if(p->gain >4800)
				{
					p->gain = 100;
				}
				memcpy(&p->attack_time,  &buf[7],2);
				if(p->attack_time  >32767)
				{
					p->attack_time = 2140;
				}
				memcpy(&p->release_time, &buf[9],2);
				if(p->release_time  >32767)
				{
					p->release_time = 1000;
				}
				if(p->enable)
				{
					init_en = 1;
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_LOWLEVEL_COMPRESS);
				break;
			default:
				break;
		}

		if((init_en)&&(p->enable))
		{
			AudioEffectLowLevelCompressorInit(p, p->channel, gCtrlVars.sample_rate);
			init_en = 0;
		}
	}
#endif

}


void Communication_Effect_AutoWah(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_AUTOWAH_EN
	AutoWahUnit *p = (AutoWahUnit *)addr;
	int16_t TmpData1;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 2 * 7 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->modulation_rate, 2);
		memcpy(&tx_buf[9], &p->min_frequency, 2);
		memcpy(&tx_buf[11], &p->max_frequency, 2);
		memcpy(&tx_buf[13], &p->depth, 2);
		memcpy(&tx_buf[15], &p->dry, 2);
		memcpy(&tx_buf[17], &p->wet, 2);

		tx_buf[19] = 0x16;
		Communication_Effect_Send(tx_buf, 20);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData1, &buf[1], 2);
				if(!p->enable)
				{
					 p->enable = TmpData1;
					if(p->enable)
					{
						AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
						TmpData1 = p->enable;
					}					
				}
				p->enable = TmpData1;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_AUTO_WATH);			
				break;
			case 1:
				memcpy(&TmpData1, &buf[1], 2);
				if(p->modulation_rate != TmpData1)
				{
					p->modulation_rate = TmpData1;
					if(p->enable)
					{
						AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
					}
				}
				break;
			case 2:
				memcpy(&TmpData1, &buf[1], 2);
				if(p->min_frequency != TmpData1)
				{
					p->min_frequency = TmpData1;
					if(p->enable)
					{
						AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
					}
				}
				break;
			case 3:
				memcpy(&TmpData1, &buf[1], 2);
				if(p->max_frequency != TmpData1)
				{
					p->max_frequency = TmpData1;
					if(p->enable)
					{
						AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
					}
				}
				break;

			case 4:
				memcpy(&TmpData1, &buf[1], 2);
				if(p->depth != TmpData1)
				{
					p->depth = TmpData1;
					if(p->enable)
					{
						AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
					}
				}
				break;
			case 5:
				memcpy(&TmpData1, &buf[1], 2);
				p->dry = TmpData1;
				break;
			case 6:
				memcpy(&TmpData1, &buf[1], 2);
				p->wet = TmpData1;
				break;

			case 0xff:
				memcpy(&TmpData1, &buf[1], 2);
				p->enable = TmpData1;

				memcpy(&TmpData1, &buf[3], 2);
				p->modulation_rate = TmpData1;

				memcpy(&TmpData1, &buf[5], 2);
				p->min_frequency = TmpData1;

				memcpy(&TmpData1, &buf[7], 2);
				p->max_frequency = TmpData1;

				memcpy(&TmpData1, &buf[9], 2);
				p->depth = TmpData1;

				memcpy(&TmpData1, &buf[11], 2);
				p->dry = TmpData1;

				memcpy(&TmpData1, &buf[13], 2);
				p->wet = TmpData1;

				if(p->enable)
				{
					AudioEffectAutoWahInit(p,gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_AUTO_WATH);
				break;
			default:
				break;
		}
	}
#endif

}
void Communication_Effect_Echo(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	EchoUnit *p = (EchoUnit *)addr;
	uint16_t TmpData16;
    int16_t TmpDataS16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 9 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->fc, 2);
		memcpy(&tx_buf[9], &p->attenuation, 2);
		memcpy(&tx_buf[11], &p->delay, 2);
		memcpy(&tx_buf[13], &p->direct_sound, 2);
		memcpy(&tx_buf[15], &p->max_delay, 2);
		memcpy(&tx_buf[17], &p->quality_mode, 2);
		memcpy(&tx_buf[19], &p->dry, 2);
		memcpy(&tx_buf[21], &p->wet, 2);

		tx_buf[5+9*2] = 0x16;
		Communication_Effect_Send(tx_buf, 9*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);

				if(!p->enable)
				{
					p->enable = TmpData16;
					
					p->max_delay = p->max_delay > 3000? 3000 : p->max_delay;
					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
						if(p->delay_samples != p->max_delay_samples)
				    	{
				    		AudioEffectsDeInit();
							AudioEffectsInit();							
				    	}
						else
						{
							AudioEffectEchoInit(p,gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);								
						}
						TmpData16 = p->enable;
					}
				}
				p->enable = TmpData16;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_ECHO);
				break;

			case 1:
				memcpy(&TmpDataS16, &buf[1], 2);
				if(TmpDataS16 > 24000)
				{
					TmpDataS16 = 24000;
				}
				else if(TmpDataS16 < 0)
				{
					TmpDataS16 = 0;
				}
				if(p->fc != TmpDataS16)
				{
					p->fc = TmpDataS16;
					AudioEffectEchoInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 2:
				memcpy(&TmpData16, &buf[1], 2);

				TmpData16 = TmpData16 == 0? 1 : TmpData16;

				if(p->attenuation != TmpData16)
				{
					p->attenuation = TmpData16;
				}
				break;

			case 3:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > p->max_delay)
				{
					TmpData16 = p->max_delay;
				}
				if(p->delay != TmpData16)
				{
					p->delay = TmpData16;
				}
				p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;
				break;

			case 4:
				break;
				
            case 5:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->max_delay != TmpData16)
				{
					p->max_delay = TmpData16;
					
					p->max_delay = p->max_delay > 3000? 3000 : p->max_delay;

					if(p->quality_mode==1)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;	
					
					if(p->enable)
					{
			    		AudioEffectsDeInit();
						AudioEffectsInit();
					}
				}
				break;
				
			case 6:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 1)
				{
					TmpData16 = 1;
				}
				if(p->quality_mode != TmpData16)
				{
					p->quality_mode = TmpData16;
					if(p->quality_mode==1)
					{
						if(p->max_delay > 1000)
						{
							p->max_delay = 1000;
						}
					}
					else
					{
						if(p->max_delay > 3000)
						{
							p->max_delay = 3000;
						}
					}

					p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
					p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
					p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;

					if(p->enable)
					{

						AudioEffectEchoInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					}
				}
				break;
			case 7:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->dry != TmpData16)
				{
					p->dry = TmpData16;
				}
				break;
			case 8:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 100)
				{
					TmpData16 = 100;
				}
				if(p->wet != TmpData16)
				{
					p->wet = TmpData16;
				}
				break;
			case 0xff:
				memcpy(&TmpDataS16, &buf[1], 2);
				p->enable = TmpDataS16;
			
		        memcpy(&TmpDataS16, &buf[3], 2);
				p->fc = TmpDataS16;
				
		        memcpy(&TmpDataS16, &buf[5], 2);
				p->attenuation = TmpDataS16;
				
		        memcpy(&TmpDataS16, &buf[7], 2);
				p->delay = TmpDataS16;
				
		        memcpy(&TmpDataS16, &buf[9], 2);
				p->direct_sound = TmpDataS16;

				memcpy(&TmpDataS16, &buf[11], 2);
				p->max_delay = TmpDataS16;
				
				memcpy(&TmpData16, &buf[13], 2);
				p->quality_mode = TmpData16;
				if(p->quality_mode>2) p->quality_mode =2;

				memcpy(&TmpData16, &buf[15], 2);
				p->dry = TmpData16;
				if(p->dry>100) p->dry =100;

				memcpy(&TmpData16, &buf[17], 2);
				p->wet = TmpData16;
				if(p->wet>100) p->wet =100;

				p->max_delay = p->max_delay > 3000? 3000 : p->max_delay;
				if(p->quality_mode==1)
				{
					if(p->max_delay > 1000)
					{
						p->max_delay = 1000;
					}
				}
				else
				{
					if(p->max_delay > 3000)
					{
						p->max_delay = 3000;
					}
				}

				p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
				p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
				p->delay_samples = (p->delay*gCtrlVars.sample_rate)/1000;
				
				p->delay = p->delay > p->max_delay? p->max_delay : p->delay;
				p->delay_samples = p->delay * gCtrlVars.sample_rate / 1000;
				p->max_delay_samples = (p->max_delay*gCtrlVars.sample_rate)/1000;
				
				if(p->enable)					
				{
					AudioEffectEchoInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_ECHO);
				break;
			default:
				break;
		}
	}
}

void Communication_Effect_VoiceChanger(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VoiceChangerUnit *p = (VoiceChangerUnit *)addr;
	int16_t TmpData1;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 3 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->pitch_ratio, 2);
		memcpy(&tx_buf[9], &p->formant_ratio, 2);

		tx_buf[5+3*2] = 0x16;
		Communication_Effect_Send(tx_buf, 3*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData1, &buf[1], 2);
				if(!p->enable)
				{
					 p->enable = TmpData1;
					if(p->enable)
					{
						AudioEffectVoiceChangerInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData1 = p->enable;
					}					
				}
				p->enable = TmpData1;
				 if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOICE_CHANGE);
				break;

			case 1:
				memcpy(&TmpData1, &buf[1], 2);

				TmpData1 = TmpData1 > 300?300:TmpData1;
				TmpData1 = TmpData1 < 50?50:TmpData1;

				if(p->pitch_ratio != TmpData1)
				{
					p->pitch_ratio = TmpData1;
					AudioEffectVoiceChangerInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 2:
				memcpy(&TmpData1, &buf[1], 2);

				TmpData1 = TmpData1 > 200?200:TmpData1;
				TmpData1 = TmpData1 < 66? 66:TmpData1;


				if(p->formant_ratio != TmpData1)
				{
					p->formant_ratio = TmpData1;
					AudioEffectVoiceChangerInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;


			case 0xff:
				memcpy(&TmpData1, &buf[1], 2);
				p->enable = TmpData1;
			
			    memcpy(&TmpData1, &buf[3], 2);
				p->pitch_ratio = TmpData1;
				
	
				memcpy(&TmpData1, &buf[5], 2);
				p->formant_ratio = TmpData1;
				
				if(p->enable)
				{

					AudioEffectVoiceChangerInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOICE_CHANGE);
				
				break;
			default:
				break;
		}
	}
}

void Communication_Effect_VoiceChangerPro(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	VoiceChangerProUnit *p = (VoiceChangerProUnit *)addr;
	int16_t TmpData1;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 3 * 2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->pitch_ratio, 2);
		memcpy(&tx_buf[9], &p->formant_ratio, 2);


		tx_buf[5+3*2] = 0x16;
		Communication_Effect_Send(tx_buf, 3*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData1, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData1;
					if(p->enable)
					{
						AudioEffectVoiceChangerProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
						TmpData1 = p->enable;
					}					
				}
				p->enable = TmpData1;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOICE_CHANGE_PRO);
				break;

			case 1:
				memcpy(&TmpData1, &buf[1], 2);

				TmpData1 = TmpData1 > 300?300:TmpData1;
				TmpData1 = TmpData1 < 50?50:TmpData1;

				if( p->pitch_ratio  != TmpData1)
				{
					p->pitch_ratio = TmpData1;
					AudioEffectVoiceChangerProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;

			case 2:
				memcpy(&TmpData1, &buf[1], 2);

				TmpData1 = TmpData1 > 200?200:TmpData1;
				TmpData1 = TmpData1 < 66? 66:TmpData1;


				if(p->formant_ratio != TmpData1)
				{
					p->formant_ratio = TmpData1;
					AudioEffectVoiceChangerProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				break;


			case 0xff:
				memcpy(&TmpData1, &buf[1], 2);
				p->enable = TmpData1;
			
			    memcpy(&TmpData1, &buf[3], 2);
				p->pitch_ratio = TmpData1;
				
	
				memcpy(&TmpData1, &buf[5], 2);
				p->formant_ratio = TmpData1;

				if(p->enable)
				{
					AudioEffectVoiceChangerProInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_VOICE_CHANGE_PRO);
				break;
			default:
				break;
		}
	}
}

void Comm_Effect_Expander(ExpanderUnit *p, uint8_t * buf)
{
    uint16_t TmpData16;
	int16_t TmpDataS16;
    ExpanderUnit *addr = p;
	
	switch(buf[0])//2?��y??
	{
		case 0:
			memcpy(&TmpData16, &buf[1], 2);
			if(!p->enable)
			{
				p->enable = TmpData16;
				if(p->enable)
				{
					AudioEffectExpanderInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
					TmpData16 = p->enable;
				}
			}
			p->enable = TmpData16;
			if(p->ct == NULL) p->enable = 0;
			if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EXPAND);
			break;
	
		case 1:
			memcpy(&TmpDataS16, &buf[1], 2);
			if(TmpDataS16 < -9000)
			{
				TmpDataS16 = -9000;
			}
			else if(TmpDataS16 > 0)
			{
				TmpDataS16 = 0;
			}
			if(p->threshold != TmpDataS16)
			{
				p->threshold = TmpDataS16;
				//AudioEffectExpanderInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
				AudioEffectExpanderConfig(p);
			}
			break;
	
		case 2:
			memcpy(&TmpDataS16, &buf[1], 2);
			if(TmpDataS16 > 1000)
			{
				TmpDataS16 = 1000;
			}
			else if(TmpDataS16 < 1)
			{
				TmpDataS16 = 1;
			}
			if(p->ratio != TmpDataS16)
			{
				p->ratio = TmpDataS16;
				AudioEffectExpanderInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
			}
			break;
	
		case 3:
			memcpy(&TmpDataS16, &buf[1], 2);
			if(TmpDataS16 > 7500)
			{
				TmpDataS16 = 7500;
			}
			else if(TmpDataS16 < 0)
			{
				TmpData16 = 0;
			}
			if(p->attack_time != TmpDataS16)
			{
				p->attack_time = TmpDataS16;
				AudioEffectExpanderInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
			}
			break;
	
		case 4:
			memcpy(&TmpDataS16, &buf[1], 2);
			if(TmpDataS16 > 7500)
			{
				TmpDataS16 = 7500;
			}
			else if(TmpDataS16 < 0)
			{
				TmpDataS16 = 0;
			}
			if(p->release_time != TmpDataS16)
			{
				p->release_time = TmpDataS16;
				AudioEffectExpanderInit(p, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
			}
			break;
		 default:
		 	break;
		}

}
void Commuinication_Effect_Expander(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	ExpanderUnit *p = (ExpanderUnit *)addr;
	//int32_t TmpData;
	uint16_t i,k;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 5 * 2 + 1;
		tx_buf[4] = 0xff;
	
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->threshold, 2);
		memcpy(&tx_buf[9], &p->ratio, 2);
		memcpy(&tx_buf[11], &p->attack_time, 2);
		memcpy(&tx_buf[13], &p->release_time, 2);


		tx_buf[5+5*2] = 0x16;
		Communication_Effect_Send(tx_buf, 5*2 + 6);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0xff:
				buf++;
				for(i = 0; i < 5; i++)
				{
				   cbuf[0] = i;////id
		
				   for(k = 0; k < 2; k++)
				   {
					   cbuf[ k + 1] = (uint8_t)buf[k];
				   }
				   
			       Comm_Effect_Expander(p,&cbuf[0]);
				   
				   buf += 2;
				}
				break;		
			default:
			    Comm_Effect_Expander(p,buf);
				break;
		}
	}
}

void Communication_Effect_FreqShifter(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{    
    uint8_t  deltaf_idx;
	uint16_t TmpData;
	
	FreqShifterUnit *p = (FreqShifterUnit *)addr;	

	if(len == 0)//ask
	{
		 memset(tx_buf, 0, sizeof(tx_buf));
	    for(deltaf_idx = 0;deltaf_idx < 8;deltaf_idx++)
		{
			if(p->deltaf == DeltafTable[deltaf_idx])
			{
				break;
			}
		}
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 5;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		tx_buf[7]  = deltaf_idx;

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectFreqShifterInit(p);
						TmpData = p->enable;
					}			
				}
				p->enable = TmpData;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FREQ_SHIFTER);
				break;

			case 1:
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 8? 8:TmpData;
				if(DeltafTable[TmpData] != p->deltaf)
				{
					p->deltaf = TmpData > 8? DeltafTable[8] : DeltafTable[TmpData];
					AudioEffectFreqShifterInit(p);
				}
				break;
				
			case 0xff:
				memcpy(&TmpData, &buf[1], 2);
				p->enable = TmpData;
				
				memcpy(&TmpData, &buf[3], 2);
				TmpData = TmpData > 8? 8:TmpData;
				p->deltaf = DeltafTable[TmpData];
			
				
				if(p->enable) 
				{
					AudioEffectFreqShifterInit(p);
				}

				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FREQ_SHIFTER);
				break;
		}
	}
}
void Communication_Effect_FreqShifterFine(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	uint16_t TmpData;
	int16_t TmpDataS16;
	FreqShifterFineUnit *p = (FreqShifterFineUnit *)addr;

	if(len == 0)//ask
	{
		 memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 5;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->deltaf, 2);

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(p->enable != TmpData)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectFreqShifterFineInit(p,gCtrlVars.sample_rate);
					}
				}
				if(!p->ct) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FREQ_SHIFT_FINE);
				break;

			case 1:
				memcpy(&TmpDataS16, &buf[1], 2);
				if((TmpDataS16>1000))
				{
					TmpDataS16 = 1000;
				}
				if((TmpDataS16< -1000))
				{
					TmpDataS16 = -1000;
				}
				if(TmpDataS16 != p->deltaf)
				{
					p->deltaf = TmpDataS16;
					AudioEffectFreqShifterFineInit(p,gCtrlVars.sample_rate);
				}
				break;

			case 0xff:
				memcpy(&TmpData, &buf[1], 2);
				p->enable = TmpData&1;

				memcpy(&TmpDataS16, &buf[3], 2);
				if((TmpDataS16>1000))
				{
					TmpDataS16 = 1000;
				}
				if((TmpDataS16< -1000))
				{
					TmpDataS16 = -1000;
				}
				p->deltaf = TmpDataS16;

			    if(p->enable)
				{
			    	AudioEffectFreqShifterFineInit(p,gCtrlVars.sample_rate);

				}
			    if(!p->enable) mv_ram_free((uint32_t)addr, EFF_FREQ_SHIFT_FINE);
				break;
		}
	}
#endif
}

void Communication_Effect_HowlingDector(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{    
	uint16_t TmpData;
	
	HowlingDectorUnit *p = (HowlingDectorUnit *)addr;	

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 5;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		tx_buf[7]  = p->suppression_mode;

		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//2
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData;

					if(p->enable)
					{
						AudioEffectHowlingSuppressorInit(p);
						TmpData = p->enable;
					}					
				}
				
				p->enable = TmpData;
				
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_HOWLING_DETOR);
				break;

			case 1:
				memcpy(&TmpData, &buf[1], 2);
				TmpData = TmpData > 2? 2:TmpData;
				if(p->suppression_mode != TmpData)
				{
					p->suppression_mode = TmpData;
					AudioEffectHowlingSuppressorInit(p);
				}
				break;
				
			case 0xff:
				memcpy(&TmpData, &buf[1], 2);
				p->enable = TmpData;
				
				memcpy(&TmpData, &buf[3], 2);
				p->suppression_mode = TmpData;
					
				if(p->enable)
				{
					AudioEffectHowlingSuppressorInit(p);
				}

				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_HOWLING_DETOR);
				break;
		}
	}
}

void Communication_Effect_HowlingDectorFine(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN

	    uint16_t TmpData;

	    HowlingDectorFineUnit *p = (HowlingDectorFineUnit *)addr;

		if(len == 0)//ask
		{
			memset(tx_buf, 0, sizeof(tx_buf));
			tx_buf[0] = 0xa5;
			tx_buf[1] = 0x5a;
			tx_buf[2] = Control;
			tx_buf[3] = 7;
			tx_buf[4] = 0xff;
			memcpy(&tx_buf[5], &p->enable, 2);

			memcpy(&tx_buf[7], &p->q_min, 2);

			memcpy(&tx_buf[9], &p->q_max, 2);

			tx_buf[11] = 0x16;

			Communication_Effect_Send(tx_buf, 12);
		}
		else
		{
			switch(buf[0])//
			{
				case 0:
					memcpy(&TmpData, &buf[1], 2);
					if(!p->enable)
					{
						p->enable = TmpData;

						if(p->enable)
						{
							AudioEffectHowlingSuppressorFineInit(p,gCtrlVars.sample_rate);
							TmpData = p->enable;
						}
					}

					p->enable = TmpData;

					if(p->ct == NULL) p->enable = 0;
					if(!p->enable) mv_ram_free((uint32_t)addr, EFF_HOWLING_DETOR_FINE);
					break;

				case 1:
					memcpy(&TmpData, &buf[1], 2);
					if(TmpData < 256)  TmpData = 256;
					if(TmpData > 16384)  TmpData = 16384;
					p->q_min = TmpData;
					break;
				case 2:
					memcpy(&TmpData, &buf[1], 2);
					if(TmpData < 256)  TmpData = 256;
					if(TmpData > 16384)  TmpData = 16384;
					p->q_max = TmpData;
					break;

				case 0xff:
					memcpy(&TmpData, &buf[1], 2);
					p->enable = TmpData;

					memcpy(&TmpData, &buf[3], 2);
					if(TmpData < 256)  TmpData = 256;
					if(TmpData > 16384)  TmpData = 16384;
					p->q_min = TmpData;

					memcpy(&TmpData, &buf[5], 2);
					if(TmpData < 256)  TmpData = 256;
					if(TmpData > 16384)  TmpData = 16384;
					p->q_max = TmpData;

					if(p->enable)
					{
						AudioEffectHowlingSuppressorFineInit(p,gCtrlVars.sample_rate);
					}

					if(!p->enable) mv_ram_free((uint32_t)addr, EFF_HOWLING_DETOR_FINE);
					break;
			}
		}
#endif //end of CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
}

void Comm_Effect_DRC(DRCUnit * p, uint8_t * buf)
{
    uint16_t TmpData16;
    uint16_t TmpData16_1;
	int16_t TmpDataS16;
	int16_t TmpData1S16;
	int16_t TmpData2S16;
	int16_t TmpData3S16;
    DRCUnit *addr = p;

	switch(buf[0])//2?��y??
	{
		case 0:
			memcpy(&TmpData16, &buf[1], 2);
			if(!p->enable)
			{
				p->enable = TmpData16;
				if(p->enable)
				{
					AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
					TmpData16 = p->enable;
				}				
			}
			p->enable = TmpData16;
			if(p->ct == NULL) p->enable = 0;
			if(!p->enable) mv_ram_free((uint32_t)addr, EFF_DRC);
			break;
	
		case 1:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 4)
			{
				TmpData16 = 4;
			}

			if(p->mode != TmpData16)
			{
				p->mode = TmpData16;

				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 2:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 ==0)
			{
				TmpData16 = 1;
			}
			if(TmpData16 > 4)
			{
				TmpData16 = 4;
			}

			if(p->cf_type != TmpData16)
			{
				p->cf_type = TmpData16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
	
		case 3:
			memcpy(&TmpDataS16, &buf[1], 2);

			if(TmpDataS16 != p->q_l)
			{
				p->q_l = TmpDataS16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 4:
			memcpy(&TmpDataS16, &buf[1], 2);

			if(TmpDataS16 != p->q_h)
			{
				p->q_h = TmpDataS16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 5:
			memcpy(&TmpData16, &buf[1], 2);
			memcpy(&TmpData16_1, &buf[3], 2);
            if(TmpData16 > 20000)
			{
				TmpData16 = 20000;
			}
            if(TmpData16 < 20)
			{
				TmpData16 = 20;
			}

            if(TmpData16_1 > 20000)
			{
            	TmpData16_1 = 20000;
			}
            if(TmpData16_1 < 20)
			{
            	TmpData16_1 = 20;
			}

			if((TmpData16 != p->fc[0]) || (TmpData16_1 != p->fc[1]))
			{
				p->fc[0] = TmpData16;
				p->fc[1] = TmpData16_1;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 6:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);
	
			TmpDataS16 = TmpDataS16 < -9000? -9000 : TmpDataS16;
			TmpDataS16 = TmpDataS16 > 0? 0 : TmpDataS16;

			TmpData1S16 = TmpData1S16 < -9000? -9000 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 0? 0 : TmpData1S16;
			
			TmpData2S16 = TmpData2S16 < -9000? -9000 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 0? 0 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < -9000? -9000 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 0? 0 : TmpData3S16;

			if((TmpDataS16 != p->threshold[0]) || (TmpData1S16 != p->threshold[1]) || (TmpData2S16 != p->threshold[2])|| (TmpData3S16 != p->threshold[3]))
			{
				p->threshold[0] = TmpDataS16;
				p->threshold[1] = TmpData1S16;
				p->threshold[2] = TmpData2S16;
				p->threshold[3] = TmpData3S16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
	
		case 7:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);
	
			TmpDataS16  = TmpDataS16 < 1? 	   1 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 1000?	1000 : TmpDataS16;
			
			TmpData1S16 = TmpData1S16 < 1?	   1 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 1000? 1000 : TmpData1S16;
			
			TmpData2S16 = TmpData2S16 < 1?	   1 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 1000? 1000 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 1?	   1 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 1000? 1000 : TmpData3S16;
	
			if((TmpDataS16 != p->ratio[0]) || (TmpData1S16 != p->ratio[1]) || (TmpData2S16 != p->ratio[2])|| (TmpData3S16 != p->ratio[3]))
			{
				p->ratio[0] = TmpDataS16;
				p->ratio[1] = TmpData1S16;
				p->ratio[2] = TmpData2S16;
				p->ratio[3] = TmpData3S16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 8:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);
	
			TmpDataS16  = TmpDataS16 < 0? 	   0 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 7500?	7500 : TmpDataS16;
			
			TmpData1S16 = TmpData1S16 < 0?	   0 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 7500? 7500 : TmpData1S16;
			
			TmpData2S16 = TmpData2S16 < 0?	   0 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 7500? 7500 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 0?	   0 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 7500? 7500 : TmpData3S16;
	
			if((TmpDataS16 != p->attack[0]) || (TmpData1S16 != p->attack[1]) || (TmpData2S16 != p->attack[2])|| (TmpData3S16 != p->attack[3]))
			{
				p->attack[0] = TmpDataS16;
				p->attack[1] = TmpData1S16;
				p->attack[2] = TmpData2S16;
				p->attack[3] = TmpData3S16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 9:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);
	
			TmpDataS16  = TmpDataS16 < 0? 	   0 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 7500?	7500 : TmpDataS16;
			
			TmpData1S16 = TmpData1S16 < 0?	   0 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 7500? 7500 : TmpData1S16;
			
			TmpData2S16 = TmpData2S16 < 0?	   0 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 7500? 7500 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 0?	   0 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 7500? 7500 : TmpData3S16;
	
			if((TmpDataS16 != p->release[0]) || (TmpData1S16 != p->release[1]) || (TmpData2S16 != p->release[2])|| (TmpData3S16 != p->release[3]))
			{
				p->release[0] = TmpDataS16;
				p->release[1] = TmpData1S16;
				p->release[2] = TmpData2S16;
				p->release[3] = TmpData3S16;
				AudioEffectDRCInit(p, 2, gCtrlVars.sample_rate);
			}
			break;
		case 10:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);
	
			TmpDataS16  = TmpDataS16 > 32536?	32536 : TmpDataS16;

			TmpData1S16 = TmpData1S16 > 32536?  32536 : TmpData1S16;

			TmpData2S16 = TmpData2S16 > 32536?  32536 : TmpData2S16;

			TmpData3S16 = TmpData3S16 > 32536?  32536 : TmpData3S16;

			p->pregain[0] = TmpDataS16;
			p->pregain[1] = TmpData1S16;
			p->pregain[2] = TmpData2S16;
			p->pregain[3] = TmpData3S16;

			break;

		default:
			 break;
	}

}

void Commuinication_Effect_DRC(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	DRCUnit *p = (DRCUnit *)addr;
	uint16_t i,k,s;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 27 * 2 + 1;
		tx_buf[4] = 0xff;

		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->mode, 2);
		memcpy(&tx_buf[9], &p->cf_type, 2);
		memcpy(&tx_buf[11], &p->q_l, 2);
		memcpy(&tx_buf[13], &p->q_h, 2);
		memcpy(&tx_buf[15], &p->fc[0], 2);
		memcpy(&tx_buf[17], &p->fc[1], 2);
		memcpy(&tx_buf[19], &p->threshold[0], 2);
		memcpy(&tx_buf[21], &p->threshold[1], 2);
		memcpy(&tx_buf[23], &p->threshold[2], 2);
		memcpy(&tx_buf[25], &p->threshold[3], 2);
		memcpy(&tx_buf[27], &p->ratio[0], 2);
		memcpy(&tx_buf[29], &p->ratio[1], 2);
		memcpy(&tx_buf[31], &p->ratio[2], 2);
		memcpy(&tx_buf[33], &p->ratio[3], 2);
		memcpy(&tx_buf[35], &p->attack[0], 2);
        memcpy(&tx_buf[37], &p->attack[1], 2);
		memcpy(&tx_buf[39], &p->attack[2], 2);
		memcpy(&tx_buf[41], &p->attack[3], 2);
		memcpy(&tx_buf[43], &p->release[0], 2);
		memcpy(&tx_buf[45], &p->release[1], 2);
		memcpy(&tx_buf[47], &p->release[2], 2);
		memcpy(&tx_buf[49], &p->release[3], 2);
		memcpy(&tx_buf[51], &p->pregain[0], 2);
		memcpy(&tx_buf[53], &p->pregain[1], 2);
		memcpy(&tx_buf[55], &p->pregain[2], 2);
		memcpy(&tx_buf[57], &p->pregain[3], 2);

		tx_buf[5+27*2] = 0x16;
		Communication_Effect_Send(tx_buf, 27*2 + 6);
	}
	else
	{
       switch(buf[0])
       {
			case 0xff:
				buf++;
				for(i = 0; i < 11; i++)
				{
					cbuf[0] = i;////id
					s = Drc40CommandLen_tab[i];
					for(k = 0; k < s; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}
					Comm_Effect_DRC(p,&cbuf[0]);
					buf += s;
				}
				break;		
			default:
				Comm_Effect_DRC(p,buf);
				break;

		}
	}
}

void Communication_Effect_EQ(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
	EQUnit *p = (EQUnit *)addr;
	int16_t TmpData,TmpData1,TmpData2,TmpData3,TmpData4,pos;
	int16_t TmpDataS16;
	uint32_t i;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 3 * 2 + 10*5*2 + 1;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->pregain, 2);
		memcpy(&tx_buf[9], &p->calculation_type, 2);//calculation_type
		
		pos = 11;
		for(i = 0; i < 10; i++)
		{			
			TmpData  = (uint16_t)p->eq_params[i].enable;
			TmpData1 = (uint16_t)p->eq_params[i].type;
			TmpData2 = (uint16_t)p->eq_params[i].f0;
			TmpData3 = (uint16_t)p->eq_params[i].Q;
			TmpData4 = (uint16_t)p->eq_params[i].gain;
			
			memcpy(&tx_buf[pos], &TmpData,  2);
			pos += 2;
			
			memcpy(&tx_buf[pos], &TmpData1, 2);
			pos += 2;
			
			memcpy(&tx_buf[pos], &TmpData2, 2);
			pos += 2;
			
			memcpy(&tx_buf[pos], &TmpData3, 2);
			pos += 2;
			
			memcpy(&tx_buf[pos], &TmpData4, 2);
			pos += 2;
						
		 }

		tx_buf[5+3 * 2 + 10*5*2] = 0x16;
		Communication_Effect_Send(tx_buf, 3 * 2 + 10*5*2 + 6);
	}
	else//set
	{
		switch(buf[0])//2?��y??
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData;
					
					if(p->enable)
					{
						AudioEffectEQInit(p, 2, gCtrlVars.sample_rate);
						TmpData = p->enable;
					}			
				}
				
				p->enable = TmpData;
				
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EQ);
				break;


			case 1:
				memcpy(&TmpDataS16, &buf[1], 2);
				if(p->pregain != TmpDataS16)
				{
					p->pregain = (int32_t)TmpDataS16;
					AudioEffectEQPregainConfig(p);
				}
				break;

			case 2:
				memcpy(&TmpData, &buf[1], 2);
				if(TmpData > 1) TmpData = 1;
				if(TmpData < 0) TmpData = 0;
				if(p->calculation_type != TmpData)
				{
					p->calculation_type = TmpData;
					AudioEffectEQInit(p, 2, gCtrlVars.sample_rate);
				}
				break;

			case 0xff:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{					
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectEQInit(p, 2, gCtrlVars.sample_rate);
					}			
				}				
				p->enable = TmpData;

				memcpy(&TmpData, &buf[3], 2);
				p->pregain = TmpData;

				memcpy(&TmpData, &buf[5], 2);
				p->calculation_type = TmpData;

                pos = 0;
                for(i = 0; i < 10; i++)
                {
	                memcpy(&TmpData, &buf[7 + pos], 2);
					memcpy(&TmpData1, &buf[9 + pos], 2);
					memcpy(&TmpData2, &buf[11 + pos], 2);
					memcpy(&TmpData3, &buf[13 + pos], 2);
					memcpy(&TmpData4, &buf[15 + pos], 2);
					pos += 10;
					
					p->eq_params[i].enable   = TmpData;
					p->eq_params[i].type     = TmpData1;
					p->eq_params[i].f0	     = TmpData2;
					p->eq_params[i].Q	     = TmpData3;
					p->eq_params[i].gain     = TmpData4;
					
                }

				p->filter_count = 0;
				for(i = 0; i < 10; i++)
				{
					if(p->eq_params[i].enable)
					{
						p->filter_params[p->filter_count].Q    = p->eq_params[i].Q;
						p->filter_params[p->filter_count].f0   = p->eq_params[i].f0;
						p->filter_params[p->filter_count].gain = p->eq_params[i].gain;
						p->filter_params[p->filter_count].type = p->eq_params[i].type;
						p->filter_count ++;		 
					}
					
				}
				AudioEffectEQFilterConfig(p, gCtrlVars.sample_rate);
				
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EQ);
				
				break;

			default:
				if(buf[0] < 53)
				{
					uint8_t flg = 0;
					memcpy(&TmpDataS16, &buf[1], 2);
					if(!((buf[0]- 3) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-3)/5].enable)
						{
							p->eq_params[(buf[0]-3)/5].enable = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 4) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-4)/5].type)
						{
							p->eq_params[(buf[0]-4)/5].type = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 5) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-5)/5].f0)
						{
							p->eq_params[(buf[0]-5)/5].f0 = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 6) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-6)/5].Q)
						{
							p->eq_params[(buf[0]-6)/5].Q = TmpDataS16;
							flg = 1;
						}
					}
					else
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-7)/5].gain)
						{
							p->eq_params[(buf[0]-7)/5].gain = TmpDataS16;
							flg = 1;
						}
					}
					if(flg)
					{
						p->filter_count = 0;
						for(i = 0; i < 10; i++)
						{
							if(p->eq_params[i].enable)
							{
								p->filter_params[p->filter_count].Q    = p->eq_params[i].Q;
								p->filter_params[p->filter_count].f0   = p->eq_params[i].f0;
								p->filter_params[p->filter_count].gain = p->eq_params[i].gain;
								p->filter_params[p->filter_count].type = p->eq_params[i].type;
								p->filter_count ++;
							}
						}
						AudioEffectEQFilterConfig(p, gCtrlVars.sample_rate);
					}
					
				}
				break;
		}
	}
}



void Communication_Effect_AEC(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_MIC_AEC_EN
	AecUnit *p = (AecUnit *)addr;
	int16_t TmpData16;
	int8_t 	TmpData8;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 21;
		tx_buf[4] = 0xf0;

		//APP_DBG("p->param_cnt = %d\n", p->param_cnt);
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->param_cnt, 1);
		memcpy(&tx_buf[8], &p->param1_name_len, 1);
		memcpy(&tx_buf[9], &p->param1_name, 9);
		memcpy(&tx_buf[18], &p->param1_state, 1);
		memcpy(&tx_buf[19], &p->param1_value_min, 2);
		memcpy(&tx_buf[21], &p->param1_value_max, 2);
		memcpy(&tx_buf[23], &p->es_level, 2);
		tx_buf[25] = 0x16;
		Communication_Effect_Send(tx_buf, 26);
	}
	else
	{
		//APP_DBG("Communication_Effect_AEC write\n");
		//APP_DBG("buf[0] = %d\n", buf[0]);
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectAecInit(p, 1, 16000);//????16K??????
					}
				}
				break;
			case 1:				
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 10)
				{
					TmpData16 = 10;
				}

				if(p->es_level != TmpData16)
				{
					p->es_level = TmpData16;
					AudioEffectAecInit(p, 1, 16000);//????16K??????
				}
				break;	
			case 0xf0://�?定义音效，全部参数为0xF0
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					}

				memcpy(&TmpData8, &buf[3], 1);
				p->param_cnt = 1;//TmpData8;

				memcpy(&TmpData8, &buf[4], 1);
				p->param1_name_len = 9;

				memcpy(&TmpData8 , &buf[14], 1);
				p->param1_state = 2;//TmpData8;

				memcpy(&TmpData16, &buf[15], 2);
				p->param1_value_min = 0;//TmpData16;

				memcpy(&TmpData16, &buf[17], 2);
				p->param1_value_max = 10;//TmpData16;

				memcpy(&TmpData16, &buf[19], 2);
				p->es_level = TmpData16;

				if(p->enable)
				{
					AudioEffectAecInit(p, 1, 16000);//固定�?16K采样�?
				}
				break;
			default:
				break;
		}
	}
#endif
}
//

//--------
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
void Communication_Effect_EqDrc_for_Drc(uint32_t addr,uint8_t *buf)
{
	EQ_DRCUnit *p = (EQ_DRCUnit *)addr;
    uint16_t TmpData16;
    uint16_t TmpData16_1;
	int16_t TmpDataS16;
	int16_t TmpData1S16;
	int16_t TmpData2S16;
	int16_t TmpData3S16;
	//index 1~10===53~62
	switch(buf[0])//
	{
		case 1:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 > 4)
			{
				TmpData16 = 4;
			}

			//if(p->drc_mode != TmpData16)
			{
				p->drc_mode = TmpData16;
				//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
				//AudioEffectEqDrcFilterConfigForEq(p, gCtrlVars.sample_rate);
			}
			break;

		case 2:
			memcpy(&TmpData16, &buf[1], 2);
			if(TmpData16 ==0)
			{
				TmpData16 = 1;
			}
			if(TmpData16 > 4)
			{
				TmpData16 = 4;
			}

			if(p->cf_type != TmpData16)
			{
				p->cf_type = TmpData16;
				//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
			}
			break;

		case 3:
			memcpy(&TmpDataS16, &buf[1], 2);

			if(TmpDataS16 != p->q_l)
			{
				p->q_l = TmpDataS16;
			}
			break;
		case 4:
			memcpy(&TmpDataS16, &buf[1], 2);

			if(TmpDataS16 != p->q_h)
			{
				p->q_h = TmpDataS16;
			}
			break;
		case 5:
			memcpy(&TmpData16, &buf[1], 2);
			memcpy(&TmpData16_1, &buf[3], 2);
            if(TmpData16 > 20000)
			{
				TmpData16 = 20000;
			}
            if(TmpData16 < 20)
			{
				TmpData16 = 20;
			}

            if(TmpData16_1 > 20000)
			{
            	TmpData16_1 = 20000;
			}
            if(TmpData16_1 < 20)
			{
            	TmpData16_1 = 20;
			}

			if((TmpData16 != p->fc[0]) || (TmpData16_1 != p->fc[1]))
			{
				p->fc[0] = TmpData16;
				p->fc[1] = TmpData16_1;
			}
			break;
		case 6:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);

			TmpDataS16 = TmpDataS16 < -9000? -9000 : TmpDataS16;
			TmpDataS16 = TmpDataS16 > 0? 0 : TmpDataS16;

			TmpData1S16 = TmpData1S16 < -9000? -9000 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 0? 0 : TmpData1S16;

			TmpData2S16 = TmpData2S16 < -9000? -9000 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 0? 0 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < -9000? -9000 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 0? 0 : TmpData3S16;

			if((TmpDataS16 != p->threshold[0]) || (TmpData1S16 != p->threshold[1]) || (TmpData2S16 != p->threshold[2])|| (TmpData3S16 != p->threshold[3]))
			{
				p->threshold[0] = TmpDataS16;
				p->threshold[1] = TmpData1S16;
				p->threshold[2] = TmpData2S16;
				p->threshold[3] = TmpData3S16;
			}
			break;

		case 7:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);

			TmpDataS16  = TmpDataS16 < 1? 	   1 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 1000?	1000 : TmpDataS16;

			TmpData1S16 = TmpData1S16 < 1?	   1 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 1000? 1000 : TmpData1S16;

			TmpData2S16 = TmpData2S16 < 1?	   1 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 1000? 1000 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 1?	   1 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 1000? 1000 : TmpData3S16;

			if((TmpDataS16 != p->ratio[0]) || (TmpData1S16 != p->ratio[1]) || (TmpData2S16 != p->ratio[2])|| (TmpData3S16 != p->ratio[3]))
			{
				p->ratio[0] = TmpDataS16;
				p->ratio[1] = TmpData1S16;
				p->ratio[2] = TmpData2S16;
				p->ratio[3] = TmpData3S16;
				//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
			}
			break;
		case 8:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);

			TmpDataS16  = TmpDataS16 < 0? 	   0 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 7500?	7500 : TmpDataS16;

			TmpData1S16 = TmpData1S16 < 0?	   0 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 7500? 7500 : TmpData1S16;

			TmpData2S16 = TmpData2S16 < 0?	   0 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 7500? 7500 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 0?	   0 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 7500? 7500 : TmpData3S16;

			if((TmpDataS16 != p->attack_tc[0]) || (TmpData1S16 != p->attack_tc[1]) || (TmpData2S16 != p->attack_tc[2])|| (TmpData3S16 != p->attack_tc[3]))
			{
				p->attack_tc[0] = TmpDataS16;
				p->attack_tc[1] = TmpData1S16;
				p->attack_tc[2] = TmpData2S16;
				p->attack_tc[3] = TmpData3S16;
				//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
			}
			break;
		case 9:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);

			TmpDataS16  = TmpDataS16 < 0? 	   0 : TmpDataS16;
			TmpDataS16  = TmpDataS16 > 7500?	7500 : TmpDataS16;

			TmpData1S16 = TmpData1S16 < 0?	   0 : TmpData1S16;
			TmpData1S16 = TmpData1S16 > 7500? 7500 : TmpData1S16;

			TmpData2S16 = TmpData2S16 < 0?	   0 : TmpData2S16;
			TmpData2S16 = TmpData2S16 > 7500? 7500 : TmpData2S16;

			TmpData3S16 = TmpData3S16 < 0?	   0 : TmpData3S16;
			TmpData3S16 = TmpData3S16 > 7500? 7500 : TmpData3S16;

			if((TmpDataS16 != p->release_tc[0]) || (TmpData1S16 != p->release_tc[1]) || (TmpData2S16 != p->release_tc[2])|| (TmpData3S16 != p->release_tc[3]))
			{
				p->release_tc[0] = TmpDataS16;
				p->release_tc[1] = TmpData1S16;
				p->release_tc[2] = TmpData2S16;
				p->release_tc[3] = TmpData3S16;
				//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
			}
			break;
		case 10:
			memcpy(&TmpDataS16, &buf[1], 2);
			memcpy(&TmpData1S16, &buf[3], 2);
			memcpy(&TmpData2S16, &buf[5], 2);
			memcpy(&TmpData3S16, &buf[7], 2);

			TmpDataS16  = TmpDataS16 > 32536?	32536 : TmpDataS16;

			TmpData1S16 = TmpData1S16 > 32536?  32536 : TmpData1S16;

			TmpData2S16 = TmpData2S16 > 32536?  32536 : TmpData2S16;

			TmpData3S16 = TmpData3S16 > 32536?  32536 : TmpData3S16;

			p->pregain[0] = (int32_t)TmpDataS16;
			p->pregain[1] = (int32_t)TmpData1S16;
			p->pregain[2] = (int32_t)TmpData2S16;
			p->pregain[3] = (int32_t)TmpData3S16;
			//AudioEffectEqDrcFilterConfigForDrc(p, gCtrlVars.sample_rate);
			break;

		default:
			 break;
	}
}
#endif	/////end of CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
//--
void Communication_Effect_EQ_DRC(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN

	EQ_DRCUnit *p = (EQ_DRCUnit *)addr;
	int16_t TmpData,TmpData1,TmpData2,TmpData3,TmpData4;
	int16_t TmpDataS16;
	uint32_t i,cLen,k,pos;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 64*2 + 15*2 + 1;
		tx_buf[4] = 0xff;

		memcpy(&tx_buf[5], &p->enable, 2);
		//memcpy(&tx_buf[7], &p->pregain, 2);reserve1
		//memcpy(&tx_buf[9], &p->calculation_type, 2);reserve2
        //-eq------------------------//
		pos = 11;
		for(i = 0; i < 10; i++)
		{
			TmpData  = (uint16_t)p->eq_params[i].enable;
			TmpData1 = (uint16_t)p->eq_params[i].type;
			TmpData2 = (uint16_t)p->eq_params[i].f0;
			TmpData3 = (uint16_t)p->eq_params[i].Q;
			TmpData4 = (uint16_t)p->eq_params[i].gain;

			memcpy(&tx_buf[pos], &TmpData,  2);
			pos += 2;

			memcpy(&tx_buf[pos], &TmpData1, 2);
			pos += 2;

			memcpy(&tx_buf[pos], &TmpData2, 2);
			pos += 2;

			memcpy(&tx_buf[pos], &TmpData3, 2);
			pos += 2;

			memcpy(&tx_buf[pos], &TmpData4, 2);
			pos += 2;
		 }
        //-drc---------------------//
		memcpy(&tx_buf[pos], &p->drc_mode, 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->cf_type, 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->q_l, 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->q_h, 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->fc[0], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->fc[1], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->threshold[0], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->threshold[1], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->threshold[2], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->threshold[3], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->ratio[0], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->ratio[1], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->ratio[2], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->ratio[3], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->attack_tc[0], 2);
		pos += 2;

        memcpy(&tx_buf[pos], &p->attack_tc[1], 2);
        pos += 2;

		memcpy(&tx_buf[pos], &p->attack_tc[2], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->attack_tc[3], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->release_tc[0], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->release_tc[1], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->release_tc[2], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->release_tc[3], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->pregain[0], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->pregain[1], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->pregain[2], 2);
		pos += 2;

		memcpy(&tx_buf[pos], &p->pregain[3], 2);
		pos += 2;
		//-----------------------//
		tx_buf[pos++] = 0x16;
		Communication_Effect_Send(tx_buf, pos);
	}
	else//set
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData, &buf[1], 2);
				if(p->enable != TmpData)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectEqDrcInit(p, 2, gCtrlVars.sample_rate);
					}
				}
				p->enable = TmpData;
				if(p->ct == NULL) p->enable = 0;
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EQ_DRC);
				break;

			case 1:
				break;

			case 2:
				break;

			case 0xff:
				memcpy(&TmpData, &buf[1], 2);
				if(!p->enable)
				{
					p->enable = TmpData;
					if(p->enable)
					{
						AudioEffectEqDrcInit(p, 2, gCtrlVars.sample_rate);
					}
				}
				p->enable = TmpData;

				//-eq--------------//
                pos = 0;
                for(i = 0; i < 10; i++)
                {
	                memcpy(&TmpData, &buf[7 + pos], 2);
					memcpy(&TmpData1, &buf[9 + pos], 2);
					memcpy(&TmpData2, &buf[11 + pos], 2);
					memcpy(&TmpData3, &buf[13 + pos], 2);
					memcpy(&TmpData4, &buf[15 + pos], 2);
					pos += 10;

					p->eq_params[i].enable   = TmpData&0x01;
					p->eq_params[i].type     = TmpData1;
					p->eq_params[i].f0	     = TmpData2;
					p->eq_params[i].Q	     = TmpData3;
					p->eq_params[i].gain     = TmpData4;
                }

				p->filter_count = 0;

				for(i = 0; i < 10; i++)
				{
					if(p->eq_params[i].enable)
					{
						p->filter_params[p->filter_count].Q    = p->eq_params[i].Q;
						p->filter_params[p->filter_count].f0   = p->eq_params[i].f0;
						p->filter_params[p->filter_count].gain = p->eq_params[i].gain;
						p->filter_params[p->filter_count].type = p->eq_params[i].type;
						p->filter_count ++;
					}
				}
                //-drc----------------------//
				pos = 50*2+7;
				buf += pos;
				for(i = 1; i < 11; i++)
				{
					cbuf[0] = i;////index 1~10===53~62
					cLen = Drc40CommandLen_tab[i];
					for(k = 0; k < cLen; k++)
					{
						cbuf[ k + 1] = (uint8_t)buf[k];
					}
					Communication_Effect_EqDrc_for_Drc(addr,&cbuf[0]);
					buf += cLen;
				}
				//------------------------//
				AudioEffectEqDrcFilterConfig(p, gCtrlVars.sample_rate);
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_EQ_DRC);
				break;

			default:
				if(buf[0] < 53) //eq
				{
					uint8_t flg = 0;
					memcpy(&TmpDataS16, &buf[1], 2);
					if(!((buf[0]- 3) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-3)/5].enable)
						{
							p->eq_params[(buf[0]-3)/5].enable = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 4) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-4)/5].type)
						{
							p->eq_params[(buf[0]-4)/5].type = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 5) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-5)/5].f0)
						{
							p->eq_params[(buf[0]-5)/5].f0 = TmpDataS16;
							flg = 1;
						}
					}
					else if(!((buf[0]- 6) % 5))
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-6)/5].Q)
						{
							p->eq_params[(buf[0]-6)/5].Q = TmpDataS16;
							flg = 1;
						}
					}
					else
					{
						if(TmpDataS16 != p->eq_params[(buf[0]-7)/5].gain)
						{
							p->eq_params[(buf[0]-7)/5].gain = TmpDataS16;
							flg = 1;
						}
					}
					if(flg)
					{
						p->filter_count = 0;
						for(i = 0; i < 10; i++)
						{
							if(p->eq_params[i].enable)
							{
								p->filter_params[p->filter_count].Q    = p->eq_params[i].Q;
								p->filter_params[p->filter_count].f0   = p->eq_params[i].f0;
								p->filter_params[p->filter_count].gain = p->eq_params[i].gain;
								p->filter_params[p->filter_count].type = p->eq_params[i].type;
								p->filter_count ++;
							}
						}
					}
					AudioEffectEqDrcFilterConfig(p, gCtrlVars.sample_rate);
				}
				else//drc
				{
	                //-drc----------------------//
					cbuf[0] = buf[0]-53 + 1;////index 1~10===53~62
					buf++;
					{
						cLen = Drc40CommandLen_tab[cbuf[0]];
						for(k = 0; k < cLen; k++)
						{
							cbuf[ k + 1] = (uint8_t)buf[k];
						}

						Communication_Effect_EqDrc_for_Drc(addr,&cbuf[0]);
						buf += cLen;
					}
					AudioEffectEqDrcFilterConfig(p, gCtrlVars.sample_rate);
				}
				break;
		}
	}
#endif	/////end of CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
}

/*
* *************************
*
*
*
*
*****************************/
void Communication_Effect_BlueNS(uint8_t Control, uint32_t addr, uint8_t *buf, uint32_t len)
{
#if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN || CFG_AUDIO_EFFECT_HFP_NS_EN
	BlueNsUnit *p = (BlueNsUnit *)addr;
	int16_t TmpData16;

	if(len == 0)//ask
	{
		memset(tx_buf, 0, sizeof(tx_buf));
		tx_buf[0] = 0xa5;
		tx_buf[1] = 0x5a;
		tx_buf[2] = Control;
		tx_buf[3] = 5;
		tx_buf[4] = 0xff;
		memcpy(&tx_buf[5], &p->enable, 2);
		memcpy(&tx_buf[7], &p->ns_level, 2);
		tx_buf[9] = 0x16;
		Communication_Effect_Send(tx_buf, 10);
	}
	else
	{
		switch(buf[0])//
		{
			case 0:
				memcpy(&TmpData16, &buf[1], 2);
				if(p->enable != TmpData16)
				{
					p->enable = TmpData16;
					if(p->enable)
					{
						AudioEffectBlueNSInit(p, gCtrlVars.SamplesPerFrame);//
					}
				}
				if((p->ct_128 == NULL) && (p->ct_256 == NULL) && (p->ct_512 == NULL) )
				{
					p->enable = 0;
				}

				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_BLUE_NS);
				break;
			case 1:
				memcpy(&TmpData16, &buf[1], 2);
				if(TmpData16 > 9)
				{
					TmpData16 = 9;
				}
				if(p->ns_level != TmpData16)
				{
					p->ns_level = TmpData16;
				}
				break;
			case 0xff:
				memcpy(&TmpData16, &buf[1], 2);
				p->enable = TmpData16&0x01;

				memcpy(&TmpData16, &buf[3], 2);
				p->ns_level = TmpData16;

				if(p->enable)
				{
					AudioEffectBlueNSInit(p, gCtrlVars.SamplesPerFrame);//
				}
				if(!p->enable) mv_ram_free((uint32_t)addr, EFF_BLUE_NS);
				break;
			default:
				break;
		}
	}
#endif
}

void Communication_Effect_After_0x80(uint8_t Control, uint8_t *buf, uint32_t len)
{

	switch(effect_list[Control - 0x81])
	{
		case 0:
			Communication_Effect_AutoTune(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 2:
			Commuinication_Effect_DRC(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 3:
			Communication_Effect_Echo(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 4:
			Communication_Effect_EQ(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 5:
			Commuinication_Effect_Expander(Control, effect_addr[Control - 0x81], buf, len);
			break;
			
        case 6:
			Communication_Effect_FreqShifter(Control, effect_addr[Control - 0x81], buf, len);	
			break;

		case 7:
			Communication_Effect_HowlingDector(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 9:
			Communication_Effect_PitchShifter(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 10:
			Communication_Effect_Reverb(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
		case 11:
			Communication_Effect_SilenceDector(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
        case 12:
			Communication_Effect_ThreeD(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
		case 13:
			Communication_Effect_VB(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
		case 14:
			Communication_Effect_VoiceChanger(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 15:
			Communication_Effect_GainControl(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
		case 16:
			Communication_Effect_Vocal_Cut(Control, effect_addr[Control - 0x81], buf, len);
			break;

        case 17:
			Communication_Effect_PlateReverb(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
        case 18:
			Communication_Effect_ReverbPro(Control, effect_addr[Control - 0x81], buf, len);	
			break;
			
		case 19:
			Communication_Effect_VoiceChangerPro(Control, effect_addr[Control - 0x81], buf, len);
			break;	
			
		case 20:
			Communication_Effect_Phase(Control, effect_addr[Control - 0x81], buf, len);
			break;	
			
		case 21:
			Communication_Effect_Vocal_Remove(Control, effect_addr[Control - 0x81], buf, len);
			break;	
			
		case 22:
			Communication_Effect_PitchShifterPro(Control, effect_addr[Control - 0x81], buf, len);
			break;
			
		case 23:
			Communication_Effect_VBClassic(Control, effect_addr[Control - 0x81], buf, len);
			break;	

		case 24:
			Communication_Effect_Delay(Control, effect_addr[Control - 0x81], buf, len);
			break;
			
		case 25:
			Communication_Effect_HarmonicExciter(Control, effect_addr[Control - 0x81], buf, len);
			break;
			
		case 26:
			Communication_Effect_Chorus(Control, effect_addr[Control - 0x81], buf, len);
			break;
		
		case 27:
			Communication_Effect_AutoWah(Control, effect_addr[Control - 0x81], buf, len);
			break;	
			
		case 28:
			Communication_Effect_StereoWindener(Control, effect_addr[Control - 0x81], buf, len);
			break;	
		
		case 29:
			Communication_Effect_PingPong(Control, effect_addr[Control - 0x81], buf, len);
			break;	
		case 30:
			Communication_Effect_ThreeDPlus(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 32:
			Communication_Effect_BlueNS(Control, effect_addr[Control - 0x81], buf, len);
			 break;
			 
		case 33:
			Communication_Effect_Flanger(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 34:
			Communication_Effect_FreqShifterFine(Control, effect_addr[Control - 0x81], buf, len);
			break;
		case 35:
			Communication_Effect_Overdrive(Control, effect_addr[Control - 0x81], buf, len);
			break;
		case 36:
			Communication_Effect_Distortion(Control, effect_addr[Control - 0x81], buf, len);
			break;
		case 37:
			Communication_Effect_EQ_DRC(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 38://AEC

			break;

		case 39:
			Communication_Effect_DistortionDS1(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 40:
			Communication_Effect_OverdrivePoly(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 41:
			Communication_Effect_Compander(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 42:
			Communication_Effect_LowLevelCompressor(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 43:
			Communication_Effect_HowlingDectorFine(Control, effect_addr[Control - 0x81], buf, len);
			break;

		case 100:
			Communication_Effect_AEC(Control, effect_addr[Control - 0x81], buf, len);
			break;
			
		#if CFG_AUDIO_EFFECT_NS_2MIC_EN	
		case EFF_NS_2MIC:
			Communication_Effect_NS2Mic(Control, effect_addr[Control - 0x81], buf, len);
			break;
                #endif
		default:
			break;

	}
}


void Communication_Effect_Config(uint8_t Control, uint8_t *buf, uint32_t len)
{
	if(gCtrlVars.debug_effect)
	{
		if(StartWriteCmd == SAVE_RUNING )
		{
			UpdataParamasToSpi(Control);
			return;
		}
	}

	switch(Control)
	{
		case 0x00:
			Communication_Effect_0x00();
			break;
		
		case 0x01:
			Communication_Effect_0x01(buf, len);
			break;	
		
	    case 0x02:
			Communication_Effect_0x02();
			break;
		
		case 0x03:
			Communication_Effect_0x03(buf, len);
			break;

		case 0x04:
			Communication_Effect_0x04(buf, len);
			break;
		
		case 0x05:
			Communication_Effect_0x05(buf, len);
			break;

		case 0x06:
			Communication_Effect_0x06(buf, len);
			break;

		case 0x07:
			Communication_Effect_0x07(buf, len);
			break;
		
		case 0x08:
			Communication_Effect_0x08(buf, len);
			break;

		case 0x09:
			Communication_Effect_0x09(buf, len);
			break;

		case 0x0A:
			Communication_Effect_0x0A(buf, len);
			break;
		
		case 0x0B:
			Communication_Effect_0x0B(buf, len);
			break;
		
		case 0x0C:
			Communication_Effect_0x0C(buf, len);
			break;

		case 0x0D:
			Communication_Effect_0x0D(buf, len);
			break;

  		case 0x11://
	        Communication_Effect_0x11(buf, len);
	        break;
		case 0x80:
			Communication_Effect_0x80(buf, len);
			break;
		case 0xfc://user define tag
			 Communication_Effect_0xfc(buf, len);
			break;

		case 0xfd://user define tag
			 Communication_Effect_0xfd(buf, len);
			break;

		case 0xff:
			Communication_Effect_0xff(buf, len);
			break;		

		default:
			if((Control >= 0x81) && (Control < 0xfe))
			{
				Communication_Effect_After_0x80(Control, buf, len);
			    
				if(gCtrlVars.voice_changer_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = VC_FRAME_SIZE;
				}		
			    else if(gCtrlVars.howling_dector_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = 256;//CFG_MAX_SAMPLES_PER_FRAME;
				}
			    else if(gCtrlVars.howling_dector_fine_unit.enable)//arbitrarily “gCtrlVars.SamplesPerFrame�?
				{
					gCtrlVars.SamplesPerFrame = 256;//CFG_MAX_SAMPLES_PER_FRAME;
				}
				else if(gCtrlVars.voice_changer_pro_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = 256;
				}
				else if(gCtrlVars.vocal_remove_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = 256;
				}
				else if(gCtrlVars.reverb_pro_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = 256;//
				}
			    else if(gCtrlVars.pitch_shifter_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = CFG_MIC_PITCH_SHIFTER_FRAME_SIZE / 2;
				}
				else if(gCtrlVars.pitch_shifter_pro_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = CFG_MUSIC_PITCH_SHIFTER_PRO_FRAME_SIZE;
				}
			    else if(gCtrlVars.auto_tune_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = 256;//AUTOTUNE_FRAME_SIZE;
				}
			    else
				{
					gCtrlVars.SamplesPerFrame = CFG_MIN_SAMPLES_PER_FRAME;
				}
				#if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
				if(gCtrlVars.pitch_detector_unit.enable)
				{
					gCtrlVars.SamplesPerFrame = gCtrlVars.pitch_detector_unit.step_size;
				}
				#endif				
				#if CFG_DYNAMIC_DMA_FIFO_EN
				if(gCtrlVars.SamplesPerFrame != gCtrlVars.SamplesPerFrameBak)//??????????????????��???????????????????��??????
				{
					AudioEffectsDeInit();

					AudioEffectsInit();

				}
				#endif
			}
		    else
			{
				UpdataParamasToSpi(Control);
			}		
			break;
	}
}


void Communication_Effect_Process(uint32_t sum_len)
{
	uint32_t i,k;
	uint32_t packet_len;
	uint8_t  save_flg =0;

	if(sum_len >= 5)
	{
		for(i = 0; i < sum_len; i++)
		{
			if(communic_buf[i] == 0xA5)
			{
				if(i + 4 > sum_len)
				{
					save_flg = 1;
				}
				else
				{
					if(communic_buf[i+1] == 0x5A)
					{
						packet_len = communic_buf[i+3];

						if(i + 5 + packet_len > sum_len)
						{
							save_flg = 1;
						}
						else
						{
							if(communic_buf[i+4+packet_len] == 0x16)
							{
								
								Communication_Effect_Config(communic_buf[i+2], &communic_buf[i+4], communic_buf[i+3]);
								
								SaveAudioParamasToRam(&communic_buf[0],communic_buf[i+3] + 5);//debug

								//GetAudioEffectMaxValue();
								
								i += (packet_len + 4);
							}
						}
					}
				}

				if(save_flg)
				{
					memcpy(communic_buf, &communic_buf[i], sum_len - i);
					communic_buf_w = sum_len - i;
					break;
				}
			}
		}
		if(i >= sum_len)
		{
			communic_buf_w = 0;
		}
	}
	else
	{
		communic_buf_w = sum_len;
	}
}

#if CFG_COMMUNICATION_BY_UART
void UART1_Communication_Init(uint8_t *s_tx_buf, uint32_t s_tx_len, uint8_t *s_rx_buf, uint32_t s_rx_len)
{
	GPIO_PortBModeSet(CFG_UART_COMMUNICATION_TX_PIN, CFG_UART_COMMUNICATION_TX_PIN_MUX_SEL); //A13 UART TX
	GPIO_PortBModeSet(CFG_UART_COMMUNICATION_RX_PIN, CFG_UART_COMMUNICATION_RX_PIN_MUX_SEL); //A14 UART RX
	UARTS_Init(1, 115200, 8, 0, 1);

	if(DMA_CircularConfig(PERIPHERAL_ID_UART1_RX, 0, s_tx_buf, s_tx_len) != DMA_OK)
	{
		return;
	}
	DMA_ChannelEnable(PERIPHERAL_ID_UART1_RX);
	UART1_IOCtl(UART_IOCTL_DMA_RX_EN, 1);


	if(DMA_CircularConfig(PERIPHERAL_ID_UART1_TX, 0, s_rx_buf, s_rx_len) != DMA_OK)
	{
		return;
	}
	DMA_ChannelEnable(PERIPHERAL_ID_UART1_TX);
    UART1_IOCtl(UART_IOCTL_DMA_TX_EN, 1);

	Communication_Effect_Init();
}

void UART1_Communication_Receive_Process(void)
{
	uint32_t len;
	len = DMA_CircularDataLenGet(PERIPHERAL_ID_UART1_RX);
	if(len > 0)
	{
		len = (len + communic_buf_w) > sizeof(communic_buf)? (sizeof(communic_buf) - communic_buf_w) : len;
		DMA_CircularDataGet(PERIPHERAL_ID_UART1_RX, &communic_buf[communic_buf_w], len);

//		DBG("Message: ");
//		for(i = 0; i < len; i++)
//		{
//			DBG("0x%02x, ", communic_buf[communic_buf_w+i]);
//		}
//		DBG("\n");
		Communication_Effect_Process(communic_buf_w + len);
	}
}

void UART_Communication_Heart_Message(void)
{
	Communication_Effect_0x00();
}
#endif


void HIDUsb_Rx(uint8_t *buf,uint16_t len)
{
#if CFG_COMMUNICATION_BY_USB
	 UsbLoadAudioMode(len,buf);
#endif

}


