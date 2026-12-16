/*
 * audio_process.c
 *
 *  Created on: Sep 16, 2022
 *      Author: szsj-1
 */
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
//---------------------------------//
void AudioDAC_ClearBuff(void);
extern const unsigned char BEEP_TAB[7008];
extern uint8_t DecoderTaskState;
extern bool SpdifLockFlag;
uint32_t           DynamicStartAddr = (uint32_t)CFG_AUDIO_EFFECT_START_ADDR;
uint32_t           DynamicEndAddr	= (uint32_t)CFG_AUDIO_EFFECT_END_ADDR;

#if !CFG_DEBUG_EFFECT_EN
const uint8_t *Audio_mode_buff = NULL;//调音参数缓存
#else
uint8_t Audio_mode_buff[4096];//调音参数缓存
#endif

#if CFG_DYNAMIC_DMA_FIFO_EN
int32_t *pcm_buf_1 = NULL;
int32_t *pcm_buf_2 = NULL;
int32_t *pcm_buf_3 = NULL;
int32_t *pcm_buf_4 = NULL;

#else
int32_t pcm_buf_1[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_2[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_3[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_4[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_5[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_6[CFG_MAX_SAMPLES_PER_FRAME];
int32_t pcm_buf_7[CFG_MAX_SAMPLES_PER_FRAME];
#endif
/*
****************************************************************
* 音效处理主函数
*
*
****************************************************************
*/
void AudioEffectProcessDemo(int16_t* adc0_in, int16_t*i2s0_in, int16_t* i2s1_in, int16_t* usb_in, int16_t* spdif_in, int16_t* adc1_in, int16_t* remind_in, int16_t* monitor_out, int16_t* record_out, int16_t* usb_out, int32_t n)
{
    static uint32_t l_channel_en;
	static uint32_t r_channel_en;
	int16_t  s;
	int16_t  pcm;
	int16_t *line_pcm    	= adc0_in;///line input
	int16_t *mic_pcm    	= adc1_in;///mic input
	int16_t *I2s0_data_in   = i2s0_in;
	int16_t *I2s1_data_in   = i2s1_in;
	int16_t *Spdif_data_in   = spdif_in;
	int16_t *bypass_tmp 	= adc1_in;
	int16_t *echo_tmp   	= (int16_t *)pcm_buf_1;
	int16_t *reverb_tmp 	= (int16_t *)pcm_buf_2;
	int16_t *b_e_r_mix_tmp 	= (int16_t *)pcm_buf_2;
	int16_t *rec_bypass_tmp = (int16_t *)pcm_buf_3;
	int16_t *rec_effect_tmp = (int16_t *)pcm_buf_4;
    int16_t *rec_remind_tmp = (int16_t *)pcm_buf_1;
	int16_t *guiter_tmp = (int16_t *)pcm_buf_5;
	int16_t *rec_music_tmp = (int16_t *)pcm_buf_6;
	int16_t *rec_mic_tmp = (int16_t *)pcm_buf_7;

	line_pcm         = NULL;///LINE
	mic_pcm          = NULL;///MIC
	bypass_tmp 	     = NULL;///BYPASS MIC
	l_channel_en     = 0;
	r_channel_en     = 0;
	if(gCtrlVars.pga0_att == ANA_INPUT_TYPE_MIC)/////1= mic in
	{
	    #if CFG_MIC_IN_EN
		mic_pcm      = adc0_in;///mic input
		bypass_tmp   = adc0_in;
		l_channel_en = gCtrlVars.pga0_l_channel;
		r_channel_en = gCtrlVars.pga0_r_channel;
		#endif
	}
	else if(gCtrlVars.pga0_att == ANA_INPUT_TYPE_LINEIN)/////2=line in
	{
	    #if  CFG_LINE_IN_EN
		line_pcm    = adc0_in;///line input
		#endif
	}
	if(gCtrlVars.pga1_att == ANA_INPUT_TYPE_MIC)/////1= mic in
	{
	    #if CFG_MIC_IN_EN
		mic_pcm	  = adc1_in;///mic input
		bypass_tmp  = adc1_in;
		l_channel_en = gCtrlVars.pga1_l_channel;
		r_channel_en = gCtrlVars.pga1_r_channel;
		#endif
	}
	else if(gCtrlVars.pga1_att == ANA_INPUT_TYPE_LINEIN)/////2=line in
	{
	    #if  CFG_LINE_IN_EN
		line_pcm    = adc1_in;///line input
		#endif
	}
//------------------------------------------------------//
//----------------以下为DEMO，一些特别的应用-----------//
#if 0
       ///if I2S0 for Mic input
        mic_pcm      = i2s0_in;///mic input
		bypass_tmp   = i2s0_in;
		i2s0_in      = 0;
		l_channel_en = 1;
		r_channel_en = 1;
      ////
	  ///if I2S1 for Mic input
		 mic_pcm	  = i2s1_in;///mic input
		 bypass_tmp   = i2s1_in;
		 i2s1_in      = 0;
		 l_channel_en = 1;
		 r_channel_en = 1;
	  ////

     ///if adc0_in for Line input
    	 line_pcm	  = adc0_in;///mic input
      ////

#endif
//------------------------------------------------------//
//------------------------------------------------------//
	memset(monitor_out, 0, n * 4);
	memset(record_out,  0, n * 4);
	#if CFG_DYNAMIC_DMA_FIFO_EN
	memset(pcm_buf_1,   0, n * 4);
	memset(pcm_buf_2,   0, n * 4);
	memset(pcm_buf_3,   0, n * 4);
	memset(pcm_buf_4,   0, n * 4);
	#else
	memset(pcm_buf_1,   0, sizeof(pcm_buf_1));
	memset(pcm_buf_2,   0, sizeof(pcm_buf_2));
	memset(pcm_buf_3,   0, sizeof(pcm_buf_3));
	memset(pcm_buf_4,   0, sizeof(pcm_buf_4));
	memset(pcm_buf_6,   0, sizeof(pcm_buf_6));
	memset(pcm_buf_7,   0, sizeof(pcm_buf_7));
	#endif

	//伴奏信号音效处理
	#if CFG_LINE_IN_INSERT_DETECT_EN
	if(gCtrlVars.LineInOnlin == 1)
    #endif
	{
		if(line_pcm)
		{
			if(gCtrlVars.adc_line_channel_num == 1)
			{
				for(s = 0; s < n; s++)
				{
					line_pcm[s] = __nds32__clips((((int32_t)line_pcm[2 * s + 0] + (int32_t)line_pcm[2 * s + 1]) ), 16-1);
				}
			}

			#if CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN
			AudioEffectExpanderApply(&gCtrlVars.music_expander_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_SILENCE_DECTOR_EN
			AudioEffectSilenceDectorApply(&gCtrlVars.MusicAudioSdct_unit,  line_pcm,  n);
			#endif

			#if CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN
			{
				#if CFG_SHUNNING_EN
				uint32_t gain;
				gain = gCtrlVars.aux_gain_control_unit.gain;
				gCtrlVars.aux_gain_control_unit.gain = gCtrlVars.aux_out_dyn_gain;//闪避功能打开时用到
				#endif
				AudioEffectPregainApply(&gCtrlVars.aux_gain_control_unit, line_pcm, line_pcm, n, gCtrlVars.adc_line_channel_num);
				#if CFG_SHUNNING_EN
				gCtrlVars.aux_gain_control_unit.gain = gain;
				#endif
			}
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN
			AudioEffectPitchShifterProApply(&gCtrlVars.pitch_shifter_pro_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_VOCAL_CUT_EN
	        AudioEffectVocalCutApply(&gCtrlVars.vocal_cut_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN
	        AudioEffectVocalRemoveApply(&gCtrlVars.vocal_remove_unit,  line_pcm, line_pcm, n);
	        #endif

			#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
	        AudioEffectVBApply(&gCtrlVars.music_vb_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN
	        AudioEffectVBClassicApply(&gCtrlVars.music_vb_classic_unit, line_pcm, line_pcm, n);
			#endif

            #if CFG_AUDIO_EFFECT_MUSIC_3D_EN
	        AudioEffectThreeDApply(&gCtrlVars.music_threed_unit, line_pcm, line_pcm, n);
            #endif

			#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	        AudioEffectStereoWidenerApply(&gCtrlVars.stereo_winden_unit, line_pcm, line_pcm, n);
	        #endif

			memcpy(rec_music_tmp, line_pcm, n*2*2);

			#if CFG_AUDIO_EFFECT_MUSIC_EQ_EN
			AudioEffectEQApply(&gCtrlVars.music_eq_unit, line_pcm, line_pcm, n, gCtrlVars.adc_line_channel_num);
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_DELAY_EN
			AudioEffectPcmDelayApply(&gCtrlVars.music_delay_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN
			AudioEffectExciterApply(&gCtrlVars.music_exciter_unit, line_pcm, line_pcm, n);
			#endif

			#if CFG_AUDIO_EFFECT_MUSIC_DRC_EN
			AudioEffectDRCApply(&gCtrlVars.music_drc_unit, line_pcm, line_pcm, n);
			#endif

			if(gCtrlVars.adc_line_channel_num == 1)
			{
				memcpy(&line_pcm[n], line_pcm, n*2);
				for(s = 0; s < n; s++)
				{
					line_pcm[2*s + 0] = line_pcm[2*s + 1] = line_pcm[n+s];
				}
			}

		}
	}
    //MIC信号音效处理
	if(mic_pcm)
	{
		if( (l_channel_en) && (r_channel_en) )
		{
			for(s = 0; s < n; s++)
			{
				pcm	= __nds32__clips((((int32_t)mic_pcm[2 * s + 0] + (int32_t)mic_pcm[2 * s + 1]) ), 16-1);
				mic_pcm[2 * s + 0] = pcm;
				mic_pcm[2 * s + 1] = pcm;
			}
		}
		else if(l_channel_en )
		{
			for(s = 0; s < n; s++)
			{
				mic_pcm[s*2 + 1] = mic_pcm[s*2 + 0];
			}
		}
		else if( r_channel_en )
		{
			for(s = 0; s < n; s++)
			{
				mic_pcm[s*2 + 0] = mic_pcm[s*2 + 1];
			}
		}
        else
		{
			for(s = 0; s < n; s++)
			{
				mic_pcm[s*2 + 0] = 0;
				mic_pcm[s*2 + 1] = 0;
			}
		}
		if(gCtrlVars.adc_mic_channel_num == 1)
		{
			for(s = 0; s < n; s++)
			{
				pcm	= __nds32__clips((((int32_t)mic_pcm[2 * s + 0] + (int32_t)mic_pcm[2 * s + 1]) ), 16-1);
				mic_pcm[s] = pcm;
			}
		}

		//pre eq
		#if CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN
		AudioEffectEQApply(&gCtrlVars.mic_pre_eq_unit, mic_pcm, mic_pcm, n, gCtrlVars.adc_mic_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN
		AudioEffectExpanderApply(&gCtrlVars.mic_expander_unit, mic_pcm, mic_pcm, n);
		#endif

        #if CFG_AUDIO_EFFECT_MIC_SILENCE_DECTOR_EN
		AudioEffectSilenceDectorApply(&gCtrlVars.MicAudioSdct_unit,  mic_pcm,  n);
		#endif



		#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN || CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN || CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN || CFG_AUDIO_EFFECT_MIC_AEC_EN || CFG_AUDIO_EFFECT_CHORUS_EN || CFG_AUDIO_EFFECT_AUTOWAH_EN || CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
		//freq shifter，howling只支持单声道数据
		 //********************* stereo 2 mono ****************************
		if((gCtrlVars.adc_mic_channel_num == 2) && (gCtrlVars.freq_shifter_unit.enable || gCtrlVars.howling_dector_unit.enable || gCtrlVars.voice_changer_pro_unit.enable || gCtrlVars.mic_aec_unit.enable || gCtrlVars.chorus_unit.enable || gCtrlVars.auto_wah_unit.enable || gCtrlVars.howling_dector_fine_unit.enable))
		{
			for(s = 0; s < n; s++)
			{
				// pcm	= __nds32__clips((((int32_t)mic_pcm[2 * s + 0] + (int32_t)mic_pcm[2 * s + 1]) ), 16-1);

				mic_pcm[s] = mic_pcm[2 * s + 0];

			}
		}
		#endif

        #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN
		AudioEffectFreqShifterApply(&gCtrlVars.freq_shifter_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
		AudioEffectFreqShifterFineApply(&gCtrlVars.freq_shifter_fine_unit,mic_pcm, mic_pcm, n);
		#endif

        #if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN
		AudioEffectHowlingSuppressorApply(&gCtrlVars.howling_dector_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
		AudioEffectHowlingSuppressorFineApply(&gCtrlVars.howling_dector_fine_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN
		AudioEffectVoiceChangerProApply(&gCtrlVars.voice_changer_pro_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_CHORUS_EN
        AudioEffectChorusApply(&gCtrlVars.chorus_unit,  mic_pcm, mic_pcm, n);
        #endif

		#if CFG_AUDIO_EFFECT_AUTOWAH_EN
        AudioEffectAutoWahApply(&gCtrlVars.auto_wah_unit, mic_pcm, mic_pcm, n);
        #endif

        #if CFG_AUDIO_EFFECT_FLANGER_EN
        AudioEffectFlangerApply(&gCtrlVars.flanger_uint, mic_pcm, mic_pcm, n);
        #endif

        #if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
        AudioEffectPitchDetecorApply(&gCtrlVars.pitch_detector_unit, mic_pcm, n);
        #endif

		#if CFG_AUDIO_EFFECT_MIC_AEC_EN
		if(line_pcm)
		{
			//stereo 2 mono
		    for(s = 0; s < n; s++)
			{
				rec_bypass_tmp[s] = __nds32__clips((((int32_t)line_pcm[2 * s + 0] + (int32_t)line_pcm[2 * s + 1]) ), 16-1);
			}
			AudioEffectAecApply(&gCtrlVars.mic_aec_unit, rec_bypass_tmp , mic_pcm, mic_pcm, n);

		}
		#endif

		#if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN || CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN || CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN  || CFG_AUDIO_EFFECT_MIC_AEC_EN  || CFG_AUDIO_EFFECT_CHORUS_EN || CFG_AUDIO_EFFECT_AUTOWAH_EN || CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN
		 //********************* mono 2 stereo ****************************
		if((gCtrlVars.adc_mic_channel_num == 2) && (gCtrlVars.freq_shifter_unit.enable || gCtrlVars.howling_dector_unit.enable || gCtrlVars.voice_changer_pro_unit.enable || gCtrlVars.mic_aec_unit.enable || gCtrlVars.chorus_unit.enable || gCtrlVars.auto_wah_unit.enable || gCtrlVars.howling_dector_fine_unit.enable))
		{
		    for(s = 0; s < n; s++)
			{
			    rec_bypass_tmp[s] = mic_pcm[s];
			}
			for(s = 0; s < n; s++)
			{
			    pcm   =rec_bypass_tmp[s];//
				mic_pcm[2 * s + 0] = pcm;
				mic_pcm[2 * s + 1] = pcm;
			}
		}
		#endif

		#if  CFG_AUDIO_EFFECT_COMPANDER_EN
		AudioEffectCompanderApply(&gCtrlVars.mic_compander_unit,mic_pcm,mic_pcm,n);
		#endif
		#if CFG_AUDIO_EFFECT_PINGPONG_EN
        AudioEffectPinPongApply(&gCtrlVars.ping_pong_unit, mic_pcm, mic_pcm, n);
        #endif

		#if CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN
		AudioEffectVoiceChangerApply(&gCtrlVars.voice_changer_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN
		AudioEffectPitchShifterApply(&gCtrlVars.pitch_shifter_unit, mic_pcm, mic_pcm, n, gCtrlVars.adc_mic_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN
		AudioEffectAutoTuneApply(&gCtrlVars.auto_tune_unit, mic_pcm, mic_pcm, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_ECHO_EN
		AudioEffectEchoApply(&gCtrlVars.echo_unit, mic_pcm, echo_tmp, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_REVERB_EN
		AudioEffectReverbApply(&gCtrlVars.reverb_unit, mic_pcm, reverb_tmp, n);
		#endif

        #if CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN
		AudioEffectPlateReverbApply(&gCtrlVars.plate_reverb_unit, mic_pcm, reverb_tmp, n);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN
		AudioEffectReverbProApply(&gCtrlVars.reverb_pro_unit, mic_pcm, reverb_tmp, n);
		#endif

		//bypass eq
		#if CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN
		AudioEffectEQApply(&gCtrlVars.mic_bypass_eq_unit, bypass_tmp, bypass_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

        //get bypass data for record
		//if(gCtrlVars.reverb_pro_unit.enable==0)
		{
			for(s = 0; s < n; s++)
			{
				rec_bypass_tmp[2*s + 0] = bypass_tmp[2*s + 0];
				rec_bypass_tmp[2*s + 1] = bypass_tmp[2*s + 1];
			}

		}
		//else
		//{
		//	for(s = 0; s < n; s++)
		//	{
		//		rec_bypass_tmp[2*s + 0] = 0;///for reberb pro
		//		rec_bypass_tmp[2*s + 1] = 0;
		//	}
		//}

        //echo eq
		#if CFG_AUDIO_EFFECT_MIC_ECHO_EQ_EN
		AudioEffectEQApply(&gCtrlVars.mic_echo_eq_unit, echo_tmp, echo_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

        //reverb eq
		#if CFG_AUDIO_EFFECT_MIC_REVERB_EQ_EN
		AudioEffectEQApply(&gCtrlVars.mic_reverb_eq_unit, reverb_tmp, reverb_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

        //get echo+reverb data for record
		//if(gCtrlVars.reverb_pro_unit.enable==0)
		{
			for(s = 0; s < n; s++)
			{
				int32_t Data_L = (int32_t)echo_tmp[2*s+0] + (int32_t)reverb_tmp[2*s+0];
				int32_t Data_R = (int32_t)echo_tmp[2*s+1] + (int32_t)reverb_tmp[2*s+1];

				rec_effect_tmp[2 * s + 0] = __nds32__clips((Data_L >> 0), 16-1);
				rec_effect_tmp[2 * s + 1] = __nds32__clips((Data_R >> 0), 16-1);
			}
		}
		//else
		//{
		//	for(s = 0; s < n; s++)
		//	{
		//		int32_t Data_L = (int32_t)reverb_tmp[2*s+0];///for reberb pro
		//		int32_t Data_R = (int32_t)reverb_tmp[2*s+1];///for reberb pro

		//		rec_effect_tmp[2 * s + 0] = __nds32__clips((Data_L >> 0), 16-1);
		//		rec_effect_tmp[2 * s + 1] = __nds32__clips((Data_R >> 0), 16-1);
		//	}
		//}

        //bypass pregain
		#if CFG_AUDIO_EFFECT_MIC_BYPASS_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.mic_bypass_gain_control_unit, bypass_tmp, bypass_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

        //echo pregain
		#if CFG_AUDIO_EFFECT_MIC_ECHO_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.mic_echo_control_unit, echo_tmp, echo_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

		//reverb pregain
		#if CFG_AUDIO_EFFECT_MIC_REVERB_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.mic_reverb_gain_control_unit, reverb_tmp, reverb_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

		//mux
		//if(gCtrlVars.reverb_pro_unit.enable==0)
		{
			for(s = 0; s < n; s++)
			{
				if(gCtrlVars.adc_mic_channel_num == 2)
				{
					int32_t Data_L = (int32_t)bypass_tmp[2*s+0] + (int32_t)echo_tmp[2*s+0] + (int32_t)reverb_tmp[2*s+0];
					int32_t Data_R = (int32_t)bypass_tmp[2*s+1] + (int32_t)echo_tmp[2*s+1] + (int32_t)reverb_tmp[2*s+1];

					b_e_r_mix_tmp[2 * s + 0] = __nds32__clips((Data_L >> 0), 16-1);
					b_e_r_mix_tmp[2 * s + 1] = __nds32__clips((Data_R >> 0), 16-1);
				}
				else
				{
					int32_t Data_M = (int32_t)bypass_tmp[s] + (int32_t)echo_tmp[s] + (int32_t)reverb_tmp[s];
					b_e_r_mix_tmp[s] = __nds32__clips((Data_M >> 0), 16-1);
				}
			}
		}
		//else
		//{
		//	for(s = 0; s < n; s++)
		//	{
		//		if(gCtrlVars.adc_mic_channel_num == 2)
		//		{
		//			int32_t Data_L = (int32_t)echo_tmp[2*s+0] + (int32_t)reverb_tmp[2*s+0];///for reberb pro
		//			int32_t Data_R = (int32_t)echo_tmp[2*s+1] + (int32_t)reverb_tmp[2*s+1];///for reberb pro

		//			b_e_r_mix_tmp[2 * s + 0] = __nds32__clips((Data_L >> 0), 16-1);
		//			b_e_r_mix_tmp[2 * s + 1] = __nds32__clips((Data_R >> 0), 16-1);
		//		}
		//		else
		//		{
		//			int32_t Data_M = (int32_t)bypass_tmp[s] + (int32_t)echo_tmp[s] + (int32_t)reverb_tmp[s];
		//			b_e_r_mix_tmp[s] = __nds32__clips((Data_M >> 0), 16-1);
		//		}
		//	}
		//}

		if(gCtrlVars.adc_mic_channel_num == 1)
		{
			memcpy(&b_e_r_mix_tmp[n], b_e_r_mix_tmp, n*2);
			memcpy(&bypass_tmp[n], bypass_tmp, n*2);
			for(s = 0; s < n; s++)
			{
				b_e_r_mix_tmp[2*s + 0] = b_e_r_mix_tmp[2*s + 1] = b_e_r_mix_tmp[n+s];
				bypass_tmp[2*s + 0]    = bypass_tmp[2*s + 1]    = bypass_tmp[n+s];
			}
		}

		#if CFG_AUDIO_EFFECT_MIC_DRC_EN
		AudioEffectDRCApply(&gCtrlVars.mic_drc_unit, b_e_r_mix_tmp, b_e_r_mix_tmp, n);
		#endif
	}

    #if CFG_REMINDSOUND_EN
	//提示音音效处理
	if(remind_in)
	{
		uint32_t gain;

		if(gCtrlVars.remind_type == REMIND_TYPE_BACKGROUND)
		{
		    //get background remind data for record
	        for(s = 0; s < n; s++)
			{
				rec_remind_tmp[2*s + 0] = remind_in[2*s + 0];
				rec_remind_tmp[2*s + 1] = remind_in[2*s + 1];
			}
			#if CFG_REMINDSOUND_VOLUME
			gCtrlVars.remind_effect_gain_control_unit.enable	= 1;
			gCtrlVars.remind_effect_gain_control_unit.mute 	= 0;
			gCtrlVars.remind_effect_gain_control_unit.gain 	= DigVolTab_32[CFG_REMINDSOUND_VOLUME];
		    #endif
			#if CFG_SHUNNING_EN
			gain = gCtrlVars.remind_effect_gain_control_unit.gain;
			gCtrlVars.remind_effect_gain_control_unit.gain = gCtrlVars.remind_out_dyn_gain;//闪避功能打开时用到
			#endif
			AudioEffectPregainApply(&gCtrlVars.remind_effect_gain_control_unit, remind_in, remind_in, n, 2);
			#if CFG_SHUNNING_EN
			gCtrlVars.remind_effect_gain_control_unit.gain = gain;
			#endif
			if(gCtrlVars.remind_effect_gain_control_unit.enable == 0) remind_in = NULL;
		}
	    else
    	{
		    #if CFG_REMINDSOUND_VOLUME
			gCtrlVars.remind_key_gain_control_unit.enable	= 1;
			gCtrlVars.remind_key_gain_control_unit.mute 	= 0;
			gCtrlVars.remind_key_gain_control_unit.gain 	= DigVolTab_32[CFG_REMINDSOUND_VOLUME];
		    #endif
			AudioEffectPregainApply(&gCtrlVars.remind_key_gain_control_unit, remind_in, remind_in, n, 2);
			if(gCtrlVars.remind_key_gain_control_unit.enable == 0) remind_in = NULL;
    	}
	}
    #endif

	//I2S0_IN音效处理
	#if CFG_I2S0_IN_EN
	if(I2s0_data_in)
	{
	    #if CFG_AUDIO_EFFECT_I2S0_IN_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.i2s0_gain_control_unit, I2s0_data_in, I2s0_data_in, n, 2);
		#endif
	}
    #endif

	//I2S1_IN音效处理
    #if CFG_I2S1_IN_EN
	if(I2s1_data_in)
	{
	    #if CFG_AUDIO_EFFECT_I2S1_IN_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.i2s1_gain_control_unit, I2s1_data_in, I2s1_data_in, n, 2);
		#endif
	}
    #endif

	//SPDIF_IN音效处理
    #if CFG_SPDIF_IN_EN
	if(Spdif_data_in)
	{
	    #if CFG_AUDIO_EFFECT_SPDIF_IN_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.spdif_gain_control_unit, Spdif_data_in, Spdif_data_in, n, 2);
		#endif
		#if CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN
		AudioEffectPitchShifterProApply(&gCtrlVars.pitch_shifter_pro_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

		#if CFG_AUDIO_EFFECT_VOCAL_CUT_EN
        AudioEffectVocalCutApply(&gCtrlVars.vocal_cut_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

		#if CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN
        AudioEffectVocalRemoveApply(&gCtrlVars.vocal_remove_unit,  Spdif_data_in, Spdif_data_in, n);
        #endif

		#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN
        AudioEffectVBApply(&gCtrlVars.music_vb_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

		#if CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN
        AudioEffectVBClassicApply(&gCtrlVars.music_vb_classic_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

        #if CFG_AUDIO_EFFECT_MUSIC_3D_EN
        AudioEffectThreeDApply(&gCtrlVars.music_threed_unit, Spdif_data_in, Spdif_data_in, n);
        #endif

		#if CFG_AUDIO_EFFECT_MUSIC_EQ_EN
		AudioEffectEQApply(&gCtrlVars.music_eq_unit, Spdif_data_in, Spdif_data_in, n, gCtrlVars.adc_line_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_MUSIC_DELAY_EN
		AudioEffectPcmDelayApply(&gCtrlVars.music_delay_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

		#if CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN
		AudioEffectExciterApply(&gCtrlVars.music_exciter_unit, Spdif_data_in, Spdif_data_in, n);
		#endif

		#if CFG_AUDIO_EFFECT_MUSIC_DRC_EN
		AudioEffectDRCApply(&gCtrlVars.music_drc_unit, Spdif_data_in, Spdif_data_in, n);
		#endif
	}
    #endif

	//USB_IN音效处理
    #if CFG_USB_IN_EN
	if(usb_in)
	{
	    #if CFG_AUDIO_EFFECT_USB_IN_GAIN_CONTROL_EN
	    #if CFG_SUPPORT_USB_VOLUME_SET
		gCtrlVars.usb_gain_control_unit.enable = 1;
		gCtrlVars.usb_gain_control_unit.gain   = DigVolTab_64[gCtrlVars.UsbAudioVolume];
		if(gCtrlVars.UsbAudioMute) gCtrlVars.usb_gain_control_unit.gain = 0;
		#endif

		AudioEffectPregainApply(&gCtrlVars.usb_gain_control_unit, usb_in, usb_in, n, 2);
		#endif
	}
    #endif

	#if CFG_DAC0_EN
	//DAC0立体声监听音效处理
	if(monitor_out)
	{
        #if CFG_AUDIO_EFFECT_SWITCH_FADEOUT_FADEIN_EN
        DigitalFadeProcess(b_e_r_mix_tmp,n,2);
        #endif
		#if CFG_AUDIO_EFFECT_MIC_OUT_EQ_EN
		AudioEffectEQApply(&gCtrlVars.mic_out_eq_unit, b_e_r_mix_tmp, b_e_r_mix_tmp, n, 2);
		#endif

		#if CFG_AUDIO_EFFECT_MIC_OUT_GAIN_CONTROL_EN

        #if CFG_BEEP_EN
		if(gCtrlVars.beep_en)
		{
			int32_t Data_L;
			int32_t Data_R;
			int16_t beep_pcm;

			memcpy(echo_tmp, gCtrlVars.RemindSoundAddr, n*2);

			for(s = 0; s < n; s++)
			{
				beep_pcm = echo_tmp[s];

				Data_L = (int32_t)b_e_r_mix_tmp[2*s+0] + (int32_t)beep_pcm;
				Data_R = (int32_t)b_e_r_mix_tmp[2*s+1] + (int32_t)beep_pcm;

				b_e_r_mix_tmp[2 * s + 0] = __SSAT(Data_L , 16);
				b_e_r_mix_tmp[2 * s + 1] = __SSAT(Data_R , 16);
			}
			gCtrlVars.RemindSoundAddr += n*2;
			gCtrlVars.RemindSoundSize -= n*2;
			if(gCtrlVars.RemindSoundSize  < n*4)
			{
				gCtrlVars.beep_en = 0;
				gCtrlVars.RemindSoundAddr = 0;
				gCtrlVars.RemindSoundSize = sizeof(BEEP_TAB);
				gCtrlVars.RemindSoundAddr = (uint8_t *)&BEEP_TAB[0];
				gCtrlVars.beep_en = 0;
			}
		}
        #endif

		#if CFG_USB_MODE == AUDIO_GAME_HEADSET//电竞耳机上用到
		{
			gCtrlVars.mic_out_gain_control_unit.enable = 1;
	        gCtrlVars.mic_out_gain_control_unit.mute = 0;
	        gCtrlVars.mic_out_gain_control_unit.gain   = DigVolTab_64[gCtrlVars.UsbMicToSpeakerVolume];
	        if(gCtrlVars.UsbMicToSpeakerMute) gCtrlVars.mic_out_gain_control_unit.gain = 0;
		}
		#endif
		AudioEffectPregainApply(&gCtrlVars.mic_out_gain_control_unit, b_e_r_mix_tmp, b_e_r_mix_tmp, n, 2);
		#endif

		if(gCtrlVars.MicOnlin == 0 && gCtrlVars.Mic2Onlin == 0)
		{

			memset(b_e_r_mix_tmp, 0, n*2*2);

		}

		for(s = 0; s < n; s++)
		{
			if(line_pcm
				#if CFG_LINE_IN_INSERT_DETECT_EN
				&& (gCtrlVars.LineInOnlin == 1)
				#endif
			)
			{
			    #if CFG_REMIND_MIX_AUDIO_EN
				if(remind_in)
				{
					monitor_out[2*s + 0] = __nds32__clips((((int32_t)line_pcm[2*s + 0] + (int32_t)b_e_r_mix_tmp[2*s + 0] + (int32_t)remind_in[2*s + 0])), 16-1);
					monitor_out[2*s + 1] = __nds32__clips((((int32_t)line_pcm[2*s + 1] + (int32_t)b_e_r_mix_tmp[2*s + 1] + (int32_t)remind_in[2*s + 1])), 16-1);
				}
				else
				#endif
				{
					monitor_out[2*s + 0] = __nds32__clips((((int32_t)line_pcm[2*s + 0] + (int32_t)b_e_r_mix_tmp[2*s + 0])), 16-1);
					monitor_out[2*s + 1] = __nds32__clips((((int32_t)line_pcm[2*s + 1] + (int32_t)b_e_r_mix_tmp[2*s + 1])), 16-1);
				}
			}
			else
			{
			    #if CFG_REMIND_MIX_AUDIO_EN
				if(remind_in)
				{
					monitor_out[2*s + 0] = __nds32__clips((((int32_t)b_e_r_mix_tmp[2*s + 0] + (int32_t)remind_in[2*s + 0])), 16-1);
					monitor_out[2*s + 1] = __nds32__clips((((int32_t)b_e_r_mix_tmp[2*s + 1] + (int32_t)remind_in[2*s + 1])), 16-1);
				}
				else
				#endif
				{
					monitor_out[2*s + 0] = b_e_r_mix_tmp[2*s + 0];
					monitor_out[2*s + 1] = b_e_r_mix_tmp[2*s + 1];
				}
			}

		}

		#if CFG_I2S0_IN_EN
		if(I2s0_data_in)
		{
			for(s = 0; s < n; s++)
			{
				monitor_out[2*s + 0] = __nds32__clips(((int32_t)I2s0_data_in[2*s + 0] + (int32_t)monitor_out[2*s + 0]), 16-1);
				monitor_out[2*s + 1] = __nds32__clips(((int32_t)I2s0_data_in[2*s + 1] + (int32_t)monitor_out[2*s + 1]), 16-1);
			}
		}
        #endif

        #if CFG_I2S1_IN_EN
		if(I2s1_data_in)
		{
			for(s = 0; s < n; s++)
			{
				monitor_out[2*s + 0] = __nds32__clips(((int32_t)I2s1_data_in[2*s + 0] + (int32_t)monitor_out[2*s + 0]), 16-1);
				monitor_out[2*s + 1] = __nds32__clips(((int32_t)I2s1_data_in[2*s + 1] + (int32_t)monitor_out[2*s + 1]), 16-1);
			}
		}
        #endif

        #if CFG_SPDIF_IN_EN
		if(SpdifLockFlag == TRUE)
		{
			if(Spdif_data_in)
			{
				for(s = 0; s < n; s++)
				{
					monitor_out[2*s + 0] = __nds32__clips(((int32_t)Spdif_data_in[2*s + 0] + (int32_t)monitor_out[2*s + 0]), 16-1);
					monitor_out[2*s + 1] = __nds32__clips(((int32_t)Spdif_data_in[2*s + 1] + (int32_t)monitor_out[2*s + 1]), 16-1);
	            }
			}
		}
		#endif

        #if CFG_USB_IN_EN
		if(usb_in)
		{
			for(s = 0; s < n; s++)
			{
				monitor_out[2*s + 0] = __nds32__clips(((int32_t)monitor_out[2*s + 0] + (int32_t)usb_in[2*s + 0]), 16-1);
				monitor_out[2*s + 1] = __nds32__clips(((int32_t)monitor_out[2*s + 1] + (int32_t)usb_in[2*s + 1]), 16-1);
			}
		}
        #endif
	}
	#endif

	#if CFG_DAC1_EN
	//DAC X单声道录音音效处理
	if(record_out)
	{
	    //if(gCtrlVars.reverb_pro_unit.enable)
		//{
		//	memset(rec_bypass_tmp,   0, n * 4);
		//}

		#if CFG_AUDIO_EFFECT_REC_BYPASS_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.user_rec_bypass_gain_control_unit, rec_bypass_tmp, rec_bypass_tmp, n, gCtrlVars.adc_mic_channel_num);
		AudioEffectPregainApply(&gCtrlVars.rec_bypass_gain_control_unit, rec_bypass_tmp, rec_bypass_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_REC_EFFECT_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.user_rec_effect_gain_control_unit, rec_effect_tmp, rec_effect_tmp, n, gCtrlVars.adc_mic_channel_num);
		AudioEffectPregainApply(&gCtrlVars.rec_effect_gain_control_unit, rec_effect_tmp, rec_effect_tmp, n, gCtrlVars.adc_mic_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_REC_AUX_GAIN_CONTROL_EN
		if(line_pcm) AudioEffectPregainApply(&gCtrlVars.rec_aux_gain_control_unit, line_pcm, line_pcm, n, gCtrlVars.adc_line_channel_num);
		#endif

		#if CFG_AUDIO_EFFECT_REC_REMIND_GAIN_CONTROL_EN
		if(remind_in && (gCtrlVars.remind_type == REMIND_TYPE_BACKGROUND)) AudioEffectPregainApply(&gCtrlVars.rec_remind_gain_control_unit, rec_remind_tmp, rec_remind_tmp, n, gCtrlVars.adc_line_channel_num);
		#endif


		AudioEffectPregainApply(&gCtrlVars.user_rec_music_gain_control_unit, rec_music_tmp, rec_music_tmp, n, gCtrlVars.adc_mic_channel_num);


				for(s = 0; s < n; s++)
				{
					rec_mic_tmp[2*s + 0] = __nds32__clips(((int32_t)rec_bypass_tmp[2*s + 0] + (int32_t)rec_effect_tmp[2*s + 0]), 16-1);
					rec_mic_tmp[2*s + 1] = __nds32__clips(((int32_t)rec_bypass_tmp[2*s + 1] + (int32_t)rec_effect_tmp[2*s + 1]), 16-1);
	            }
		AudioEffectPregainApply(&gCtrlVars.user_rec_mic_gain_control_unit, rec_mic_tmp, rec_mic_tmp, n, gCtrlVars.adc_mic_channel_num);

				for(s = 0; s< n; s++)
				{
					record_out[s] = __nds32__clips((((int32_t)rec_music_tmp[2*s + 0] + (int32_t)rec_mic_tmp[2*s + 0]
													 +(int32_t)rec_music_tmp[2*s + 1] + (int32_t)rec_mic_tmp[2*s + 1])), 16-1);


				}

/*

		if(line_pcm
			#if CFG_LINE_IN_INSERT_DETECT_EN
			&& (gCtrlVars.LineInOnlin == 1)
			#endif
		)
		{
			for(s = 0; s < n; s++)
			{
				record_out[s] = __nds32__clips((((int32_t)rec_effect_tmp[2*s+0] + (int32_t)rec_bypass_tmp[2*s+0] + (int32_t)line_pcm[2*s+0]
									    + (int32_t)rec_effect_tmp[2*s+1] + (int32_t)rec_bypass_tmp[2*s+1] + (int32_t)line_pcm[2*s+1])), 16-1);
			}
		}
		else
		{
			for(s = 0; s < n; s++)
			{
				record_out[s] = __nds32__clips((((int32_t)rec_effect_tmp[2*s+0] + (int32_t)rec_bypass_tmp[2*s+0] + 0
						                + (int32_t)rec_effect_tmp[2*s+1] + (int32_t)rec_bypass_tmp[2*s+1] + 0)), 16-1);
			}
		}
*/


        #if CFG_REMIND_MIX_AUDIO_EN
		if(Spdif_data_in)
		{
			for(s = 0; s < n; s++)
			{
				pcm = __nds32__clips( ((int32_t)Spdif_data_in[2*s+0] + (int32_t)Spdif_data_in[2*s+1]),16-1);
				pcm = __nds32__clips( ((int32_t)pcm + (int32_t)record_out[s]),16-1);
				record_out[s] = pcm;
			}
		}
		#endif

        #if CFG_REMIND_MIX_AUDIO_EN
		if(remind_in && (gCtrlVars.remind_type == REMIND_TYPE_BACKGROUND))
		{
			for(s = 0; s < n; s++)
			{
				pcm = __nds32__clips( ((int32_t)rec_remind_tmp[2*s+0] + (int32_t)rec_remind_tmp[2*s+1]),16-1);
				pcm = __nds32__clips( ((int32_t)pcm + (int32_t)record_out[s]),16-1);
				record_out[s] = pcm;
			}
		}
		#endif

        #if CFG_USB_IN_EN
		if(gCtrlVars.usb_audio_upload_flag && usb_in)
		{
			for(s = 0; s < n; s++)
			{
				pcm = __nds32__clips( ((int32_t)usb_in[2*s+0] + (int32_t)usb_in[2*s+1]),16-1);
				pcm = __nds32__clips( ((int32_t)pcm + (int32_t)record_out[s]),16-1);
				record_out[s] = pcm;
			}
		}
		#endif

		#if CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.rec_out_gain_control_unit, record_out, record_out, n, 1);
		#endif

		#if CFG_AUDIO_EFFECT_REC_EQ_EN
		AudioEffectEQApply(&gCtrlVars.rec_eq_unit, record_out, record_out, n, 1);
		#endif

		#if CFG_AUDIO_EFFECT_REC_DRC_EN
		AudioEffectDRCApply(&gCtrlVars.rec_drc_unit, record_out, record_out, n);
		#endif

        #if CFG_AUDIO_EFFECT_PHASE_EN
		AudioEffectPhaseApply(&gCtrlVars.phase_control_unit, record_out, record_out, n, 1);
		#endif

		//AudioEffectPregainApply(&gCtrlVars.user_rec_out_gain_control_unit, record_out, record_out, n, 1);

	}
	#endif

	#if CFG_USB_OUT_EN
    #if CFG_USB_OUT_STEREO_EN
	if(usb_out)
	{
	    if(!record_out)
		{
			#if CFG_AUDIO_EFFECT_REC_BYPASS_GAIN_CONTROL_EN
			AudioEffectPregainApply(&gCtrlVars.rec_bypass_gain_control_unit, rec_bypass_tmp, rec_bypass_tmp, n, gCtrlVars.adc_mic_channel_num);
			#endif

			#if CFG_AUDIO_EFFECT_REC_EFFECT_GAIN_CONTROL_EN
			AudioEffectPregainApply(&gCtrlVars.rec_effect_gain_control_unit, rec_effect_tmp, rec_effect_tmp, n, gCtrlVars.adc_mic_channel_num);
			#endif

			#if CFG_AUDIO_EFFECT_REC_AUX_GAIN_CONTROL_EN
			if(line_pcm) AudioEffectPregainApply(&gCtrlVars.rec_aux_gain_control_unit, line_pcm, line_pcm, n, gCtrlVars.adc_line_channel_num);
			#endif

			#if CFG_AUDIO_EFFECT_REC_REMIND_GAIN_CONTROL_EN
			if(remind_in && (gCtrlVars.remind_type == REMIND_TYPE_BACKGROUND)) AudioEffectPregainApply(&gCtrlVars.rec_remind_gain_control_unit, rec_remind_tmp, rec_remind_tmp, n, gCtrlVars.adc_line_channel_num);
			#endif
    	}
		for(s = 0; s < n; s++)
		{
			if(line_pcm
				#if CFG_LINE_IN_INSERT_DETECT_EN
				&& (gCtrlVars.LineInOnlin == 1)
				#endif
			)
			{
				usb_out[2*s + 0] = __nds32__clips((((int32_t)line_pcm[2*s + 0] + (int32_t)rec_effect_tmp[2*s + 0]  + (int32_t)rec_bypass_tmp[2*s + 0])), 16-1);
				usb_out[2*s + 1] = __nds32__clips((((int32_t)line_pcm[2*s + 1] + (int32_t)rec_effect_tmp[2*s + 1]  + (int32_t)rec_bypass_tmp[2*s + 1])), 16-1);
			}
			else
			{
				usb_out[2*s + 0] = __nds32__clips((((int32_t)rec_effect_tmp[2*s + 0]  + (int32_t)rec_bypass_tmp[2*s + 0])), 16-1);
				usb_out[2*s + 1] = __nds32__clips((((int32_t)rec_effect_tmp[2*s + 1]  + (int32_t)rec_bypass_tmp[2*s + 1])), 16-1);
			}
		}
		#if CFG_REMIND_MIX_AUDIO_EN
		if(remind_in && (gCtrlVars.remind_type == REMIND_TYPE_BACKGROUND))
		{
			for(s = 0; s < n; s++)
			{
				usb_out[2*s + 0] = __nds32__clips((((int32_t)usb_out[2*s + 0]  + (int32_t)rec_remind_tmp[2*s + 0])), 16-1);
				usb_out[2*s + 1] = __nds32__clips((((int32_t)usb_out[2*s + 1]  + (int32_t)rec_remind_tmp[2*s + 1])), 16-1);
			}
		}
		#endif
		#if CFG_USB_IN_EN
		if(gCtrlVars.usb_audio_upload_flag && usb_in)
		{
			for(s = 0; s < n; s++)
			{
				usb_out[2*s + 0] = __nds32__clips((((int32_t)usb_out[2*s + 0]  + (int32_t)usb_in[2*s + 0])), 16-1);
				usb_out[2*s + 1] = __nds32__clips((((int32_t)usb_out[2*s + 1]  + (int32_t)usb_in[2*s + 1])), 16-1);
			}
		}
		#endif
		#if CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN
		#if CFG_SUPPORT_USB_VOLUME_SET
        gCtrlVars.rec_usb_out_gain_control_unit.enable = 1;
        gCtrlVars.rec_usb_out_gain_control_unit.mute = 0;
        gCtrlVars.rec_usb_out_gain_control_unit.gain   = DigVolTab_64[gCtrlVars.UsbMicVolume];
        if(gCtrlVars.UsbMicMute) gCtrlVars.rec_usb_out_gain_control_unit.gain = 0;
        AudioEffectPregainApply(&gCtrlVars.rec_usb_out_gain_control_unit, usb_out, usb_out, n, 2);
		#endif
		#endif
		#if CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN
		AudioEffectPregainApply(&gCtrlVars.rec_out_gain_control_unit, usb_out, usb_out, n, 2);
		#endif

	}
    #endif
	#endif
}
