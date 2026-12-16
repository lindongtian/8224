#include <string.h>
#include "debug.h"
#include "ctrlvars.h"
#include "config.h"
#include "eq.h"
#include "user_config.h"
#include "audio_effect.h"
#include "reverb_pro.h"
#include "audio_effect_interface.h"
#include "key_process.h"
#include "key_comm.h"
#include "gpio.h"
#include "misc.h"
#include "audio_adc.h"
#include "vocal_remover.h"
#include "watchdog.h"
#include "sys_gpio.h"
#if CFG_REMINDSOUND_EN
#include "sound_remind.h"
#endif
#include "math.h"
#include "stdlib.h"
#if CFG_AUDIO_EFFECT_NS_2MIC_EN
#include "beamforming.h"
#include "blue_aec.h"
#endif
#include "slave_uart_cmd.h"


void AudioDAC_ClearBuff(void);
extern const unsigned char BEEP_TAB[7008];
extern uint8_t DecoderTaskState;
extern bool SpdifLockFlag;
extern uint32_t           DynamicStartAddr;
extern uint32_t           DynamicEndAddr;

#ifdef CFG_FUNC_ECHO_DENOISE
int16_t EchoAudioBuf[CFG_MAX_SAMPLES_PER_FRAME];
#endif


void du_efft_fadein_sw(int16_t* pcm_in, uint16_t pcm_length, uint16_t ch)
{
	int16_t* temp = (int16_t *)pcm_in;
	int32_t n = 0, w = 0, step = 32768/pcm_length;

	if(ch == 2)
	{
		for(n = 0;	n < pcm_length; n++)
		{
			temp[n * 2] = (int16_t)(((int32_t)temp[n * 2] * w + 16384) >> 15);
			temp[n * 2 + 1] = (int16_t)(((int32_t)temp[n * 2 + 1] * w + 16384) >> 15);
			w += step;
		}
	}
	else if(ch == 1)
	{
		for(n = 0;	n < pcm_length; n++)
		{
			temp[n] = (int16_t)(((int32_t)temp[n] * w + 16384) >> 15);
			w += step;
		}
	}
}


void du_efft_fadeout_sw(int16_t* pcm_in, uint16_t pcm_length, uint16_t ch)
{
	int16_t* temp = (int16_t *)pcm_in;
	int32_t n = 0, w = (32768/pcm_length)*(pcm_length-1), step = 32768/pcm_length;

	if(ch == 2)
	{
		for(n = 0; n < pcm_length; n++)
		{
			temp[n * 2] = (int16_t)(((int32_t)temp[n * 2] * w + 16384) >> 15);
			temp[n * 2 + 1] = (int16_t)(((int32_t)temp[n * 2 + 1] * w + 16384) >> 15);
			w -= step;
		}
	}
	else if(ch == 1)
	{
		for(n = 0; n < pcm_length; n++)
		{
			temp[n] = (int16_t)(((int32_t)temp[n] * w + 16384) >> 15);
			w -= step;
		}
	}
}

#define SCALING_Q20_MAX (0x100000)
#define SCALING_Q20_MAX_HALF (SCALING_Q20_MAX/2)

#define SCALING_Q15_MAX (0x8000)
#define SCALING_Q15_MAX_HALF (SCALING_Q15_MAX/2)

#define SCALING_Q12_MAX (0x1000)
#define SCALING_Q12_MAX_HALF (SCALING_Q12_MAX/2)

#define SCALING_Q8_MAX (0x100)
#define SCALING_Q8_MAX_HALF (SCALING_Q8_MAX/2)

uint32_t roboeffect_db_to_scaling(float db, uint32_t scaling_max)
{
        // printf("-->%0.2f\n", db);
        return (uint32_t)roundf(powf(10.0f,((float)db/20.0f)) * scaling_max);
}
/*
****************************************************************
* 音效模式选择函数
* 1.共预留10组调音参数，可由调音工具导出或下载；
* 2.每组调音参数对应1个音效模式；
****************************************************************
*/
uint16_t LoadAudioParamas (uint8_t mode)
{
	uint32_t i,len;
	uint8_t *pEffect;
	uint16_t eff_tab_len=0;
	DBG("[KEY]: FUNC_ID_EFFECT_MODE -> %d\n", mode);
	#if CFG_DEBUG_EFFECT_EN
	for(i = 0; i < sizeof(Audio_mode_buff);i++)
	{
		Audio_mode_buff[i] = 0xff;
	} 
   
	if(mode < 10)//从下载的10组参数对应的flash存储空间中获取
	{
		DBG("[SYS]: Get Audio Effect Paramas From SPI FLASH!!!!!!\n");
		ReadEffectParamas(mode,&Audio_mode_buff[0]);
		eff_tab_len=2048;
	}
	else//从调音数组中获取（由调音工具导出)
	#endif
	{
		DBG("[SYS]: Get Audio Effect Paramas From Data.c!!!!!!\n");

		//len = AUDIO_EFF_PARAMAS_SIZE;
		i = 0;

		while(1)
		{
			if(EFFECT_TAB[i].eff_mode == 0xff)   
			{
				DBG("No Audio effect File load!!!!\n");
				return;
			} 	  

			if(EFFECT_TAB[i].eff_mode == mode)   
			{
				eff_tab_len = EFFECT_TAB[i].len;
				#if !CFG_DEBUG_EFFECT_EN
				Audio_mode_buff =  (uint8_t *)EFFECT_TAB[i].EffectParamas;
				#else
				pEffect =  (uint8_t *)EFFECT_TAB[i].EffectParamas;
				memcpy(&Audio_mode_buff[0], pEffect, len);
				#endif
				break;
			}
			i++;
		}
	}
	return eff_tab_len;
}
//---------以上为调音参数相关-------------------------///
/*
****************************************************************
* 音效模式选择函数
* 1.共预留10组调音参数，可由调音工具导出或下载；
* 2.每组调音参数对应1个音效模式；
****************************************************************
*/
void AudioEffectModeSel(uint8_t mode)
{
     #if CFG_WATCH_DOG_EN
     WDG_Feed();
     #endif
     uint16_t eff_tab_len;
    #if CFG_AUDIO_EFFECT_SWITCH_FADEOUT_FADEIN_EN
	if(gCtrlVars.EffectModeBak != gCtrlVars.EffectMode)
	{		
		gCtrlVars.EffectModeBak = gCtrlVars.EffectMode;
		if(gCtrlVars.fade_ctl & 0x01)////正在淡出
		{
			return;
		}

		if(gCtrlVars.fade_ctl & 0x02)////正在淡入,要求当前进入淡出操作
		{
			gCtrlVars.fade_ctl = 0x84;////开始转换为淡出操作
			return;
		}

		if(gCtrlVars.fade_ctl & 0x04)////正在转换为淡出操作
		{
			return;
		}

		gCtrlVars.fade_ctl = 0x81;//////start fade out
		return;
	}
    #endif
		
	AudioEffectsDeInit();

	AudioEffectsAllDisable();
 
	eff_tab_len = LoadAudioParamas(mode);
	#if !CFG_DEBUG_EFFECT_EN
	if(AudioEffectListJudge(eff_tab_len,Audio_mode_buff))
	{
		LoadAudioMode(eff_tab_len,Audio_mode_buff);
	}
	#else
	AudioEffectListJudge(eff_tab_len,&Audio_mode_buff[0]);

	LoadAudioMode(eff_tab_len,&Audio_mode_buff[0]);
    #endif
	MicVolSmoothInit();

	printf_effect_status();

	AudioEffectsDeInit();

	AudioEffectsInit();

	AudioDAC_ClearBuff();
}
/*
****************************************************************
* 关闭所有音效功能
*
*
****************************************************************
*/
void AudioEffectsAllDisable(void)
{
	uint16_t i;
    
	gCtrlVars.auto_tune_unit.enable 	  = 0;
	gCtrlVars.echo_unit.enable			  = 0;
	gCtrlVars.pitch_shifter_unit.enable   = 0;
	gCtrlVars.pitch_shifter_pro_unit.enable = 0;
	gCtrlVars.voice_changer_unit.enable   = 0;
	gCtrlVars.voice_changer_pro_unit.enable = 0;
	gCtrlVars.reverb_unit.enable		  = 0;
	gCtrlVars.plate_reverb_unit.enable	  = 0;
	gCtrlVars.reverb_pro_unit.enable      = 0;
	gCtrlVars.freq_shifter_unit.enable	  = 0;
	gCtrlVars.howling_dector_unit.enable  = 0;
	gCtrlVars.howling_dector_fine_unit.enable  = 0;
	#if CFG_AUDIO_EFFECT_MIC_AEC_EN
	gCtrlVars.mic_aec_unit.enable         = 0;
	#endif
	gCtrlVars.MicAudioSdct_unit.enable    = 0;
	gCtrlVars.MusicAudioSdct_unit.enable  = 0;
	gCtrlVars.music_threed_unit.enable    = 0;
	gCtrlVars.music_vb_unit.enable        = 0;
	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN
	gCtrlVars.music_vb_surround_unit.enable  =   0;
	#endif
	gCtrlVars.music_vb_classic_unit.enable = 0;
	#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	gCtrlVars.stereo_winden_unit.enable   = 0;
    #endif
	gCtrlVars.music_delay_unit.enable     = 0;
	gCtrlVars.music_exciter_unit.enable   = 0;	
	gCtrlVars.vocal_cut_unit.enable       = 0;
	gCtrlVars.vocal_remove_unit.enable    = 0;
	gCtrlVars.chorus_unit.enable          = 0;
    #if CFG_AUDIO_EFFECT_PINGPONG_EN
    gCtrlVars.ping_pong_unit.enable       = 0;
    #endif
	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
    gCtrlVars.auto_wah_unit.enable        = 0;
    #endif
	//expand
	for(i = 0; i < sizeof(expander_unit_aggregate)/sizeof(expander_unit_aggregate[0]); i++)
	{
		expander_unit_aggregate[i]->enable = 0;
	}
    //drc
	for(i = 0; i < sizeof(drc_unit_aggregate)/sizeof(drc_unit_aggregate[0]); i++)
	{
		drc_unit_aggregate[i]->enable		= 0;
	}
	 //eq
	for(i = 0; i < sizeof(eq_unit_aggregate)/sizeof(eq_unit_aggregate[0]); i++)
	{
		eq_unit_aggregate[i]->enable		= 0;
	}
     //gain control
	for(i = 0; i < sizeof(gain_unit_aggregate)/sizeof(gain_unit_aggregate[0]); i++)
	{
		gain_unit_aggregate[i]->enable		= 0;
	}
	  //eq
	for(i = 0; i < sizeof(eq_unit_aggregate)/sizeof(eq_unit_aggregate[0]); i++)
	{
		eq_unit_aggregate[i]->enable 	= 0;
	}

    #if CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
    for(i = 0; i < sizeof(eq_drc_unit)/sizeof(eq_drc_unit[0]); i++)
      {
	      eq_drc_unit[i]->enable 	= 0;
      }
    #endif

	#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	gCtrlVars.freq_shifter_fine_unit.enable = 0;
	#endif

	#if CFG_AUDIO_EFFECT_FLANGER_EN
	gCtrlVars.flanger_uint.enable = 0;
	#endif

	#if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	gCtrlVars.overdrive_unit.enable = 0;
	#endif

	#if CFG_AUDIO_EFFECT_DISTORTION_EN
	gCtrlVars.distortion_unit.enable = 0;
	#endif

    #if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
    gCtrlVars.pitch_detector_unit.enable = 0;
    #endif

    #if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
	gCtrlVars.beat_tracker_unit.enable = 0;
    #endif

	#if CFG_AUDIO_EFFECT_COMPANDER_EN
	gCtrlVars.mic_compander_unit.enable   = 0;
	#endif
}

/*
****************************************************************
* 音效模块反初始化
*
*
****************************************************************
*/
void AudioEffectsDeInit(void)
{
	uint16_t i;
    uint32_t Len;
	
	#if CFG_DYNAMIC_DMA_FIFO_EN
	DmaFiFoAutoAssociate();
	DynamicStartAddr = DmaDynamicStartAddr;
	#else
	DynamicStartAddr = (uint32_t)CFG_AUDIO_EFFECT_START_ADDR;
	#if CFG_REMINDSOUND_ADDR && CFG_REMINDSOUND_EN
	Len = CFG_AUDIO_EFFECT_END_ADDR-DECODER_BUF_SIZE - DynamicStartAddr;
	#else
	Len = CFG_AUDIO_EFFECT_END_ADDR - DynamicStartAddr;
	#endif
	memset((void *)DynamicStartAddr,0,Len);
	DBG("Remain RAM = %08ld\n",Len);
    #endif
	
	#if CFG_AUDIO_EFFECT_NS_2MIC_EN
	gCtrlVars.ns_2mic_unit.bf_ct     =   NULL;
	gCtrlVars.ns_2mic_unit.aec1_ct   =   NULL;
	gCtrlVars.ns_2mic_unit.aec2_ct   =   NULL;
	#endif
	gCtrlVars.music_expander_unit.ct =	 NULL;
	gCtrlVars.mic_expander_unit.ct	 =	 NULL;
	gCtrlVars.freq_shifter_unit.ct   =   NULL;
	gCtrlVars.howling_dector_unit.ct =   NULL;
	gCtrlVars.howling_dector_fine_unit.ct =   NULL;
	gCtrlVars.pitch_shifter_unit.ct  =   NULL;
	gCtrlVars.pitch_shifter_pro_unit.ct  =   NULL;
	gCtrlVars.auto_tune_unit.ct		 =   NULL;
	gCtrlVars.voice_changer_unit.ct  =   NULL;
	gCtrlVars.voice_changer_pro_unit.ct  =   NULL;
	gCtrlVars.echo_unit.ct			 =   NULL;
	gCtrlVars.echo_unit.s_buf		 =   NULL;
	gCtrlVars.reverb_unit.ct		 =   NULL;
	gCtrlVars.plate_reverb_unit.ct	 =   NULL;
	gCtrlVars.reverb_pro_unit.ct     =   NULL;
	gCtrlVars.music_drc_unit.ct		 =   NULL;
	gCtrlVars.rec_drc_unit.ct		 =   NULL;
	#if CFG_AUDIO_EFFECT_MIC_AEC_EN
	gCtrlVars.mic_aec_unit.ct        =   NULL;
	#endif
	gCtrlVars.MicAudioSdct_unit.ct   =   NULL;
	gCtrlVars.MusicAudioSdct_unit.ct =   NULL;
	gCtrlVars.vocal_cut_unit.ct	     =   NULL;
	gCtrlVars.vocal_remove_unit.ct	 =   NULL;
	gCtrlVars.music_threed_unit.ct   =   NULL;
	gCtrlVars.music_vb_unit.ct       =   NULL;
    #if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN
	gCtrlVars.music_vb_surround_unit.ct  =   NULL;
    #endif
	gCtrlVars.music_vb_classic_unit.ct = NULL;
	#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
    gCtrlVars.stereo_winden_unit.ct  =   NULL;
    #endif
	gCtrlVars.music_delay_unit.ct	 =   NULL;
	gCtrlVars.music_exciter_unit.ct	 =   NULL;
	gCtrlVars.chorus_unit.ct         =   NULL;
	#if CFG_AUDIO_EFFECT_PINGPONG_EN
    gCtrlVars.ping_pong_unit.ct      = NULL;
	gCtrlVars.ping_pong_unit.s       = NULL;
    #endif
	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
    gCtrlVars.auto_wah_unit.ct = NULL;
    #endif
    //expand
	for(i = 0; i < sizeof(expander_unit_aggregate)/sizeof(expander_unit_aggregate[0]); i++)
	{
		expander_unit_aggregate[i]->ct		= NULL;
	}
    //drc
    for(i = 0; i < sizeof(drc_unit_aggregate)/sizeof(drc_unit_aggregate[0]); i++)
	{
		drc_unit_aggregate[i]->ct		    = NULL;
	}
	 //eq
    for(i = 0; i < sizeof(eq_unit_aggregate)/sizeof(eq_unit_aggregate[0]); i++)
	{
		eq_unit_aggregate[i]->ct		    = NULL;
	}
    #if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
    for(i = 0; i < sizeof(eq_drc_unit)/sizeof(eq_drc_unit[0]); i++)
     {
	     eq_drc_unit[i]->ct  = NULL;
     }
   #endif

    #if CFG_AUDIO_EFFECT_FADER_EN
    AudioEffectFaderDenit(&gCtrlVars.fader_unit);
    #endif

	#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	gCtrlVars.freq_shifter_fine_unit.ct = NULL;
	#endif

	#if CFG_AUDIO_EFFECT_FLANGER_EN
	gCtrlVars.flanger_uint.ct = NULL;
	#endif

	#if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	gCtrlVars.overdrive_unit.ct = NULL;
	#endif

	#if CFG_AUDIO_EFFECT_DISTORTION_EN
	gCtrlVars.distortion_unit.ct = NULL;
	#endif
    #if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
    gCtrlVars.pitch_detector_unit.ct = NULL;
    #endif

    #if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
	gCtrlVars.beat_tracker_unit.ct = NULL;
    #endif
	#if CFG_AUDIO_EFFECT_COMPANDER_EN
	gCtrlVars.mic_compander_unit.ct           = NULL;
	#endif
}

/*
****************************************************************
* 音效模块初始化
*
*
****************************************************************
*/
void AudioEffectsInit(void)
{
	DBG("%s\n",__func__);
	#if CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN
	AudioEffectReverbProInit(&gCtrlVars.reverb_pro_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif
	
	#if CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN
	AudioEffectExpanderInit(&gCtrlVars.music_expander_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_MUSIC_SILENCE_DECTOR_EN
	gCtrlVars.MusicAudioSdct_unit.enable = 1;
	AudioEffectSilenceDectorInit(&gCtrlVars.MusicAudioSdct_unit,gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_MUSIC_DELAY_EN
	AudioEffectPcmDelayInit(&gCtrlVars.music_delay_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN
	AudioEffectExciterInit(&gCtrlVars.music_exciter_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN
	AudioEffectPitchShifterProInit(&gCtrlVars.pitch_shifter_pro_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN
	AudioEffectExpanderInit(&gCtrlVars.mic_expander_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_NS_2MIC_EN
	AudioEffectNs2MicInit(&gCtrlVars.ns_2mic_unit);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_AEC_EN
	gCtrlVars.mic_aec_unit.enable = 1;
	AudioEffectAecInit(&gCtrlVars.mic_aec_unit, 1, gCtrlVars.sample_rate);
	#endif
	
    #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN
	AudioEffectFreqShifterInit(&gCtrlVars.freq_shifter_unit);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	AudioEffectFreqShifterFineInit(&gCtrlVars.freq_shifter_fine_unit,gCtrlVars.sample_rate);
    #endif
	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN
	AudioEffectHowlingSuppressorInit(&gCtrlVars.howling_dector_unit);
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
	AudioEffectHowlingSuppressorFineInit(&gCtrlVars.howling_dector_fine_unit,gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_MIC_SILENCE_DECTOR_EN
	gCtrlVars.MicAudioSdct_unit.enable = 1;
	AudioEffectSilenceDectorInit(&gCtrlVars.MicAudioSdct_unit,gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN
	AudioEffectPitchShifterInit(&gCtrlVars.pitch_shifter_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN
	AudioEffectAutoTuneInit(&gCtrlVars.auto_tune_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN
	AudioEffectVoiceChangerInit(&gCtrlVars.voice_changer_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN
	AudioEffectVoiceChangerProInit(&gCtrlVars.voice_changer_pro_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_ECHO_EN
	AudioEffectEchoInit(&gCtrlVars.echo_unit,  gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_EN
	AudioEffectReverbInit(&gCtrlVars.reverb_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN
	AudioEffectPlateReverbInit(&gCtrlVars.plate_reverb_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif	
	
	#if CFG_AUDIO_EFFECT_VOCAL_CUT_EN
	AudioEffectVocalCutInit(&gCtrlVars.vocal_cut_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN
    AudioEffectVocalRemoveInit(&gCtrlVars.vocal_remove_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_CHORUS_EN
    AudioEffectChorusInit(&gCtrlVars.chorus_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_PINGPONG_EN
    AudioEffectPingPongInit(&gCtrlVars.ping_pong_unit, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_AUTOWAH_EN
    AudioEffectAutoWahInit(&gCtrlVars.auto_wah_unit,gCtrlVars.sample_rate);
    #endif
	
	#if CFG_AUDIO_EFFECT_MUSIC_3D_EN
	AudioEffectThreeDInit(&gCtrlVars.music_threed_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
	AudioEffectVBInit(&gCtrlVars.music_vb_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN
	gCtrlVars.music_vb_surround_unit.enable = 1;
	AudioEffectVBSurroundInit(&gCtrlVars.music_vb_surround_unit, 0 , gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN
	AudioEffectVBClassicInit(&gCtrlVars.music_vb_classic_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	AudioEffectStereoWidenerInit(&gCtrlVars.stereo_winden_unit,gCtrlVars.sample_rate);
    #endif
	
	#if CFG_AUDIO_EFFECT_MUSIC_DRC_EN
	AudioEffectDRCInit(&gCtrlVars.music_drc_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_MIC_DRC_EN
	AudioEffectDRCInit(&gCtrlVars.mic_drc_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif
	
	#if CFG_AUDIO_EFFECT_REC_DRC_EN
	AudioEffectDRCInit(&gCtrlVars.rec_drc_unit, 1, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MUSIC_EQ_EN
	AudioEffectEQInit(&gCtrlVars.music_eq_unit, gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_PRE_EQ_EN
	AudioEffectEQInit(&gCtrlVars.mic_pre_eq_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif
	
	#if CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN
	AudioEffectEQInit(&gCtrlVars.mic_bypass_eq_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_ECHO_EQ_EN
	AudioEffectEQInit(&gCtrlVars.mic_echo_eq_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_REVERB_EQ_EN
	AudioEffectEQInit(&gCtrlVars.mic_reverb_eq_unit, gCtrlVars.adc_mic_channel_num, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_MIC_OUT_EQ_EN
	AudioEffectEQInit(&gCtrlVars.mic_out_eq_unit, 2, gCtrlVars.sample_rate);
	#endif

	#if CFG_AUDIO_EFFECT_REC_EQ_EN
	AudioEffectEQInit(&gCtrlVars.rec_eq_unit, 1, gCtrlVars.sample_rate);
	#endif
    #if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
    uint8_t i;
    for(i = 0; i < sizeof(eq_drc_unit)/sizeof(eq_drc_unit[0]); i++)
     {
       AudioEffectEqDrcInit(eq_drc_unit[i], gCtrlVars.adc_line_channel_num, gCtrlVars.sample_rate);
     }
    #endif

    #if CFG_AUDIO_EFFECT_FADER_EN
    AudioEffectFaderInit(&gCtrlVars.fader_unit,2, 1);
    #endif

    #if CFG_AUDIO_EFFECT_FLANGER_EN
    AudioEffectFlangerInit(&gCtrlVars.flanger_uint, gCtrlVars.sample_rate);
    #endif

    #if CFG_AUDIO_EFFECT_OVERDRIVER_EN
    AudioEffectOverdriveInit(&gCtrlVars.overdrive_unit, gCtrlVars.sample_rate);
    #endif

	#if CFG_AUDIO_EFFECT_DISTORTION_EN
    AudioEffectDistortionExpInit(&gCtrlVars.distortion_unit, gCtrlVars.sample_rate);
	#endif

    #if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
	AudioEffectPitchDetecorInit(&gCtrlVars.pitch_detector_unit,gCtrlVars.sample_rate);
    #endif

    #if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
	AudioEffectBeatTrackerInit(&gCtrlVars.beat_tracker_unit,gCtrlVars.adc_line_channel_num,gCtrlVars.sample_rate);
    #endif

	#if  CFG_AUDIO_EFFECT_COMPANDER_EN
	AudioEffectCompanderInit(&gCtrlVars.mic_compander_unit,gCtrlVars.adc_mic_channel_num,gCtrlVars.sample_rate);
    #endif
}
/*
****************************************************************
* blue ns音效初始化
* only mono
* support 128,256,512
****************************************************************
*/
void AudioEffectBlueNSInit(BlueNsUnit *unit,uint16_t block_size)
{
#if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN || CFG_AUDIO_EFFECT_HFP_NS_EN

	unit->block_size = block_size;

    if(!unit->enable)
	{
		return;
	}

	{
		if((unit->block_size == 128)&&(unit->ct_128 == NULL))
		{
		  if(DynamicStartAddr + BLUE_NS_128_SIZE <= DynamicEndAddr)
			{
			    PrintMallocMap(EFF_BLUE_NS,unit,BLUE_NS_128_SIZE);
				unit->ct_128 = (BlueNSContext128 *)DynamicStartAddr;
				DynamicStartAddr += BLUE_NS_128_SIZE;

			}
			else
			{
		   	   PrintMallocFail(EFF_BLUE_NS,unit,BLUE_NS_128_SIZE);
			   unit->enable = 0;
			}
		}
		else if((unit->block_size == 256)&&(unit->ct_256 == NULL))
		{
			  if(DynamicStartAddr + BLUE_NS_256_SIZE <= DynamicEndAddr)
				{
				    PrintMallocMap(EFF_BLUE_NS,unit,BLUE_NS_256_SIZE);
					unit->ct_256 = (BlueNSContext256 *)DynamicStartAddr;
					DynamicStartAddr += BLUE_NS_256_SIZE;

				}
				else
				{
			   	   PrintMallocFail(EFF_BLUE_NS,unit,BLUE_NS_256_SIZE);
				   unit->enable = 0;
				}
		}
		else if((unit->block_size == 512)&&(unit->ct_512 == NULL))
		{
			  if(DynamicStartAddr + BLUE_NS_512_SIZE <= DynamicEndAddr)
				{
				    PrintMallocMap(EFF_BLUE_NS,unit,BLUE_NS_512_SIZE);
					unit->ct_512 = (BlueNSContext512 *)DynamicStartAddr;
					DynamicStartAddr += BLUE_NS_512_SIZE;

				}
				else
				{
			   	   PrintMallocFail(EFF_BLUE_NS,unit,BLUE_NS_128_SIZE);
				   unit->enable = 0;
				}
		}
		else
		{
			APP_DBG("BlueNSContext  mem ok!\n");
		}

		{
			if((unit->block_size == 128)&&(unit->ct_128 == NULL))
			{
				APP_DBG("BlueNSContext128 mem malloc err! %ld\n",BLUE_NS_128_SIZE);
			}

			if((unit->block_size == 256)&&(unit->ct_256 == NULL))
			{
				APP_DBG("BlueNSContext256 mem malloc err! %ld\n",BLUE_NS_256_SIZE);
			}

			if((unit->block_size == 512)&&(unit->ct_512 == NULL))
			{
				APP_DBG("BlueNSContext512 mem malloc err! %ld\n",BLUE_NS_512_SIZE);
			}
		}
	}


	{
		if(unit->block_size == 128)
		{
			if(unit->ct_128 != NULL)
			{
			  blue_ns_init_128(unit->ct_128);
			  DBG("blue_ns_init_128\n");
			}
			else
			{
			  unit->enable = 0;
			}
		}

		if(unit->block_size == 256)
		{
			if(unit->ct_256 != NULL)
			{
			  blue_ns_init_256(unit->ct_256);
			  DBG("blue_ns_init_256\n");
			}
			else
			{
			  unit->enable = 0;
			}
		}

		if(unit->block_size == 512)
		{
			if(unit->ct_512 != NULL)
			{
			  blue_ns_init_512(unit->ct_512);
			  DBG("blue_ns_init_512\n");
			}
			else
			{
			  unit->enable = 0;
			}
		}
	}
#endif
}
/*
****************************************************************
* blue ns主循环处理函数
*
*
****************************************************************
*/
void AudioEffectBlueNSApply(BlueNsUnit *unit, int16_t *pcm_in, int16_t *pcm_out)
{
#if CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN || CFG_AUDIO_EFFECT_HFP_NS_EN
	if(unit->enable==0) return;

	if((unit->block_size == 128)&&(unit->ct_128 != NULL))
	{
		blue_ns_run_128(unit->ct_128,pcm_in,pcm_out,unit->ns_level);
	}
	else if((unit->block_size == 256)&&(unit->ct_256 != NULL))
	{
		blue_ns_run_256(unit->ct_256,pcm_in,pcm_out,unit->ns_level);
	}
	else if((unit->block_size == 512)&&(unit->ct_512 != NULL))
	{
		blue_ns_run_512(unit->ct_512,pcm_in,pcm_out,unit->ns_level);
	}
	else
	{
		return;
	}
#endif
}

/*
****************************************************************
* compander音效初始化
*
*
****************************************************************
*/
void AudioEffectCompanderInit(CompanderUnit *unit,uint8_t channel, uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_COMPANDER_EN
	//------------------------------//
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + COMPANDER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_COMPADER,unit,COMPANDER_SIZE);
			unit->ct = (CompanderContext *)DynamicStartAddr;
			DynamicStartAddr += COMPANDER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_COMPADER,unit,COMPANDER_SIZE);
		   unit->enable = 0;
		}
	}
	if(unit->ct != NULL)
	{
		compander_init(unit->ct,channel,sample_rate,
		unit->threshold,unit->ratio_below,unit->ratio_above,unit->attack_time,unit->release_time);
	}
#endif

}

/*
****************************************************************
* Compander主循环处理函数
*
*
****************************************************************
*/
void AudioEffectCompanderApply(CompanderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_COMPANDER_EN
	uint32_t pregain;
	if((unit->enable) && (unit->ct != NULL))
	{
		if(pcm_in && pcm_out)
		{
		  pregain	= roboeffect_db_to_scaling(unit->pregain/100,SCALING_Q12_MAX);
		  compander_apply(unit->ct, pcm_in,pcm_out,n,pregain);
		}
	}
#endif
}

void AudioEffectCompanderApply24(CompanderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_COMPANDER_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		if(pcm_in && pcm_out)
		{
		  compander_apply24(unit->ct, pcm_in,pcm_out,n,unit->pregain);
		}
	}
#endif
}

/*
****************************************************************
* low level compressor音效初始化
*
*
****************************************************************
*/
void AudioEffectLowLevelCompressorInit(LowLevelCompressorUnit *unit,uint8_t channel, uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_LOW_LEVEL_COMPRESSOR_EN
	//------------------------------//
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + LOW_LEVEL_COMPRESSOR_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_LOWLEVEL_COMPRESS,unit,LOW_LEVEL_COMPRESSOR_SIZE);
			unit->ct = (LowLevelCompressorContext *)DynamicStartAddr;
			DynamicStartAddr += LOW_LEVEL_COMPRESSOR_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_LOWLEVEL_COMPRESS,unit,LOW_LEVEL_COMPRESSOR_SIZE);
		   unit->enable = 0;
		}
	}
	if(unit->ct != NULL)
	{
		low_level_compressor_init(unit->ct,channel,sample_rate,
		unit->threshold,unit->gain,unit->attack_time,unit->release_time);
	}
#endif

}

/*
****************************************************************
* low level compressor主循环处理函数
*
*
****************************************************************
*/
void AudioEffectLowLevelCompressorApply(LowLevelCompressorUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_LOW_LEVEL_COMPRESSOR_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		if(pcm_in && pcm_out)
		{
			low_level_compressor_apply(unit->ct, pcm_in,pcm_out,n);
		}
	}
#endif
}
/*
****************************************************************
* low level compressor24主循环处理函数
*
*
****************************************************************
*/
void AudioEffectLowLevelCompressorApply24(LowLevelCompressorUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_LOW_LEVEL_COMPRESSOR_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		if(pcm_in && pcm_out)
		{
			low_level_compressor_apply24(unit->ct, pcm_in,pcm_out,n);
		}
	}
#endif
}
/*
****************************************************************
* Overdrive Poly 音效初始化
* only mono
*
****************************************************************
*/
#if CFG_AUDIO_EFFECT_OVERDRIVER_POLY_EN
void AudioEffectOverdrivePolyInit(OverdrivePolyUnit *unit,  uint32_t sample_rate)
{
	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + OVERDRIVER_POLY_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_OVERDRIVER_POLY,unit,OVERDRIVER_POLY_SIZE);
			unit->ct = (OverdrivePolyContext *)DynamicStartAddr;
			DynamicStartAddr += OVERDRIVER_POLY_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_OVERDRIVER_POLY,unit,OVERDRIVER_POLY_SIZE);
		   unit->enable = 0;
		}
	}
	if(unit->ct != NULL)
	{
		overdrive_poly_init(unit->ct, sample_rate);

	}

}
/*
****************************************************************
* Overdrive poly主循环处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectOverdrivePolyApply(OverdrivePolyUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{

	if((unit->enable) && (unit->ct != NULL))
	{
		overdrive_poly_apply(unit->ct, pcm_in, pcm_out, n,unit->gain,unit->out_level);
	}

}
#endif //#if CFG_AUDIO_EFFECT_OVERDRIVER_POLY_EN
/*
****************************************************************
* DistortionDS1主循环处理函数 for mono
*
*
****************************************************************
*/
#if CFG_AUDIO_EFFECT_DISTORTION_DS1_EN

void AudioEffectDistortionDS1Apply(DistortionDS1Unit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{

	if((unit->enable) && (unit->ct != NULL))
	{
		distortion_ds1_apply(unit->ct, pcm_in, pcm_out, n, unit->out_level);
	}
}
/*
****************************************************************
* DistortionDS1配置处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectDistortionDS1Configer(DistortionDS1Unit *unit)
{

	if((unit->enable) && (unit->ct != NULL))
	{
		distortion_ds1_configure_distortion(unit->ct, unit->distortion_level);
	}
}
/*
****************************************************************
* DistortionDS1 音效初始化
*
*
****************************************************************
*/
void AudioEffectDistortionDS1Init(DistortionDS1Unit *unit,  int32_t sample_rate)
{

	if(!unit->enable)
	{
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + DISTORTION_DS1_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_DISTORTION_1,unit,DISTORTION_DS1_SIZE);
			unit->ct = (DistortionDS1Context *)DynamicStartAddr;
			DynamicStartAddr += DISTORTION_DS1_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_DISTORTION_1,unit,DISTORTION_DS1_SIZE);
		   unit->enable = 0;
		}
	}
	if(unit->ct != NULL)
	{
		distortion_ds1_init(unit->ct, sample_rate, unit->distortion_level);
	}

}
#endif //#if CFG_AUDIO_EFFECT_DISTORTION_DS1_EN
/*
****************************************************************
* BeatTracker音效初始化
*
*
****************************************************************
*/
void AudioEffectBeatTrackerInit(BeatTrackerUnit *unit, int32_t channel, int32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
    if(!unit->enable)
	{
		return;
	}

    if(sample_rate< 32000)
    {
    	DBG("Err ,sample rate >=32000 \n");
    	return;

    }

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + BEAT_TRACKER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_BEAT_TRACKER,unit,BEAT_TRACKER_SIZE);
			unit->ct = (BeatTrackerContext *)DynamicStartAddr;
			DynamicStartAddr += BEAT_TRACKER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_BEAT_TRACKER,unit,BEAT_TRACKER_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		beat_tracker_init(unit->ct,channel,sample_rate,unit->silence_threshold);
	}
#endif
}
/*
****************************************************************
* BeatTracker主循环处理函数
*
*
****************************************************************
*/
void AudioEffectBeatTrackerApply(BeatTrackerUnit *unit, int16_t *pcm_in)
{
#if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN

	if((unit->enable) && (unit->ct != NULL))
	{
		beat_tracker_detect(unit->ct, (int16_t *)pcm_in);
	}
#endif
}
/*
****************************************************************
* BeatTracker BPM获取函数
*
*
****************************************************************
*/
void AudioEffectBeatTrackerGetBPM(BeatTrackerUnit *unit)
{
#if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN

	if((unit->enable) && (unit->ct != NULL))
	{
		unit->bpm = beat_tracker_get_bpm(unit->ct);
	}
#endif
}
/*
****************************************************************
* FreqShifter fine音效初始化
*
*
****************************************************************
*/
void AudioEffectFreqShifterFineInit(FreqShifterFineUnit *unit, int32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
    if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + FADER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_FREQ_SHIFT_FINE,unit,FREQSHIFTER_FINE_SIZE);
			unit->ct = (FreqShifterFineContext *)DynamicStartAddr;
			DynamicStartAddr += FADER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_FREQ_SHIFT_FINE,unit,FREQSHIFTER_FINE_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		freqshifter_fine_init(unit->ct,sample_rate,unit->deltaf);
	}
#endif
}
/*
****************************************************************
* FreqShifter主循环处理函数
*
*
****************************************************************
*/
void AudioEffectFreqShifterFineApply(FreqShifterFineUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN

	if((unit->enable) && (unit->ct != NULL))
	{
		freqshifter_fine_apply(unit->ct, pcm_in, pcm_out, n);
	}
#endif

}
/*
****************************************************************
* fader音效初始化
*
*
****************************************************************
*/
void AudioEffectFaderInit(FaderUnit *unit,uint8_t channel, uint32_t fade_samples)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	//------------------------------//
	if(unit->in_ct == NULL)
	{
		if(DynamicStartAddr + FADER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_FADER,unit,FADER_SIZE);
			unit->in_ct = (FaderContext *)DynamicStartAddr;
			DynamicStartAddr += FADER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_FADER,unit,FADER_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->in_ct != NULL)
	{
		fader_init(unit->in_ct,channel,1,fade_samples);
	}
    //-------------------------------------------------------//

	if(unit->out_ct == NULL)
	{
		if(DynamicStartAddr + FADER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_FADER,unit,FADER_SIZE);
			unit->out_ct = (FaderContext *)DynamicStartAddr;
			DynamicStartAddr += FADER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_FADER,unit,FADER_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->out_ct != NULL)
	{
		fader_init(unit->out_ct,channel,2,fade_samples);
	}
	//-------------------------------------------------------//
	if((unit->out_ct != NULL)&&(unit->in_ct != NULL))
	{
		unit->enable = 1;
	}
	else
	{
		unit->enable = 0;
	}

#endif
}

void AudioEffectFaderDenit(FaderUnit *unit)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	 unit->enable = 0;

     if(unit->in_ct)
     {
    	 unit->in_ct = NULL;
     }

     if(unit->out_ct)
     {
    	 unit->out_ct = NULL;
     }
#endif
}
/*
****************************************************************
* fader主循环处理函数
*
*
****************************************************************
*/
void AudioEffectFaderInApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	if((unit->enable) && (unit->in_ct != NULL))
	{
		fader_apply(unit->in_ct, pcm_in, pcm_out, n);
	}
#endif
}
void AudioEffectFaderOutApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	if((unit->enable) && (unit->out_ct != NULL))
	{
		fader_apply(unit->out_ct, pcm_in, pcm_out, n);
	}
#endif
}
void AudioEffectFaderInApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	if((unit->enable) && (unit->in_ct != NULL))
	{
		fader_apply24(unit->in_ct, pcm_in, pcm_out, n);
	}
#endif
}
void AudioEffectFaderOutApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_FADER_EN
	if((unit->enable) && (unit->out_ct != NULL))
	{
		fader_apply24(unit->out_ct, pcm_in, pcm_out, n);
	}
#endif
}
/*
****************************************************************
* Flanger 音效初始化
*
*
****************************************************************
*/
void AudioEffectFlangerInit(FlangerUnit *unit,  uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_FLANGER_EN

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + FLANGER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_FLANGER,unit,FLANGER_SIZE);
			unit->ct = (FlangerContext *)DynamicStartAddr;
			DynamicStartAddr += FLANGER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_FLANGER,unit,FLANGER_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		flanger_init(unit->ct, sample_rate, unit->delay_length, unit->mod_depth, unit->mod_rate);

	}
#endif
}
/*
****************************************************************
* Flanger主循环处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectFlangerApply(FlangerUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_FLANGER_EN
	if((unit->enable) && (unit->ct != NULL))
	{
	  flanger_apply(unit->ct, pcm_in, pcm_out, n, unit->feedback, unit->dry, unit->wet, unit->mod_rate);
	}
#endif
}
/*
****************************************************************
* Overdrive 音效初始化
* only mono
*
****************************************************************
*/
void AudioEffectOverdriveInit(OverdriveUnit *unit,  uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_OVERDRIVER_EN

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + OVERDRIVE_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_OVERDRIVER,unit,OVERDRIVE_SIZE);
			unit->ct = (OverdriveContext *)DynamicStartAddr;
			DynamicStartAddr += OVERDRIVE_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_OVERDRIVER,unit,OVERDRIVE_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		overdrive_init(unit->ct, sample_rate, unit->threshold_compression);

	}
#endif
}
/*
****************************************************************
* Overdrive主循环处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectOverdriveApply(OverdriveUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		overdrive_apply(unit->ct, pcm_in, pcm_out, n);
	}
#endif
}
/*
****************************************************************
* DistortionExp 音效初始化
*
*
****************************************************************
*/
void AudioEffectDistortionExpInit(DistortionUnit *unit,  uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_DISTORTION_EN

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + DISTORTION_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_DISTORTION,unit,DISTORTION_SIZE);
			unit->ct = (DistortionExpContext *)DynamicStartAddr;
			DynamicStartAddr += DISTORTION_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_DISTORTION,unit,DISTORTION_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		distortion_exp_init(unit->ct, sample_rate, unit->gain);
	}
#endif
}
/*
****************************************************************
* DistortionExp主循环处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectDistortionExpApply(DistortionUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_DISTORTION_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		distortion_exp_apply(unit->ct, pcm_in, pcm_out, n, unit->gain, unit->dry, unit->wet);
	}
#endif
}
/*
****************************************************************
* pitch_detector paramater音效初始化
*
* 调试参数时可以使用按键对下面的参数进行更改，然后再调用
* 初始化应用，并且要求帧变化的消息发送一下
* 或调用一次 AudioEffectModeSel(mainAppCt.EffectMode, 2);//0=init hw,1=effect,2=hw+effect
* 以实现所有RAM的重分配
****************************************************************
*/
void AudioEffectPitchDetecorParameterInit(void)
{
#if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
	int32_t min_hz;
	APP_DBG("%s\n",__func__);
	gCtrlVars.pitch_detector_unit.pitch_min = 30;//unit: HZ MIN = 30HZ
	gCtrlVars.pitch_detector_unit.pitch_max = 2000;//unit: HZ,MAX= 2000HZ
	gCtrlVars.pitch_detector_unit.confidence_threshold = 8000;//Range: 5000~10000 for 50.00% ~ 100%
	gCtrlVars.pitch_detector_unit.confidence = 0;//result
	gCtrlVars.pitch_detector_unit.window_size = CFG_PARA_PITCH_DECT_SAMPLES_PER_FRAME;//must=2048
	//min_hz = ceil(gCtrlVars.sample_rate/gCtrlVars.pitch_detector_unit.pitch_min);
	//min_hz <<= 1;//*2
	//if(gCtrlVars.pitch_detector_unit.window_size < min_hz)
	//{
	  //APP_DBG("pitch_detector win size Default value = 2048\n");
	  //gCtrlVars.pitch_detector_unit.window_size = 2048;//MAX=2048; MIN=2*ceil(sample_rate/pitch_min)
	//}
	gCtrlVars.pitch_detector_unit.step_size = gCtrlVars.pitch_detector_unit.window_size;// <= Windows_size

	if(gCtrlVars.pitch_detector_unit.step_size>gCtrlVars.pitch_detector_unit.window_size)
	{
		APP_DBG("pitch_detector step size err! Default value = window_size\n");
		gCtrlVars.pitch_detector_unit.step_size=gCtrlVars.pitch_detector_unit.window_size;
	}



#endif
}
/*
****************************************************************
* pitch_detector 音效初始化
*
*
****************************************************************
*/
void AudioEffectPitchDetecorInit(PitchDetectorUnit *unit,  uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
    int32_t ret;

	if(!unit->enable)
	{
		return;
	}
	if(sample_rate>48000)
	{
		APP_DBG("PitchDetector SampleRate > 48000, faile!\n");
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PITCH_DECTOR_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_PITCH_DECTOR,unit,PITCH_DECTOR_SIZE);
			unit->ct = (PitchDetectorContext *)DynamicStartAddr;
			DynamicStartAddr += PITCH_DECTOR_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_PITCH_DECTOR,unit,PITCH_DECTOR_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
		ret = pitch_detector_init(unit->ct, sample_rate, unit->pitch_min,unit->pitch_max,
				            unit->window_size,unit->step_size,unit->confidence_threshold);
		if(ret !=0)
		{
			DBG("pitch_detector_init Fail\n");
			unit->enable = 0;
			unit->ct = NULL;
		}
		else
		{
			DBG("pitch_detector_init ok\n");
		}

	}
#endif
}
/*
****************************************************************
* pitch_detector主循环处理函数 for mono
*
*
****************************************************************
*/
void AudioEffectPitchDetecorApply(PitchDetectorUnit *unit, int16_t *pcm_in,uint32_t n)
{

#if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
	static uint32_t pitch_cnt = 0;
	int32_t pitch_hz;
	if((unit->enable) && (unit->ct != NULL))
	{
		pitch_hz = pitch_detector_apply(unit->ct, pcm_in,&unit->confidence);
		if(++pitch_cnt > 50)//此值越大，判断测试的结果越准确
		{
			pitch_cnt = 0;
		    DBG("conf :%ld hz:%ld\n",unit->confidence,pitch_hz);
		}
	}
#endif
}
/*
****************************************************************
* EQ_DRC音效初始化
*
*
****************************************************************
*/
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
void AudioEffectEqDrcInit(EQ_DRCUnit *unit, uint8_t channel, uint32_t sample_rate)
{

    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + EQ_DRC_STRUCT_SIZE  <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_EQ_DRC,unit,EQ_DRC_STRUCT_SIZE);
			unit->ct = (EQDRCContext *)DynamicStartAddr;
			DynamicStartAddr += EQ_DRC_STRUCT_SIZE;
		}
		else
		{
	   	   PrintMallocFail(EFF_EQ_DRC,unit,EQ_DRC_STRUCT_SIZE);
		   unit->enable = 0;
		}
	}

	if(unit->ct != NULL)
	{
	eq_drc_init(unit->ct, channel, sample_rate,
			    unit->filter_params, unit->filter_count,
				unit->drc_mode, unit->cf_type, unit->q_l, unit->q_h,
				(int32_t *)unit->fc, (int32_t *)unit->threshold, (int32_t *)unit->ratio, (int32_t *)unit->attack_tc, (int32_t *)unit->release_tc);


	}

}
/*
****************************************************************
* EQ DRC主循环处理函数
*
*
****************************************************************
*/
void AudioEffectEqDrcApply(EQ_DRCUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	uint32_t cnt = n / EQ_BUFFER_NUM_SAMPLES;
	uint32_t RemainLen = n - cnt * EQ_BUFFER_NUM_SAMPLES;
	uint32_t i = 0;
    uint32_t channel;
	if((unit->enable) && (unit->ct != NULL))
	{
		channel = unit->channel;
		eq_drc_apply(unit->ct, (int16_t *)(pcm_in), (int16_t *)(pcm_out), n, unit->pregain);
	}
}

void AudioEffectEqDrcApply24(EQ_DRCUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
	uint32_t cnt = n / EQ_BUFFER_NUM_SAMPLES;
	uint32_t RemainLen = n - cnt * EQ_BUFFER_NUM_SAMPLES;
	uint32_t i = 0;
    uint32_t channel;
	if((unit->enable) && (unit->ct != NULL))
	{
		channel = unit->channel;
		eq_drc_apply24(unit->ct, (int16_t *)(pcm_in), (int16_t *)(pcm_out), n, unit->pregain);
	}
}
/*
****************************************************************
* EQ DRC滤波器配置函数
*
*
****************************************************************
*/
void AudioEffectEqDrcFilterConfigForEq(EQ_DRCUnit *unit, uint32_t sample_rate)
{

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct != NULL)
	{
        eq_drc_configure_filters(unit->ct, sample_rate, unit->filter_params, unit->filter_count);
	}
}
void AudioEffectEqDrcFilterConfig(EQ_DRCUnit *unit, uint32_t sample_rate)
{

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct != NULL)
	{
	  eq_drc_init(unit->ct, unit->channel, sample_rate,
			    unit->filter_params, unit->filter_count,
				unit->drc_mode, unit->cf_type, unit->q_l, unit->q_h,
				unit->fc, unit->threshold, unit->ratio, unit->attack_tc, unit->release_tc);

	  eq_drc_configure_filters(unit->ct, sample_rate, unit->filter_params, unit->filter_count);
	}
}
#endif

#if CFG_AUDIO_EFFECT_NS_2MIC_EN
void AudioEffectProcessAECDemo(int16_t *mic_in, int16_t *ref_in, int16_t *pcm_out, uint32_t n)
{
	AudioEffectNS2MicAECApply(&gCtrlVars.ns_2mic_unit, mic_in, ref_in, pcm_out, n);
}

void AudioEffectProcessNSDemo(int16_t *mic_in, int16_t *pcm_out, uint32_t n)
{
	AudioEffectNS2MicNSApply(&gCtrlVars.ns_2mic_unit, mic_in, pcm_out, n);

	#if CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN
	//AudioEffectExpanderApply(&gCtrlVars.mic_expander_unit, pcm_out, pcm_out, n);
	#endif
	
	#if CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN
	AudioEffectPregainApply(&gCtrlVars.aux_gain_control_unit, pcm_out, pcm_out, n, gCtrlVars.adc_line_channel_num);		
	#endif

}
#endif

/*
****************************************************************
* Pcm Delay音效初始化
*
*
****************************************************************
*/
void AudioEffectPcmDelayInit(PcmDelayUnit *unit, uint8_t channel, uint32_t sample_rate)
{
	uint32_t size;
	
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->high_quality)
	{
		size = unit->max_delay_samples*2*channel;
	}
	else
	{
		size = ceil(unit->max_delay_samples/32)*19*channel+64;;
		       
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PCM_DELAY_SIZE + size <= DynamicEndAddr)
		{						
		    PrintMallocMap(EFF_PCM_DELAY,unit,PCM_DELAY_SIZE);
			unit->ct = (PCMDelay *)DynamicStartAddr;
			DynamicStartAddr += PINGPONG_SIZE;
			
            unit->s_buf= (uint8_t *)DynamicStartAddr;
			DynamicStartAddr += size;			
		}
		else
		{
	   	   PrintMallocFail(EFF_PCM_DELAY,unit,PCM_DELAY_SIZE); 
		   unit->enable = 0;
		}			
	}
	
	if(unit->ct != NULL)
	{
		pcm_delay_init(unit->ct, channel, unit->max_delay_samples, unit->high_quality, unit->s_buf);
	}
}
/*
****************************************************************
* Exciter音效初始化
*
*
****************************************************************
*/
void AudioEffectExciterInit(ExciterUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + EXCITER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_EXCITER,unit,EXCITER_SIZE);
			
			unit->ct = (ExciterContext *)DynamicStartAddr;
			
			DynamicStartAddr += EXCITER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_EXCITER,unit,EXCITER_SIZE); 
		   unit->enable = 0;
		}
	}
		
	if(unit->ct != NULL)
	{
		exciter_init(unit->ct, channel, sample_rate, unit->f_cut);
	}
}
#if CFG_AUDIO_EFFECT_MIC_AEC_EN
/*
****************************************************************
* Aec音效初始化
*
*
****************************************************************
*/
void AudioEffectAecInit(AecUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + AEC_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_AEC,unit,AEC_SIZE);
			
			unit->ct = (BlueAECContext *)DynamicStartAddr;
			
			DynamicStartAddr += AEC_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_AEC,unit,AEC_SIZE); 
		   unit->enable = 0;
		}
	}
		
	if(unit->ct != NULL)
	{
		blue_aec_init(unit->ct, unit->es_level, unit->ns_level);
	}
}
#endif

#if CFG_AUDIO_EFFECT_NS_2MIC_EN
/*
****************************************************************
* ns_2mic音效初始化
*
*
****************************************************************
*/
void AudioEffectNs2MicInit(ns2micUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}

	if(unit->mic_num == 2)
	{
		if((unit->bf_ct == NULL) && (unit->aec1_ct == NULL)  && (unit->aec2_ct == NULL))
		{
			if(DynamicStartAddr + BEAMFORM_SIZE +  BLUE_AEC_SIZE + BLUE_AEC_SIZE <= DynamicEndAddr)
			{
				PrintMallocMap(EFF_NS_2MIC,unit,BEAMFORM_SIZE +  BLUE_AEC_SIZE + BLUE_AEC_SIZE);
				unit->bf_ct = (BeamformingContext *)DynamicStartAddr;
				DynamicStartAddr += BEAMFORM_SIZE;
				unit->aec1_ct = (BlueNSContext *)DynamicStartAddr;
				DynamicStartAddr += BLUE_AEC_SIZE;
				unit->aec2_ct = (BlueNSContext *)DynamicStartAddr;
				DynamicStartAddr += BLUE_AEC_SIZE;

			}
			else
			{
			   PrintMallocFail(EFF_NS_2MIC,unit,BEAMFORM_SIZE + BLUE_AEC_SIZE + BLUE_AEC_SIZE);
			   unit->enable = 0;
			}
		}

		if((unit->bf_ct != NULL) && (unit->aec1_ct != NULL)  && (unit->aec2_ct != NULL))
		{
			beamforming_init(unit->bf_ct, 2, gCtrlVars.sample_rate);
			//blue_aec_init(unit->aec1_ct, unit->es_level, unit->ns_level);
			//blue_aec_init(unit->aec2_ct, unit->es_level, unit->ns_level);
			blue_ns_init_128(unit->aec1_ct);
			blue_ns_init_128(unit->aec2_ct);
		}
	}
	else
	{
		if(unit->aec1_ct == NULL)
		{
			if(DynamicStartAddr + BLUE_AEC_SIZE <= DynamicEndAddr)
			{
				PrintMallocMap(EFF_NS_2MIC,unit,BLUE_AEC_SIZE);
				unit->aec1_ct = (BlueNSContext *)DynamicStartAddr;
				DynamicStartAddr += BLUE_AEC_SIZE;
			}
			else
			{
			   PrintMallocFail(EFF_NS_2MIC,unit,BLUE_AEC_SIZE);
			   unit->enable = 0;
			}
		}
		if(unit->aec1_ct != NULL)
		{
			blue_ns_init_128(unit->aec1_ct);
		}
	}
}
#endif
/*
****************************************************************
* Expander音效初始化
*
*
****************************************************************
*/
void AudioEffectExpanderInit(ExpanderUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + EXPANDER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_EXPAND,unit,EXPANDER_SIZE);
			
			unit->ct = (ExpanderContext *)DynamicStartAddr;
			
			DynamicStartAddr += EXPANDER_SIZE;

		}
		else
		{
	   	   PrintMallocFail(EFF_EXPAND,unit,EXPANDER_SIZE); 
		   unit->enable = 0;
		}
	}
		
	if(unit->ct != NULL)
	{
		expander_init(unit->ct,  channel, sample_rate,
								 unit->threshold,
								 unit->ratio,
								 unit->attack_time,
								 unit->release_time);
	}
}
/*
****************************************************************
* Expander音效配置函数
* 1，适用于实时调节的场合
*
****************************************************************
*/
void AudioEffectExpanderConfig(ExpanderUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}	
	
	if(unit->ct != NULL)
	{
		expander_set_threshold(unit->ct,  unit->threshold);
	}
}
/*
****************************************************************
* FreqShifter音效初始化
*
*
****************************************************************
*/
void AudioEffectFreqShifterInit(FreqShifterUnit *unit)
{
    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + FREQSHIFTER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_FREQ_SHIFTER,unit,FREQSHIFTER_SIZE);
			
			unit->ct = (FreqShifterContext *)DynamicStartAddr;
			
			DynamicStartAddr += FREQSHIFTER_SIZE;

		}
		else
		{
			PrintMallocFail(EFF_FREQ_SHIFTER,unit,FREQSHIFTER_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		freqshifter_init(unit->ct,unit->deltaf);  
	}
}
/*
****************************************************************
* HowlingDector音效初始化
*
*
****************************************************************
*/
void AudioEffectHowlingSuppressorInit(HowlingDectorUnit *unit)
{

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + HOWLING_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_HOWLING_DETOR,unit,HOWLING_SIZE);
			unit->ct = (HowlingContext *)DynamicStartAddr;
			DynamicStartAddr += HOWLING_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_HOWLING_DETOR,unit,HOWLING_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		howling_suppressor_init(unit->ct, unit->suppression_mode);
	}
}

/*
****************************************************************
* HowlingDector Fine音效初始化
*
*
****************************************************************
*/
void AudioEffectHowlingSuppressorFineInit(HowlingDectorFineUnit *unit,uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
    if(!unit->enable)
	{
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + HOWLING_FINE_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_HOWLING_DETOR_FINE,unit,HOWLING_FINE_SIZE);
			unit->ct = (HowlingFineContext *)DynamicStartAddr;
			DynamicStartAddr += HOWLING_FINE_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_HOWLING_DETOR_FINE,unit,HOWLING_FINE_SIZE);
			unit->enable = 0;
	   	}
	}

	if(unit->ct != NULL)
	{
		howling_suppressor_fine_init(unit->ct, sample_rate);
	}
#endif
}
/*
****************************************************************
* SilenceDector音效初始化
*
*
****************************************************************
*/
void AudioEffectSilenceDectorInit(SilenceDetectorUnit *unit,uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + SILENCE_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_SILENCE_DETOR,unit,SILENCE_SIZE);
			unit->ct = (SilenceDetectorContext *)DynamicStartAddr;
			DynamicStartAddr += SILENCE_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_SILENCE_DETOR,unit,SILENCE_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		silence_detector_init(unit->ct, channel, sample_rate);
	}
}
/*
****************************************************************
* PitchShifter音效初始化
*
*
****************************************************************
*/
void AudioEffectPitchShifterInit(PitchShifterUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PS_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_PITCH,unit,PS_SIZE);
			unit->ct = (PSContext *)DynamicStartAddr;
			DynamicStartAddr += PS_SIZE;		
		}
		else
		{
			PrintMallocFail(EFF_PITCH,unit,PS_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		//unit->ct->w = 300;//////改善延时!!!!!!!!!!!!!
		pitch_shifter_init(unit->ct, channel, sample_rate, unit->semitone_steps, CFG_MIC_PITCH_SHIFTER_FRAME_SIZE);
		gCtrlVars.SamplesPerFrame = CFG_MIC_PITCH_SHIFTER_FRAME_SIZE / 2;
	}
}
/*
****************************************************************
* PitchShifterPro音效初始化
*
*
****************************************************************
*/
void AudioEffectPitchShifterProInit(PitchShifterProUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(gCtrlVars.CpuMaxFreq == 240)
	{
		unit->enable = 0;
		return;
	}
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PS_PRO_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_PITCH_PRO,unit,PS_PRO_SIZE);
			unit->ct = (PitchShifterProContext *)DynamicStartAddr;
			DynamicStartAddr += PS_PRO_SIZE;		
		}
		else
		{
			PrintMallocFail(EFF_PITCH_PRO,unit,PS_PRO_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		pitch_shifter_pro_init(unit->ct, channel, sample_rate, unit->semitone_steps, CFG_MUSIC_PITCH_SHIFTER_PRO_FRAME_SIZE);
		gCtrlVars.SamplesPerFrame = CFG_MUSIC_PITCH_SHIFTER_PRO_FRAME_SIZE;
	}
}
/*
****************************************************************
* PitchShifter音效参数配置
* 1，适用于实时调节的场合
*
****************************************************************
*/
void AudioEffectPitchShifterConfig(PitchShifterUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct != NULL)
	{
		pitch_shifter_configure(unit->ct, unit->semitone_steps);
	}
}

/*
****************************************************************
* PitchShifterPro音效参数配置
* 1，适用于实时调节的场合
*
****************************************************************
*/
void AudioEffectPitchShifterProConfig(PitchShifterProUnit *unit, uint8_t channel, uint32_t sample_rate)
{
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct != NULL)
	{
		pitch_shifter_pro_init(unit->ct, channel, sample_rate, unit->semitone_steps, CFG_MUSIC_PITCH_SHIFTER_PRO_FRAME_SIZE);
	}
}

/*
****************************************************************
* AutoTune音效初始化
*
*
****************************************************************
*/
void AudioEffectAutoTuneInit(AutoTuneUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
    	 unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + AUTOTUNE_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_AUTO_TUNE,unit,AUTOTUNE_SIZE);
			unit->ct = (AutoTuneContext *)DynamicStartAddr;
			DynamicStartAddr += AUTOTUNE_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_AUTO_TUNE,unit,AUTOTUNE_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		gCtrlVars.SamplesPerFrame = 256;
		auto_tune_init(unit->ct, channel, sample_rate, unit->key, gCtrlVars.SamplesPerFrame);
	}
}
/*
****************************************************************
* VoiceChanger音效初始化
*
*
****************************************************************
*/
void AudioEffectVoiceChangerInit(VoiceChangerUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VOICECHANGER_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VOICE_CHANGE,unit,VOICECHANGER_SIZE);
			unit->ct = (VoiceChangerContext *)DynamicStartAddr;
			DynamicStartAddr += VOICECHANGER_SIZE;
			
		}
		else
		{
			PrintMallocFail(EFF_VOICE_CHANGE,unit,VOICECHANGER_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		voice_changer_init(unit->ct, channel, sample_rate, unit->pitch_ratio, unit->formant_ratio);
		gCtrlVars.SamplesPerFrame = VC_FRAME_SIZE;
	}
}
/*
****************************************************************
* VoiceChangerPro音效初始化
*
*
****************************************************************
*/
void AudioEffectVoiceChangerProInit(VoiceChangerProUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VOICECHANGER_PRO_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VOICE_CHANGE_PRO,unit,VOICECHANGER_PRO_SIZE);
			unit->ct = (VoiceChangerProContext *)DynamicStartAddr;
			DynamicStartAddr += VOICECHANGER_PRO_SIZE;
			
		}
		else
		{
			PrintMallocFail(EFF_VOICE_CHANGE_PRO,unit,VOICECHANGER_PRO_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		gCtrlVars.SamplesPerFrame = 256;
		voice_changer_pro_init(unit->ct, sample_rate, gCtrlVars.SamplesPerFrame, unit->pitch_ratio, unit->formant_ratio);				
	}
}
/*
****************************************************************
* Echo音效初始化
*
*
****************************************************************
*/
void AudioEffectEchoInit(EchoUnit *unit, uint8_t channel, uint32_t sample_rate)
{
	uint32_t size;
	
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}

	size = ceil(unit->max_delay_samples/32)*19+64;
    if(unit->quality_mode==1)
    {
    	size = 	unit->max_delay_samples*2;
    }
	if(unit->ct == NULL)
	{	
		if(DynamicStartAddr + ECHO_SIZE + size <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_ECHO,unit,size+ECHO_SIZE);
			unit->ct = (EchoContext *)DynamicStartAddr;
			DynamicStartAddr += ECHO_SIZE;
			unit->s_buf = (uint8_t *)DynamicStartAddr;
			DynamicStartAddr += size;
		}
		else
		{
			PrintMallocFail(EFF_ECHO,unit,size+ECHO_SIZE);
			unit->enable = 0;
	   	}			
	}
		
	if(unit->ct != NULL)
	{
		echo_init(unit->ct, channel, sample_rate, unit->fc, unit->max_delay_samples, unit->quality_mode, unit->s_buf);
	}
}
/*
****************************************************************
* Reverb音效初始化
*
*
****************************************************************
*/
void AudioEffectReverbInit(ReverbUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + REVERB_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_REVERB,unit,REVERB_SIZE);
			unit->ct = (ReverbContext *)DynamicStartAddr;
			DynamicStartAddr += REVERB_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_REVERB,unit,REVERB_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
		reverb_init(unit->ct, channel, sample_rate);
		reverb_configure(unit->ct, unit->dry_scale, unit->wet_scale, unit->width_scale, unit->roomsize_scale, unit->damping_scale);
	}
}
/*
****************************************************************
* Reverb音效配置函数
* 1，适用于实时调节的场合
*
****************************************************************
*/
void AudioEffectReverbConfig(ReverbUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}	
	
	if(unit->ct != NULL)
	{
		reverb_configure(unit->ct, unit->dry_scale, unit->wet_scale, unit->width_scale, unit->roomsize_scale, unit->damping_scale);
	}
}
/*
****************************************************************
* PlateReverb音效初始化
*
*
****************************************************************
*/
void AudioEffectPlateReverbInit(PlateReverbUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PLATE_REVERB_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_PLATE_REVERB,unit,PLATE_REVERB_SIZE);
			unit->ct = (PlateReverbContext *)DynamicStartAddr;
			DynamicStartAddr += PLATE_REVERB_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_PLATE_REVERB,unit,PLATE_REVERB_SIZE);
			unit->enable = 0;
	   	}		
	}
		
	if(unit->ct != NULL)
	{
	    plate_reverb_init(unit->ct, channel, sample_rate,unit->highcut_freq,unit->modulation_en);		
        plate_reverb_configure(unit->ct, unit->predelay, unit->diffusion, unit->decay, unit->damping, unit->wetdrymix);		
	}
}

void AudioEffectPlateReverbConfig(PlateReverbUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}	
	
	if(unit->ct != NULL)
	{
		plate_reverb_configure(unit->ct, unit->predelay, unit->diffusion, unit->decay, unit->damping, unit->wetdrymix);		
	}
}
/*
****************************************************************
* ReverbPro音效初始化
*
*
****************************************************************
*/
void AudioEffectReverbProInit(ReverbProUnit *unit, uint8_t channel, uint32_t sample_rate)
{
	int32_t real_size=0,len=0;
	
	if(gCtrlVars.CpuMaxFreq == 240)
	{
		unit->enable = 0;
		return;
	}
    if(unit->channel==0)
    {
    	 unit->channel = channel;
    }

	channel = unit->channel;
	
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(sample_rate>44100)
		{
			DBG("Pro Reverb sample must <= 44100\n");
		}
		if(sample_rate == 44100)
		{
			if(DynamicStartAddr + MAX_REVERB_PRO_CONTEXT_SIZE_44100 <= DynamicEndAddr)
			{
				PrintMallocMap(EFF_REVERB_PRO,unit,REVERB_PRO_SIZE);
				unit->ct = (uint8_t *)DynamicStartAddr;
				DynamicStartAddr += MAX_REVERB_PRO_CONTEXT_SIZE_44100;

				len = MAX_REVERB_PRO_CONTEXT_SIZE_44100;
			}
			else
			{
				PrintMallocFail(EFF_REVERB_PRO,unit,REVERB_PRO_SIZE);
				unit->enable = 0;
			}			
		}
		else if(sample_rate == 32000)
		{
			if(DynamicStartAddr + MAX_REVERB_PRO_CONTEXT_SIZE_32000 <= DynamicEndAddr)
			{
				PrintMallocMap(EFF_REVERB_PRO,unit,REVERB_PRO_SIZE);
				unit->ct = (uint8_t *)DynamicStartAddr;
				DynamicStartAddr += MAX_REVERB_PRO_CONTEXT_SIZE_32000;

				len = MAX_REVERB_PRO_CONTEXT_SIZE_32000;
			}
			else
			{
				PrintMallocFail(EFF_REVERB_PRO,unit,REVERB_PRO_SIZE);
				unit->enable = 0;
			}
		}
	}
		
	if(unit->ct != NULL)
	{
		reverb_pro_init(unit->ct,sample_rate,unit->dry,unit->wet,unit->erwet,unit->erfactor,
			            unit->erwidth,unit->ertolate,unit->rt60,unit->delay,unit->width,unit->wander,
			            unit->spin,unit->inputlpf,unit->damplpf,unit->basslpf,unit->bassb,unit->outputlpf);

		real_size  = reverb_pro_context_size(unit->ct);

		len = len - real_size;

		//DynamicStartAddr -= len;

	}
}

/*
****************************************************************
* ReverProb音效配置函数
* 1，适用于实时调节的场合
* 2.暂时只调节干声或湿声
****************************************************************
*/
void AudioEffectReverProbConfig(ReverbProUnit *unit,uint32_t sample_rate)
{
	if((!unit->enable)||(unit->ct == NULL))
	{
		return;
	}	
	
	reverb_pro_init(unit->ct,sample_rate,unit->dry,unit->wet,unit->erwet,unit->erfactor,
							unit->erwidth,unit->ertolate,unit->rt60,unit->delay,unit->width,unit->wander,
							unit->spin,unit->inputlpf,unit->damplpf,unit->basslpf,unit->bassb,unit->outputlpf);
}

/*
****************************************************************
* VocalCut音效初始化
*
*
****************************************************************
*/
void AudioEffectVocalCutInit(VocalCutUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;
	
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VOCALCUT_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VOCALCUT,unit,VOCALCUT_SIZE);
			unit->ct = (VocalCutContext *)DynamicStartAddr;
			DynamicStartAddr += VOCALCUT_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_VOCALCUT,unit,VOCALCUT_SIZE);
			unit->enable = 0;
   	   }		
	}
		
	if(unit->ct != NULL)
	{
		vocal_cut_init(unit->ct, sample_rate);			
	}
}
/*
****************************************************************
* VocalRemove音效初始化
*
*
****************************************************************
*/
void AudioEffectVocalRemoveInit(VocalRemoveUnit *unit,  uint8_t channel, uint32_t sample_rate)
{

	if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;
	
	if(!unit->enable)
	{
		return;
	}
	//if(gCtrlVars.effect_busy)
	//{
	//	return;
	//}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VOCALREMOVE_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VOCALREMOVE,unit,VOCALREMOVE_SIZE);
			unit->ct = (VocalRemoverContext *)DynamicStartAddr;
			DynamicStartAddr += VOCALREMOVE_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_VOCALREMOVE,unit,VOCALREMOVE_SIZE);
		}
	}
		
	if(unit->ct != NULL)
	{
		vocal_remover_init(unit->ct, sample_rate,unit->lower_freq,unit->higher_freq,unit->step_size);
	}
}

/*
****************************************************************
* AutoWah音效初始化
*
*
****************************************************************
*/
void AudioEffectAutoWahInit(AutoWahUnit *unit, uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_AUTOWAH_EN
	
	if(!unit->enable)
	{
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + AUTO_WATH_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_AUTO_WATH,unit,AUTO_WATH_SIZE);
			unit->ct = (AutoWahContext *)DynamicStartAddr;
			DynamicStartAddr += AUTO_WATH_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_AUTO_WATH,unit,AUTO_WATH_SIZE);
		}
	}
		
	if(unit->ct != NULL)
	{
		auto_wah_init(unit->ct, sample_rate, unit->modulation_rate, unit->min_frequency, unit->max_frequency,unit->depth);
	}

#endif
}

/*
****************************************************************
* Chorus音效初始化
*
*
****************************************************************
*/
void AudioEffectChorusInit(ChorusUnit *unit,  uint8_t channel, uint32_t sample_rate)
{

	if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;
	
	if(!unit->enable)
	{
		return;
	}
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + CHORUS_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_CHORUS,unit,CHORUS_SIZE);
			unit->ct = (ChorusContext *)DynamicStartAddr;
			DynamicStartAddr += CHORUS_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_CHORUS,unit,CHORUS_SIZE);
		}
	}
		
	if(unit->ct != NULL)
	{
		chorus_init(unit->ct, sample_rate, unit->delay_length, unit->mod_depth, unit->mod_rate);
	}
}
/*
****************************************************************
* PingPong音效初始化
*
*
****************************************************************
*/
void AudioEffectPingPongInit(PingPongUnit *unit, uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_PINGPONG_EN
    uint32_t size;

    if(!unit->enable)
	{
		return;
	}
	
	if(unit->high_quality)
	{
		size = unit->max_delay_samples*4;
	}
	else
	{
		size = ceilf(unit->max_delay_samples/32.0f) * 38;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + PINGPONG_SIZE + size <= DynamicEndAddr)
		{						
		    PrintMallocMap(EFF_PINGPONG,unit,PINGPONG_SIZE);
			unit->ct = (PingPongContext *)DynamicStartAddr;
			DynamicStartAddr += PINGPONG_SIZE;
			
            unit->s = (uint8_t *)DynamicStartAddr;
			DynamicStartAddr += size;			
		}
		else
		{
			PrintMallocFail(EFF_PINGPONG,unit,PINGPONG_SIZE);
			unit->enable = 0;
	   	}			
	}

	if(unit->ct != NULL)
	{
		pingpong_init(unit->ct, unit->max_delay_samples, unit->high_quality,unit->s);
	}
#endif
}
/*
****************************************************************
* ThreeD音效初始化
*
*
****************************************************************
*/
void AudioEffectThreeDInit(ThreeDUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + THREED_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_THREED,unit,THREED_SIZE);
			unit->ct = (ThreeDContext *)DynamicStartAddr;
			DynamicStartAddr += THREED_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_THREED,unit,THREED_SIZE);
			unit->enable = 0;
   	   }		
	}
		
	if(unit->ct != NULL)
	{
		three_d_init(unit->ct, channel,	sample_rate);	
	}
}
/*
****************************************************************
* VB音效初始化
*
*
****************************************************************
*/
void AudioEffectVBInit(VBUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VB_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VB,unit,VB_SIZE);
			unit->ct = (VBContext *)DynamicStartAddr;
			DynamicStartAddr += VB_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_VB,unit,VB_SIZE);
			unit->enable = 0;
   	   }		
	}
		
	if(unit->ct != NULL)
	{
		vb_init(unit->ct, channel,	sample_rate, unit->f_cut);	
	}
}
/*
****************************************************************
* VB7音效初始化
*
*
****************************************************************
*/
void AudioEffectVBSurroundInit(VBSurrounddUnit *unit, uint8_t channel, uint32_t sample_rate)
{
#if  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN
    if(unit->channel == 0)
    {
		unit->channel =  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_CH;//channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VIR_SURROUND_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VB_SURROUND,unit,VIR_SURROUND_SIZE);
			unit->ct = (VirtualSurroundContext *)DynamicStartAddr;
			DynamicStartAddr += VIR_SURROUND_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_VB_SURROUND,unit,VIR_SURROUND_SIZE);
			unit->enable = 0;
   	   }
	}

	if(unit->ct != NULL)
	{
		virtual_surround_init(unit->ct, channel, sample_rate);
	}
#endif
}
/*
****************************************************************
* VBClassic音效初始化
*
*
****************************************************************
*/
void AudioEffectVBClassicInit(VBClassicUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + VBCLASSIC_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_VBCLASSIC,unit,VBCLASSIC_SIZE);
			unit->ct = (VBClassicContext *)DynamicStartAddr;
			DynamicStartAddr += VBCLASSIC_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_VBCLASSIC,unit,VBCLASSIC_SIZE);
			unit->enable = 0;
   	   }		
	}
		
	if(unit->ct != NULL)
	{
		vb_classic_init(unit->ct, channel,	sample_rate, unit->f_cut);	
	}
}

/*
****************************************************************
* StereoWidener音效初始化
*
*
****************************************************************
*/
void AudioEffectStereoWidenerInit(StereoWindenUnit *unit, uint32_t sample_rate)
{
#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	if(!unit->enable)
	{
		return;
	}

	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + STEREO_WIDEN_SIZE <= DynamicEndAddr)
		{
			PrintMallocMap(EFF_STEREO_WIDEN,unit,STEREO_WIDEN_SIZE);
			unit->ct = (StereoWidenerContext *)DynamicStartAddr;
			DynamicStartAddr += STEREO_WIDEN_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_STEREO_WIDEN,unit,STEREO_WIDEN_SIZE);
			unit->enable = 0;
	   }		
	}
		
	if(unit->ct != NULL)
	{
		stereo_widener_init(unit->ct, sample_rate, unit->shaping);
	}
#endif
}

/*
****************************************************************
* DRC音效初始化
*
*
****************************************************************
*/
void AudioEffectDRCInit(DRCUnit *unit, uint8_t channel, uint32_t sample_rate)
{
	uint16_t q[2];
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + DRC_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_DRC,unit,DRC_SIZE);
			unit->ct = (DRCContext *)DynamicStartAddr;
			DynamicStartAddr += DRC_SIZE;
		}
		else
		{
			PrintMallocFail(EFF_DRC,unit,DRC_SIZE);
			unit->enable = 0;
   	   }		
	}
	
	if(unit->ct != NULL)
	{
		//q[0] = unit->q[0];
		//q[1] = unit->q[1];
		//drc_init(unit->ct, channel, sample_rate, unit->fc, unit->mode, q, unit->threshold, unit->ratio,unit->attack_tc, unit->release_tc);

		drc_init(unit->ct, channel, sample_rate, unit->mode, unit->cf_type, unit->q_l, unit->q_h,
				unit->fc, unit->threshold, unit->ratio, unit->attack, unit->release);	}
}
/*
****************************************************************
* EQ音效初始化
*
*
****************************************************************
*/
void AudioEffectEQInit(EQUnit *unit, uint8_t channel, uint32_t sample_rate)
{
    if(unit->channel == 0)
    {
		unit->channel = channel;
    }

	channel = unit->channel;

	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct == NULL)
	{
		if(DynamicStartAddr + EQ_SIZE <= DynamicEndAddr)
		{
		    PrintMallocMap(EFF_EQ,unit,EQ_SIZE);
			unit->ct = (EQContext *)DynamicStartAddr;
			DynamicStartAddr += EQ_SIZE;		
		}
		else
		{
			PrintMallocFail(EFF_EQ,unit,EQ_SIZE);
			unit->enable = 0;
   	   }		
	}
	
	if(unit->ct != NULL)
	{
		eq_clear_delay_buffer(unit->ct);
		if(unit->calculation_type)
		{
			eq_init_float(unit->ct, sample_rate, unit->filter_params, unit->filter_count, unit->pregain, channel);
		}
		else
		{
		  eq_init(unit->ct, sample_rate, unit->filter_params, unit->filter_count, unit->pregain, channel);
		}
	}

}
/*
****************************************************************
* EQ预增益配置函数
*
*
****************************************************************
*/
void AudioEffectEQPregainConfig(EQUnit *unit)
{
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct != NULL)
	{
		eq_configure_pregain(unit->ct, unit->pregain);
	}
}
/*
****************************************************************
* EQ滤波器配置函数
*
*
****************************************************************
*/
void AudioEffectEQFilterConfig(EQUnit *unit, uint32_t sample_rate)
{
	if(!unit->enable)
	{
		return;
	}
	
	if(unit->ct != NULL)
	{
		eq_configure_filters(unit->ct, sample_rate, unit->filter_params, unit->filter_count);
	}
}
/*
****************************************************************
* Pcm Delay主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPcmDelayApply(PcmDelayUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		pcm_delay_apply(unit->ct, pcm_in, pcm_out, n, unit->delay_samples);
	}
}
#if CFG_AUDIO_EFFECT_MIC_AEC_EN
/*
****************************************************************
* Aec主循环处理函数
*
*
****************************************************************
*/
void AudioEffectAecApply(AecUnit *unit, int16_t *u_pcm_in, int16_t *d_pcm_in, int16_t *pcm_out, uint32_t n)
{
    uint16_t fram,i,samples;

	fram = n/AEC_BLK_LEN;
	if(fram == 0)
	{
		//samples = 64;
		fram = 1;
	}
	else
	{
		//samples = 64;
	}
			
	if((unit->enable) && (unit->ct != NULL))
	{
        for(i = 0; i < fram; i++)	
    	{
			blue_aec_run(unit->ct,  (int16_t *)(u_pcm_in + i * AEC_BLK_LEN), (int16_t *)(d_pcm_in + i * AEC_BLK_LEN), (int16_t *)(pcm_out + i * AEC_BLK_LEN));
    	}
	}
}
#endif
/*
****************************************************************
* Exciter主循环处理函数
*
*
****************************************************************
*/
void AudioEffectExciterApply(ExciterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		exciter_apply(unit->ct, pcm_in, pcm_out, n, unit->dry, unit->wet);		
	}
}

void AudioEffectExciterApply24(ExciterUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		exciter_apply24(unit->ct, pcm_in, pcm_out, n, unit->dry, unit->wet);
	}
}
/*
****************************************************************
* Expander主循环处理函数
*
*
****************************************************************
*/
void AudioEffectExpanderApply(ExpanderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		expander_apply(unit->ct, pcm_in, pcm_out, n);
	}
}
/*
****************************************************************
* FreqShifter主循环处理函数
*
*
****************************************************************
*/
void AudioEffectFreqShifterApply(FreqShifterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{	
	int16_t  s;

    if(!unit->enable)
	{
		return;
	}
	switch (unit->fade_step)
	{
		case 0://normal apply
			if((unit->enable) && (unit->ct != NULL))
			{
				freqshifter_apply(unit->ct, pcm_in, pcm_out, n);
			}
			break;

		case 1://fadeout before off apply, need triggle outside
			if((unit->enable) && (unit->ct != NULL))
			{
				freqshifter_apply(unit->ct, pcm_in, pcm_out, n);
			}
			du_efft_fadeout_sw(pcm_out,n,1);
			unit->fade_step = 2;
			break;

		case 2://zero
			for(s = 0; s < n; s++)
			{
					pcm_out[s] = 0;
			}
			unit->fade_step = 3;
			break;

		case 3://fadein with no apply
			du_efft_fadein_sw(pcm_out,n,1);
			unit->fade_step = 4;
			break;

		case 4://no apply
			break;

		case 5://fadeout before on apply, , need triggle outside
			du_efft_fadeout_sw(pcm_in,n,1);
			unit->fade_step = 6;
            break;
		case 6://zero
			for(s = 0; s < n; s++)
			{
					pcm_out[s] = 0;
			}
			unit->fade_step = 7;
			break;

		case 7://fadein with apply
			if((unit->enable) && (unit->ct != NULL))
			{
				freqshifter_apply(unit->ct, pcm_in, pcm_out, n);
			}
			du_efft_fadein_sw(pcm_out,n,1);
			unit->fade_step = 0;
			break;
	}
}
/*
****************************************************************
* HowlingDector主循环处理函数
*
*
****************************************************************
*/
void AudioEffectHowlingSuppressorApply(HowlingDectorUnit *unit, int16_t *pcm_in, int16_t *pcm_out, int32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		howling_suppressor_apply(unit->ct,  pcm_in, pcm_out, n);
	}
}

/*
****************************************************************
* HowlingDector主循环处理函数
*
*
****************************************************************
*/
void AudioEffectHowlingSuppressorFineApply(HowlingDectorFineUnit *unit, int16_t *pcm_in, int16_t *pcm_out, int32_t n)
{
#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		howling_suppressor_fine_apply(unit->ct,  pcm_in, pcm_out, n,unit->q_min,unit->q_max);
	}
#endif
}
/*
****************************************************************
* SilenceDector主循环处理函数
*
*
****************************************************************
*/
void AudioEffectSilenceDectorApply(SilenceDetectorUnit *unit, int16_t *pcm_in, int32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		unit->level = silence_detector_apply(unit->ct, pcm_in,n);
	}
}
/*
****************************************************************
* Phase主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPhaseApply(PhaseControlUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n,  uint8_t channel)
{
	int32_t s;

    if(unit->channel == 0)
    {
    	 unit->channel = channel;
    }


	if(unit->enable && unit->phase_difference)
	{
		channel = unit->channel;

		for(s=0; s < n * channel; s++)		
		{			
			pcm_in[s] = __nds32__clips(((int32_t)pcm_in[s] * (-1)), (16)-1);		
		}	
	}
}

/*
****************************************************************
* Pregain主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPregainApply(GainControlUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n,  uint8_t channel)
{
	int32_t s;
	int32_t pregain;

    if(unit->channel == 0)
    {
    	 unit->channel = channel;
    }


	if(unit->enable)
	{
		channel = unit->channel;

		pregain = unit->mute? 0 : unit->gain;

		for(s = 0; s < n; s++)
		{
			if(channel == 2)
			{
				pcm_out[2 * s + 0] = __nds32__clips((((int32_t)pcm_in[2 * s + 0] * pregain + 2048) >> 12), 16-1);
				pcm_out[2 * s + 1] = __nds32__clips((((int32_t)pcm_in[2 * s + 1] * pregain + 2048) >> 12), 16-1);
			}
			else
			{
				pcm_out[s] = __nds32__clips((((int32_t)pcm_in[s] * pregain + 2048) >> 12), 16-1);
			}
		}
	}
}
/*
****************************************************************
* PitchShifter主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPitchShifterApply(PitchShifterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n, uint8_t channel)
{

	if((unit->enable) && (unit->ct != NULL))
	{
		uint32_t PSSample = (CFG_MIC_PITCH_SHIFTER_FRAME_SIZE >> 1);
		uint32_t Cnt = n / PSSample;
		uint16_t iIdx;

		channel = unit->channel;

		for(iIdx = 0; iIdx < Cnt; iIdx++)
		{
			pitch_shifter_apply(unit->ct, (int16_t *)(pcm_in  + (PSSample * channel) * iIdx),
									  	  (int16_t *)(pcm_out + (PSSample * channel) * iIdx));
		}
	}
}
/*
****************************************************************
* PitchShifterPro主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPitchShifterProApply(PitchShifterProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{

	if((unit->enable) && (unit->ct != NULL))
	{
		pitch_shifter_pro_apply(unit->ct, pcm_in, pcm_out);
	}
}
/*
****************************************************************
* AutoTune主循环处理函数
*
*
****************************************************************
*/
void AudioEffectAutoTuneApply(AutoTuneUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		auto_tune_apply(unit->ct, pcm_in, pcm_out, unit->snap_mode,	unit->key,unit->pitch_accuracy);
	}
}
/*
****************************************************************
* VoiceChanger主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVoiceChangerApply(VoiceChangerUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		voice_changer_apply(unit->ct, pcm_in, pcm_out);
	}
}
/*
****************************************************************
* VoiceChanger主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVoiceChangerProApply(VoiceChangerProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		voice_changer_pro_apply(unit->ct, pcm_in, pcm_out);
	}
}
/*
****************************************************************
* Echo主循环处理函数
*
*
****************************************************************
*/
void AudioEffectEchoApply(EchoUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	uint32_t s;

	uint16_t channel = 2;
	
	if((unit->enable) && (unit->ct != NULL))
	{
		//unit->delay_samples = unit->delay * gCtrlVars.sample_rate / 1000;

		#ifdef CFG_FUNC_ECHO_DENOISE
		if( (unit->delay != unit->delay_bakup))// && (EchoAudioBuf != NULL) )
		{
			//channel = unit->channel;
			memcpy(EchoAudioBuf, pcm_in, n * 2 * channel);

			unit->delay_samples = unit->delay_bakup * gCtrlVars.sample_rate / 1000;
			echo_apply(unit->ct, pcm_in, pcm_out, n, unit->attenuation, unit->delay_samples,unit->dry, unit->wet);
	        du_efft_fadeout_sw(pcm_out, n, channel);

			unit->delay_samples = unit->delay * gCtrlVars.sample_rate / 1000;
			echo_apply(unit->ct, pcm_in, pcm_out, n, unit->attenuation, unit->delay_samples,unit->dry, unit->wet);
		    du_efft_fadein_sw(EchoAudioBuf, n, channel);

			if(channel == 2)
			{
				for(s = 0; s < n; s++)
				{
					pcm_out[2*s + 0] = __nds32__clips(((int32_t)pcm_out[2*s + 0] + (int32_t)EchoAudioBuf[2*s + 0]), 16-1);
					pcm_out[2*s + 1] = __nds32__clips(((int32_t)pcm_out[2*s + 1] + (int32_t)EchoAudioBuf[2*s + 1]), 16-1);
				}
			}
			else
			{
				for(s = 0; s < n; s++)
				{
					pcm_out[s] = __nds32__clips(((int32_t)pcm_out[s] + (int32_t)EchoAudioBuf[s]), 16-1);
				}
			}

			unit->delay_bakup = unit->delay;
		}
		else
        #endif
		{
			echo_apply(unit->ct, pcm_in, pcm_out, n, unit->attenuation, unit->delay_samples,unit->dry, unit->wet);
        }
	}
}
/*
****************************************************************
* Reverb主循环处理函数
*
*
****************************************************************
*/
void AudioEffectReverbApply(ReverbUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		reverb_apply(unit->ct, pcm_in, pcm_out, n);
	}
}
/*
****************************************************************
* PlateReverb主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPlateReverbApply(PlateReverbUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		plate_reverb_apply(unit->ct, pcm_in, pcm_out, n);
	}
}
/*
****************************************************************
* ReverbPro主循环处理函数
*
*
****************************************************************
*/
void AudioEffectReverbProApply(ReverbProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		reverb_pro_apply(unit->ct, pcm_in, pcm_out, n);
	}
}
/*
****************************************************************
* VocalCut主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVocalCutApply(VocalCutUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
    if(unit->vocal_cut_en == 0) return;
	
	if((unit->enable) && (unit->ct != NULL))
	{
		vocal_cut_apply(unit->ct, pcm_in, pcm_out, n, unit->wetdrymix);
	}
}
/*
****************************************************************
* VocalRemovet主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVocalRemoveApply(VocalRemoveUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
    if(unit->vocal_remove_en == 0) return;

	if((unit->enable) && (unit->ct != NULL))
	{
		vocal_remover_apply(unit->ct, pcm_in, pcm_out);
	}
}
/*
****************************************************************
* Chorus主循环处理函数
*
*
****************************************************************
*/
void AudioEffectChorusApply(ChorusUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		chorus_apply(unit->ct, pcm_in, pcm_out, n, unit->feedback, unit->dry, unit->wet, unit->mod_rate);
	}
}
/*
****************************************************************
* PinPong主循环处理函数
*
*
****************************************************************
*/
void AudioEffectPinPongApply(PingPongUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_PINGPONG_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		pingpong_apply(unit->ct, pcm_in, pcm_out, n,unit->attenuation,unit->delay_samples,unit->wetdrymix);
	}
#endif
}


/*
****************************************************************
* ns_2mic主循环处理函数
*
*
****************************************************************
*/
#if CFG_AUDIO_EFFECT_NS_2MIC_EN
void AudioEffectNS2MicAECApply(ns2micUnit *unit, int16_t *mic_in, int16_t *ref_in, int16_t *pcm_out, uint32_t n)
{

	uint16_t i;
	uint16_t aec_frame = n / 128;

	if(unit->enable)
	{
		int16_t *mic1_in  = (int16_t *)pcm_buf_1;
		int16_t *mic2_in  = (int16_t *)pcm_buf_2;
		int16_t *mic1_out = (int16_t *)pcm_buf_3;
		int16_t *mic2_out = (int16_t *)pcm_buf_4;

		for(i=0; i<n; i++)
		{
			ref_in[i] = __nds32__clips((((int32_t)ref_in[2 * i + 0] + (int32_t)ref_in[2 * i + 1]) >> 1), 16-1);
			mic1_in[i] = mic_in[2*i+0];
			mic2_in[i] = mic_in[2*i+1];
		}

		if((unit->mic_num == 2) && (unit->bf_ct != NULL) && (unit->aec1_ct != NULL) && (unit->aec2_ct != NULL))
		{
			for(i=0; i<aec_frame; i++)
			{
				blue_ns_run_128(unit->aec1_ct, &mic1_in[i*BLK_LEN], &mic1_out[i*BLK_LEN], unit->ns_level);
				blue_ns_run_128(unit->aec2_ct, &mic2_in[i*BLK_LEN], &mic2_out[i*BLK_LEN], unit->ns_level);
			}
		}
		if((unit->mic_num == 1) && (unit->aec1_ct != NULL))
		{
			for(i=0; i<aec_frame; i++)
			{
				blue_ns_run_128(unit->aec1_ct, &mic1_in[i*BLK_LEN], &mic1_out[i*BLK_LEN], unit->ns_level);
				memcpy(&mic2_out[i*BLK_LEN], &mic1_out[i*BLK_LEN], BLK_LEN*4);
			}
		}
		for(i=0; i<n; i++)
		{
			pcm_out[2*i+0] = mic1_out[i];
			pcm_out[2*i+1] = mic2_out[i];
		}
	}
	else
	{
		for(i=0; i<n; i++)
		{
			pcm_out[2*i+0] = pcm_out[2*i+1] = __nds32__clips((((int32_t)mic_in[2 * i + 0] + (int32_t)mic_in[2 * i + 1]) >> 1), 16-1);
		}
	}
}

void AudioEffectNS2MicNSApply(ns2micUnit *unit, int16_t *mic_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->mic_num == 2) && (unit->bf_ct != NULL) && (unit->aec1_ct != NULL) && (unit->aec2_ct != NULL) && (n == FRAME_PER_BLOCK))
	{
		int16_t *mic_out = (int16_t *)pcm_buf_1;
		uint16_t i;

		beamforming_apply(unit->bf_ct, mic_in, mic_out);

		for(i=0; i<n; i++)
		{
			pcm_out[2*i+0] = pcm_out[2*i+1] = mic_out[i];
		}

	}
	else
	{
		uint16_t i;

		for(i=0; i<FRAME_PER_BLOCK; i++)
		{
			pcm_out[2*i+0] = pcm_out[2*i+1] = __nds32__clips((((int32_t)mic_in[2 * i + 0] + (int32_t)mic_in[2 * i + 1]) >> 1), 16-1);
		}
	}
}
#endif

/*
****************************************************************
* ThreeD主循环处理函数
*
*
****************************************************************
*/
void AudioEffectThreeDApply(ThreeDUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{	
    if(unit->three_d_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		three_d_apply(unit->ct, pcm_in, pcm_out, n, unit->intensity);
	}
}

void AudioEffectThreeDApply24(ThreeDUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
    if(unit->three_d_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		three_d_apply24(unit->ct, pcm_in, pcm_out, n, unit->intensity);
	}
}
/*
****************************************************************
* VB主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVBApply(VBUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{	
    if(unit->vb_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		vb_apply(unit->ct, pcm_in, pcm_out, n, unit->intensity, unit->enhanced);
	}
}

void AudioEffectVBApply24(VBUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
    if(unit->vb_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		vb_apply24(unit->ct, pcm_in, pcm_out, n, unit->intensity, unit->enhanced);
	}
}

/*
****************************************************************
* VB7主循环处理函数
*
*  7 IN  2 OUT
****************************************************************
*/
void AudioEffectVBSurroundApply(VBSurrounddUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		virtual_surround_apply(unit->ct, pcm_in, pcm_out, n);
	}
#endif
}
/*
****************************************************************
* VBClassic主循环处理函数
*
*
****************************************************************
*/
void AudioEffectVBClassicApply(VBClassicUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{	
    if(unit->vb_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		vb_classic_apply(unit->ct, pcm_in, pcm_out, n, unit->intensity);
	}
}

void AudioEffectVBClassicApply24(VBClassicUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
    if(unit->vb_en == 0) return;
	if((unit->enable) && (unit->ct != NULL))
	{
		vb_classic_apply24(unit->ct, pcm_in, pcm_out, n, unit->intensity);
	}
}
/*
****************************************************************
* StereoWidener主循环处理函数
*
*
****************************************************************
*/
void AudioEffectStereoWidenerApply(StereoWindenUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		stereo_widener_apply(unit->ct, pcm_in, pcm_out, n);
	}
#endif
}

void AudioEffectStereoWidenerApply24(StereoWindenUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		stereo_widener_apply24(unit->ct, pcm_in, pcm_out, n);
	}
#endif
}
/*
****************************************************************
* AutoWahA主循环处理函数
*
*
****************************************************************
*/
void AudioEffectAutoWahApply(AutoWahUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
#if CFG_AUDIO_EFFECT_AUTOWAH_EN
	if((unit->enable) && (unit->ct != NULL))
	{
		auto_wah_apply(unit->ct, pcm_in, pcm_out, n,unit->dry,unit->wet, unit->modulation_rate);
	}
#endif
}
/*
****************************************************************
* DRC主循环处理函数
*
*
****************************************************************
*/
void AudioEffectDRCApply(DRCUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		drc_apply(unit->ct, pcm_in, pcm_out, n, unit->pregain);
	}
}
/*
****************************************************************
* DRC24主循环处理函数
*
*
****************************************************************
*/
void AudioEffectDRCApply24(DRCUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n)
{
	if((unit->enable) && (unit->ct != NULL))
	{
		drc_apply24(unit->ct, pcm_in, pcm_out, n, unit->pregain);
	}
}
/*
****************************************************************
* EQ主循环处理函数
*
*
****************************************************************
*/
void AudioEffectEQApply(EQUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n, uint8_t channel)
{
	uint32_t cnt = n / EQ_BUFFER_NUM_SAMPLES;
	uint32_t RemainLen = n - cnt * EQ_BUFFER_NUM_SAMPLES;
	uint32_t i = 0;

	if((unit->enable) && (unit->ct != NULL))
	{
		channel = unit->channel;

		for(i = 0; i < cnt; i++)
		{
					eq_apply(unit->ct, (int16_t *)(pcm_in + i * EQ_BUFFER_NUM_SAMPLES * channel), (int16_t *)(pcm_out + i * EQ_BUFFER_NUM_SAMPLES * channel), EQ_BUFFER_NUM_SAMPLES);
		}
		if(RemainLen > 0)
		{
					eq_apply(unit->ct, (int16_t *)(pcm_in + i * EQ_BUFFER_NUM_SAMPLES * channel), (int16_t *)(pcm_out + i * EQ_BUFFER_NUM_SAMPLES * channel), RemainLen);
		}
	}
}
/*
****************************************************************
* EQ24主循环处理函数
*
*
****************************************************************
*/
void AudioEffectEQApply24(EQUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n, uint8_t channel)
{
	uint32_t cnt = n / EQ_BUFFER_NUM_SAMPLES;
	uint32_t RemainLen = n - cnt * EQ_BUFFER_NUM_SAMPLES;
	uint32_t i = 0,output_saturation;
	output_saturation = 1;
	if((unit->enable) && (unit->ct != NULL))
	{
		channel = unit->channel;

		for(i = 0; i < cnt; i++)
		{
					eq_apply24(unit->ct, (int32_t *)(pcm_in + i * EQ_BUFFER_NUM_SAMPLES * channel), (int32_t *)(pcm_out + i * EQ_BUFFER_NUM_SAMPLES * channel), EQ_BUFFER_NUM_SAMPLES,output_saturation);
		}
		if(RemainLen > 0)
		{
					eq_apply24(unit->ct, (int32_t *)(pcm_in + i * EQ_BUFFER_NUM_SAMPLES * channel), (int32_t *)(pcm_out + i * EQ_BUFFER_NUM_SAMPLES * channel), RemainLen ,output_saturation);
		}
	}
}
/*
****************************************************************
* treb,bass调节函数
*
*
****************************************************************
*/
void BassTrebAjust(void)
{
	gCtrlVars.mic_out_eq_unit.filter_params[1].gain = gCtrlVars.mic_out_eq_unit.eq_params[1].gain = BassTrebGainTable[gCtrlVars.BassStep]; 
	gCtrlVars.mic_out_eq_unit.filter_params[2].gain = gCtrlVars.mic_out_eq_unit.eq_params[2].gain = BassTrebGainTable[gCtrlVars.MidGain]; 
	gCtrlVars.mic_out_eq_unit.filter_params[3].gain = gCtrlVars.mic_out_eq_unit.eq_params[3].gain=  BassTrebGainTable[gCtrlVars.TrebStep];
	AudioEffectEQFilterConfig(&gCtrlVars.mic_out_eq_unit, gCtrlVars.sample_rate);
	
}
#include "nds32_intrinsic.h"
/**
 * @brief Downmix a frame of PCM data from 7.1 channels (8 channels) to 2 channels.
 * @param pcm_in PCM input buffer. The data layout: L,R,C,LFE,Ls,Rs,Lsd,Rsd,...
 * @param pcm_out PCM output buffer. The data layout: L,R,...
 *        pcm_out can be the same as pcm_in. In this case, the PCM signals are changed in-place.
 * @param n Number of PCM samples per channel to process.
 * @return none.
 */
void downmix_8ch_2ch(int16_t* pcm_in, int16_t *pcm_out, int32_t n)
{
#if  CFG_USB_MODE == AUDIO_SURROUND_7

	int k;
	int16_t *p = pcm_in;
	int16_t *w = pcm_out;
//---------------------------------------//
	// if(gCtrlVars.vb71==0)
	 {
	   AudioEffectVBSurroundApply(&gCtrlVars.music_vb_surround_unit,pcm_in,pcm_out,n);
	   return;
	 }

#if 0

	for (k = 0; k < n; k++)
	{
		int64_t s;
		int32_t l, r, comm;

		comm = ((int32_t)p[2] + (int32_t)p[3]) * 23167;

		s = comm;
		s += (int32_t)p[0] * 32768;
		s += (int32_t)p[4] * 16384 + (int32_t)p[6] * 16384;
		l = (s + 16384) >> 15;
		#ifdef __NDS32__
		l = __nds32__clips(l, 15);
		#else
		l = __SSAT(l, 16);
		#endif

		s = comm;
		s += (int32_t)p[1] * 32768;
		s += (int32_t)p[5] * 16384 + (int32_t)p[7] * 16384;
		r = (s + 16384) >> 15;
		#ifdef __NDS32__
		r = __nds32__clips(r, 15);
		#else
		r = __SSAT(r, 16);
		#endif

		*w++ = l; *w++ = r;
		p += 8;
	}
#endif

#endif // end of #if  CFG_USB_MODE == AUDIO_SURROUND_7
}

/*
****************************************************************
* 音效内存释放函数
*
*
****************************************************************
*/
void mv_ram_free(uint32_t Unitaddr,uint8_t EffType)
{

	if(StartWriteCmd == LOAD_BUSY) return;//disable init command pares,curr is local command,not PC command,

	#if CFG_AUDIO_EFFECT_NS_2MIC_EN
	if(EffType == EFF_NS_2MIC)
	{
		ns2micUnit *p = (ns2micUnit*)Unitaddr;

		if(p->enable) return;
	}
	#endif
	if(EffType == EFF_AUTO_TUNE)
	{
		AutoTuneUnit *p = (AutoTuneUnit *)Unitaddr;

		if(p->enable) return;
	} 
	else if(EffType == EFF_DRC)
	{
		DRCUnit *p = (DRCUnit *)Unitaddr;

		if(p->enable) return;

	} 
	else if(EffType == EFF_EQ)
	{
		EQUnit *p = (EQUnit *)Unitaddr;

		if(p->enable) return;

	}
	else if(EffType == EFF_EXPAND)
	{
		ExpanderUnit *p = (ExpanderUnit *)Unitaddr;

		if(p->enable) return;

	} 
	else if(EffType == EFF_FREQ_SHIFTER)
	{
		FreqShifterUnit *p = (FreqShifterUnit *)Unitaddr;

		if(p->enable) return;

	} 
	else if(EffType == EFF_HOWLING_DETOR)
	{
		HowlingDectorUnit *p = (HowlingDectorUnit *)Unitaddr;

		if(p->enable) return;
	} 
	else if(EffType == EFF_HOWLING_DETOR_FINE)
	{
		HowlingDectorFineUnit *p = (HowlingDectorFineUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_PITCH)
	{
		PitchShifterUnit *p = (PitchShifterUnit *)Unitaddr;

		if(p->enable) return;

	}	 
	else if(EffType == EFF_PITCH_PRO)
	{
		PitchShifterProUnit *p = (PitchShifterProUnit *)Unitaddr;

		if(p->enable) return;

	}	 
	else if(EffType == EFF_ECHO)
	{
		EchoUnit *p = (EchoUnit *)Unitaddr;

		if(p->enable) return;

	}	 
	else if(EffType == EFF_REVERB)
	{
		ReverbUnit *p = (ReverbUnit *)Unitaddr;

		if(p->enable) return;

	}
	else if(EffType == EFF_PLATE_REVERB)
	{
		PlateReverbUnit *p = (PlateReverbUnit *)Unitaddr;

		if(p->enable) return;
	 
	}
	else if(EffType == EFF_VOICE_CHANGE)
	{
		VoiceChangerUnit *p = (VoiceChangerUnit *)Unitaddr;
	 
		if(p->enable) return;
	}
	else if(EffType == EFF_VOICE_CHANGE_PRO)
	{
		VoiceChangerProUnit *p = (VoiceChangerProUnit *)Unitaddr;
	 
		if(p->enable) return;
	}
	else if(EffType == EFF_SILENCE_DETOR)
	{
		SilenceDetectorUnit *p = (SilenceDetectorUnit *)Unitaddr;
	 
		if(p->enable) return;
	}
	else if(EffType == EFF_VOCALCUT)
	{
		VocalCutUnit *p = (VocalCutUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_VOCALREMOVE)
	{
		VocalRemoveUnit *p = (VocalRemoveUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_AUTO_WATH)
	{
		AutoWahUnit *p = (AutoWahUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_CHORUS)
	{
		ChorusUnit *p = (ChorusUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_THREED)
	{
		ThreeDUnit *p = (ThreeDUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_VB)
	{
		VBUnit *p = (VBUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_VB_SURROUND)
	{
		VBSurrounddUnit *p = (VBSurrounddUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_VBCLASSIC)
	{
		VBClassicUnit *p = (VBClassicUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_PCM_DELAY)
	{
		PcmDelayUnit *p = (PcmDelayUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_EXCITER)
	{
		ExciterUnit *p = (ExciterUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_REVERB_PRO)
	{
		ReverbProUnit *p = (ReverbProUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_EQ_DRC)
	{
		EQ_DRCUnit *p = (EQ_DRCUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_FLANGER)
	{
		FlangerUnit *p = (FlangerUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_OVERDRIVER)
	{
		OverdriveUnit *p = (OverdriveUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_DISTORTION)
	{
		DistortionUnit *p = (DistortionUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_FADER)
	{
		FaderUnit *p = (FaderUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_FREQ_SHIFT_FINE)
	{
		DistortionUnit *p = (DistortionUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_PITCH_DECTOR)
	{
		PitchDetectorUnit *p = (PitchDetectorUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_OVERDRIVER_POLY)
	{
		OverdrivePolyUnit *p = (OverdrivePolyUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_DISTORTION_1)
	{
		DistortionDS1Unit *p = (DistortionDS1Unit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_COMPADER)
	{
		CompanderUnit *p = (CompanderUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_LOWLEVEL_COMPRESS)
	{
		LowLevelCompressorUnit *p = (LowLevelCompressorUnit *)Unitaddr;

		if(p->enable) return;
	}
	else if(EffType == EFF_BLUE_NS)
	{
		BlueNsUnit *p = (BlueNsUnit *)Unitaddr;

		if(p->enable) return;
	}
	else
	{
		return;
	}

	AudioEffectsDeInit();

	AudioEffectsInit();
}


/*
****************************************************************
* 根据对应GPIO检测为低，获取key的index
*1.每路GPIO对应1个key
*
****************************************************************
*/

#if  CFG_USB_MODE == AUDIO_SURROUND_7

uint16_t VBKeyIndex;
static uint16_t backup=0;
void VB7_SW(void)
{
	uint16_t i,k,n,L,H;
    //DelayMs(200);
	GPIO_PortBModeSet(GPIOB8,0);
	for(n=0;n < 10 ;n++);
	GPIO_RegOneBitSet(GPIO_B_PU,GPIO_INDEX8);
	for(n=0;n < 10 ;n++);
	GPIO_RegOneBitClear(GPIO_B_PD,GPIO_INDEX8);
	for(n=0;n < 10 ;n++);
	GPIO_RegOneBitSet(GPIO_B_IE,GPIO_INDEX8);
	for(n=0;n < 10 ;n++);
	GPIO_RegOneBitClear(GPIO_B_OE,GPIO_INDEX8);
	for(n=0;n < 10 ;n++);
	GPIO_RegOneBitClear(GPIO_B_ANA_EN,GPIO_INDEX8);
	for(n=0;n < 10 ;n++);


	VBKeyIndex = 0;
	backup = 0;
	gCtrlVars.vb71 = 0;
	L = H = 0;
    for(k = 0; k < 50; k++)
    {
    	DelayMs(1);
		if(!GPIO_RegOneBitGet(GPIO_B_IN,GPIO_INDEX8))//DU261,MODE1
		{
			i = 0;
			L++;
		}
		else
		{
			i = 1;
			H++;
		}
		//----------------------//
//		if(i != backup)
//		{
//			VBKeyIndex++;
//			if(VBKeyIndex>10)
//			{
//				backup = i;
//				gCtrlVars.vb71 = i;
//			}
//		}
//		else
//		{
//			VBKeyIndex = 0;
//		}
    }

    if(L > H)
    {
    	gCtrlVars.vb71 = 0;
    }
    else
    {
    	gCtrlVars.vb71 = 0;
    }


}
#endif //end of #if  CFG_USB_MODE == AUDIO_SURROUND_7

/*
****************************************************************
* 音效模式名字选择函数
* 返回长名字长度
*
****************************************************************
*/
uint8_t GetAudioEffName (uint8_t mode, char *Name)
{
	uint8_t i = 0;


	if(mode < 10)//从下载的10组参数对应的flash存储空间中获取
	{
		APP_DBG(" Get Audio Effect Name From FLASH!!!!!!\n");
		#ifdef CFG_FUNC_DOWNDLOAD_EFF_TO_FLASH
		i = 0;
		while(1)
		{
		 if(*(FLASH_EFFECT_TAB[mode].name+i) ==0)
		 {
			 return i;
		 }
		 *(Name+i) = *(FLASH_EFFECT_TAB[mode].name+i);
		 i++;
		 if(i > 20) return 0;//error

		}
		#endif
		return 0;
	}
	else//从调音数组中获取（由调音工具导出)
	{
		i = 0;

		while(1)
		{
			if(EFFECT_TAB[i].eff_mode == 0xff)
			{
				return 0;
			}

			if(EFFECT_TAB[i].eff_mode == mode)
			{
				mode = i;
				i = 0;
				while(1)
				{
				 if(*(EFFECT_TAB[mode].name+i) ==0)
				 {
					 return i;
				 }
				 *(Name+i) = *(EFFECT_TAB[mode].name+i);
				 i++;
				 if(i > 20) return 0;//error
				}

	            return 0;
			}
			else
			{
			   i++;
			}
		}
	}
}
