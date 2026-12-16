/**
 **************************************************************************************
 * @file    ctrlvars.h
 * @brief   Control Variables Definition
 * 
 * @author  Aissen Li
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */
 
#ifndef __CTRLVARS_H__
#define __CTRLVARS_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include <stdint.h>
#include "user_config.h"
#include "audio_effect.h"
#include "audio_effect_library.h"
#include "beamforming.h"
#include "vocalcut.h"

#include "sys_gpio.h"
#include "pwm.h"
#define  CTRL_VARS_SYNC_WORD            (0x43564347)

#define  MIN_VOLUME                     (0)
#define  MAX_VOLUME                     (63)
#define  VOLUME_COUNT                   (MAX_VOLUME - MIN_VOLUME + 1)
#define  MIN_BASS_TREB_GAIN             (-12)
#define  MAX_BASS_TREB_GAIN             (+12)
#define  MIN_MIC_DIG_STEP               (0)
#define  MAX_MIC_DIG_STEP               (15)
#define  MIN_MUSIC_DIG_STEP             (0)
#define  MAX_MUSIC_DIG_STEP             (15)
#define  BASS_TREB_GAIN_STEP            (1)
#define  MIN_AUTOTUNE_STEP              (0)
#define  MAX_AUTOTUNE_STEP              (11)

#if CFG_AUDIO_EFFECT_MIC_AEC_EN
#define AEC_SIZE		    (sizeof(BlueAECContext))
#endif
#define PCM_DELAY_SIZE		(sizeof(PCMDelay))
#define EXCITER_SIZE		(sizeof(ExciterContext))
#define EXPANDER_SIZE		(sizeof(ExpanderContext))
#define BEAMFORM_SIZE		(sizeof(BeamformingContext))
#define BLUE_AEC_SIZE		(sizeof(BlueNSContext128))//BlueNSContext BlueAECContext
#define AUTOTUNE_SIZE		(sizeof(AutoTuneContext))
#define DRC_SIZE			(sizeof(DRCContext))
#define ECHO_SIZE			(sizeof(EchoContext))
#define ECHO_S_SIZE 		(22100)
#define FREQSHIFTER_SIZE	(sizeof(FreqShifterContext))
#define FREQSHIFTER_FINE_SIZE			(sizeof(FreqShifterFineContext))
#define HOWLING_SIZE		(sizeof(HowlingContext))
#define HOWLING_FINE_SIZE		(sizeof(HowlingFineContext))
#define SILENCE_SIZE		(sizeof(SilenceDetectorContext))
#define PS_SIZE				(sizeof(PSContext))
#define PS_PRO_SIZE		    (sizeof(PitchShifterProContext))
#define REVERB_SIZE			(sizeof(ReverbContext))
#define PLATE_REVERB_SIZE	(sizeof(PlateReverbContext))
#define REVERB_PRO_SIZE     MAX_REVERB_PRO_CONTEXT_SIZE_44100
#define REVERB_PRO_32K_SIZE 			MAX_REVERB_PRO_CONTEXT_SIZE_32000
#define VOICECHANGER_SIZE	(sizeof(VoiceChangerContext))
#define VOICECHANGER_PRO_SIZE	(sizeof(VoiceChangerProContext))
#define EQ_SIZE				(sizeof(EQContext))
#define VOCALCUT_SIZE	    (sizeof(VocalCutContext))
#define VOCALREMOVE_SIZE	(sizeof(VocalRemoverContext))
#define THREED_SIZE         (sizeof(ThreeDContext))
#define THREED_PLUS_SIZE         		(sizeof(ThreeDPlusContext))
#define VB_SIZE             (sizeof(VBContext))
#define VBCLASSIC_SIZE      (sizeof(VBClassicContext))
#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
#define STEREO_WIDEN_SIZE   (sizeof(StereoWidenerContext))
#endif
#define AUTO_WATH_SIZE      (sizeof(AutoWahContext))
#define CHORUS_SIZE         (sizeof(ChorusContext))
#define PINGPONG_SIZE       (sizeof(PingPongContext))
#define AUTOWAH_SIZE         		    (sizeof(AutoWahContext))
#define FLANGER_SIZE                    (sizeof(FlangerContext))
#define VIR_SURROUND_SIZE    (sizeof(VirtualSurroundContext))
#define OVERDRIVE_SIZE                  (sizeof(OverdriveContext))
#define DISTORTION_SIZE                 (sizeof(DistortionExpContext))
#define PITCH_DECTOR_SIZE               (sizeof(PitchDetectorContext))
#define BLUE_NS_128_SIZE                (sizeof(BlueNSContext128))
#define BLUE_NS_256_SIZE                (sizeof(BlueNSContext256))
#define BLUE_NS_512_SIZE                (sizeof(BlueNSContext512))
#define PSDET_SIZE			            (sizeof(PitchDetectorContext))
#define EQ_DRC_STRUCT_SIZE              (sizeof(EQDRCContext))
#define FADER_SIZE                      (sizeof(FaderContext))
#define OVERDRIVER_POLY_SIZE            (sizeof(OverdrivePolyContext))
#define DISTORTION_DS1_SIZE             (sizeof(DistortionDS1Context))
#define COMPANDER_SIZE                  (sizeof(CompanderContext))
#define LOW_LEVEL_COMPRESSOR_SIZE       (sizeof(LowLevelCompressorContext))
#define BEAT_TRACKER_SIZE               ((sizeof(BeatTrackerContext)))

typedef enum _MUSIC_ANA_CHAN
{
    MUSIC_ANA_CHAN_LINE1,
	MUSIC_ANA_CHAN_LINE2, 
	MUSIC_ANA_CHAN_LINE3,
	MUSIC_ANA_CHAN_FMIN,
	MUSIC_ANA_CHAN_LINE2_FMIN, 
} MUSIC_ANA_CHAN;
	

typedef enum _EFFECT_MODE
{
    EFFECT_MODE_NORMAL=10,
	EFFECT_MODE_ECHO, 
	EFFECT_MODE_REVERB,
	EFFECT_MODE_ECHO_REVERB,
    EFFECT_MODE_PITCH_SHIFTER,    
    EFFECT_MODE_VOICE_CHANGER,   
    EFFECT_MODE_AUTO_TUNE, 
    EFFECT_MODE_BOY,
    EFFECT_MODE_GIRL,
    EFFECT_MODE_KTV,
    EFFECT_MODE_BaoYin,
    EFFECT_MODE_HunXiang,    
	EFFECT_MODE_HunXiang2,
    EFFECT_MODE_DianYin,
    EFFECT_MODE_MoYin,
    EFFECT_MODE_HanMai,
    EFFECT_MODE_NanBianNv,
    EFFECT_MODE_NvBianNan,
    EFFECT_MODE_WaWaYin,
    EFFECT_MODE_UsbMicNS,
    //User can add other effect mode
} EFFECT_MODE;

typedef enum _REMIND_TYPE
{
    REMIND_TYPE_KEY,
	REMIND_TYPE_BACKGROUND, 

} REMIND_TYPE;

typedef struct
{
  uint8_t eff_mode;
  const uint8_t *EffectParamas;
  uint16_t   len;
  char *name;
  
}AUDIO_EFF_PARAMAS;

#define MAX_EFFECT_MODE EFFECT_MODE_ECHO_REVERB
#define DEFAULT_EFFECT_MODE EFFECT_MODE_NORMAL

typedef enum _ANA_INPUT_TYPE
{
    ANA_INPUT_TYPE_NONE,
	ANA_INPUT_TYPE_MIC,
	ANA_INPUT_TYPE_LINEIN,
} ANA_INPUT_TYPE;

typedef enum _EQ_MODE
{
    EQ_MODE_FLAT,
	EQ_MODE_CLASSIC,	
	EQ_MODE_POP,
	EQ_MODE_ROCK,
	EQ_MODE_JAZZ,
	EQ_MODE_VOCAL_BOOST,
} EQ_MODE;

typedef enum _MUSIC_INPUT_TYPE
{
    MUSIC_INPUT_TYPE_NONE,
	MUSIC_INPUT_TYPE_LINEIN1,
	MUSIC_INPUT_TYPE_LINEIN2,
	MUSIC_INPUT_TYPE_LINEIN3,
	MUSIC_INPUT_TYPE_LINEIN4,
	MUSIC_INPUT_TYPE_OPTICAL,
	MUSIC_INPUT_TYPE_COAXIAL,
	MUSIC_INPUT_TYPE_HDMI,
	MUSIC_INPUT_TYPE_USB,
	//MUSIC_INPUT_TYPE_I2S1,
	//MUSIC_INPUT_TYPE_I2S2,
} MUSIC_INPUT_TYPE;

typedef struct __PcmDelayUnit
{
	PCMDelay            *ct;
	uint32_t  			enable;
	int32_t             delay;
	int32_t             max_delay;
	int32_t    			delay_samples;
	int32_t 		 	max_delay_samples;
	int32_t         	high_quality;
	uint8_t          	*s_buf;
	uint32_t   		    param_cnt;
	uint8_t             channel;

} PcmDelayUnit;

typedef struct __ExciterUnit
{
	ExciterContext      *ct;
	uint32_t  			enable;
	int32_t 			f_cut;
	int32_t 			dry;
	int32_t 			wet;
	uint32_t   		    param_cnt;
	uint8_t             channel;

} ExciterUnit;

typedef struct __AutoTuneUnit
{
	AutoTuneContext *ct;
	int16_t 		 enable;
	int16_t 		 key;
	int16_t  		 snap_mode;
	int16_t    	 param_cnt;
	int16_t         pitch_accuracy;
	uint8_t          channel;

} AutoTuneUnit;

typedef struct __DRCUnit
{
	DRCContext 		*ct;
	int16_t 		 enable;
	int16_t 		 mode;
	int16_t          cf_type;
	int16_t 		 q_l;
	int16_t 		 q_h;
	int32_t 		 fc[2];
	int32_t  		 threshold[4];
	int32_t  		 ratio[4];
	int32_t  		 attack[4];
	int32_t  		 release[4];
	int32_t  		 pregain[4];
	int16_t    	     param_cnt;
	uint8_t          channel;

} DRCUnit;

typedef struct __EchoUnit
{
	EchoContext 	*ct;
	uint8_t			*s_buf;
	int16_t 		 enable;
	int16_t  		 fc;
	int16_t  		 attenuation;
	int16_t  		 delay;
	int16_t          delay_bakup;
	int16_t  		 max_delay;
	int32_t  		 delay_samples;
	int16_t          quality_mode;//0,1=normal echo, 0,2=24bit echo
	int32_t 		 max_delay_samples;
	int16_t          dry;
	int16_t          wet;
	int16_t  		 direct_sound;
	int16_t     	 param_cnt;
	uint8_t          channel;

} EchoUnit;


typedef struct __ExpanderUnit
{
	ExpanderContext *ct;
	int16_t  		 enable;
	int16_t   		 threshold;
	int16_t   		 ratio;
	int16_t   		 attack_time;
	int16_t   		 release_time;
	int16_t   		 param_cnt;
	uint8_t          channel;

} ExpanderUnit;


typedef struct __FreqShifterUnit
{
	FreqShifterContext *ct;
	uint32_t  			enable;
	int32_t    			deltaf;
	uint8_t             fade_step;
	uint8_t             auto_on_flag;
	uint32_t   		    param_cnt;
	uint8_t             channel;

} FreqShifterUnit;

typedef struct __FreqShifterFineUnit
{
	FreqShifterFineContext *ct;
	uint16_t  			enable;
	int32_t    			deltaf;

} FreqShifterFineUnit;


typedef struct __HowlingDectorUnit
{
	HowlingContext 		*ct;
	uint32_t        	 enable;
	int32_t 			 suppression_mode;
	uint32_t   		     param_cnt;
} HowlingDectorUnit;

typedef struct __HowlingDectorFineUnit
{
	HowlingFineContext 	*ct;
	uint32_t        	 enable;
	int16_t 			 q_min;
	int16_t   		     q_max;
} HowlingDectorFineUnit;

typedef struct __SilenceDetectorUnit
{
	SilenceDetectorContext *ct;
	uint32_t        	   enable;
	uint32_t        	   level;
	uint8_t                channel;

} SilenceDetectorUnit;

typedef struct __VocalCutUnit
{
	VocalCutContext *ct;
	uint32_t 	   enable;
	int32_t 	   wetdrymix;
	uint32_t 	   vocal_cut_en;
	uint8_t        channel;

} VocalCutUnit;

typedef struct __VocalRemoveUnit
{
	VocalRemoverContext   *ct;
	uint32_t 	          enable;
	int32_t 	          lower_freq;
	int32_t 	          higher_freq;
	int32_t 	          step_size;
	uint32_t              vocal_remove_en;
	uint8_t        		  channel;
} VocalRemoveUnit;

typedef struct __ChorusUnit
{
	ChorusContext *ct;
	uint32_t 			 enable;
	int32_t 			 delay_length;
	int32_t 		     mod_depth;
	uint32_t   	 		 mod_rate;
	uint32_t   	 		 feedback;
	uint32_t   	 		 dry;
	uint32_t   	 		 wet;
	uint8_t              channel;

} ChorusUnit;

typedef struct __PitchShifterUnit
{
	PSContext 			*ct;
	uint32_t 			 enable;
	int32_t  			 semitone_steps;
	uint32_t   		     param_cnt;
	uint8_t              channel;

} PitchShifterUnit;

typedef struct __PitchShifterProUnit
{
	PitchShifterProContext 			*ct;
	uint32_t 			 enable;
	int32_t  			 semitone_steps;
	uint32_t   		     param_cnt;
	uint8_t              channel;

} PitchShifterProUnit;

typedef struct __ReverbUnit
{
	ReverbContext	 *ct;
	uint32_t 		 enable;
	int32_t 		 dry_scale;
	int32_t 		 wet_scale;
	int32_t 		 width_scale;
	int32_t 		 roomsize_scale;
	int32_t 		 damping_scale;
	uint32_t         mono;
	uint32_t   		 param_cnt;
	uint8_t          channel;

} ReverbUnit;

typedef struct __PlateReverbUnit
{
	PlateReverbContext	 *ct;
	uint32_t 		 enable;
	int32_t highcut_freq;
	int32_t modulation_en;
	int32_t predelay; 
	int32_t diffusion;
	int32_t decay; 
	int32_t damping;
	int32_t wetdrymix;
	uint8_t channel;

} PlateReverbUnit;


typedef struct __ReverbProUnit
{
	uint8_t *ct; 
	uint32_t enable;	
	uint32_t enable_bak;
	int32_t dry;
	int32_t wet;
	int32_t erwet;
	int32_t erfactor;
	int32_t erwidth;
	int32_t ertolate;
	int32_t rt60;
	int32_t delay;
	int32_t width;
	int32_t wander;
	int32_t spin;
	int32_t inputlpf;
	int32_t damplpf;
	int32_t basslpf;
	int32_t bassb;
	int32_t outputlpf;
	int32_t sample_rate;
	uint8_t channel;
} ReverbProUnit;


typedef struct __ThreeDUnit
{
	ThreeDContext *ct;
	uint32_t 	   enable;
	int32_t  	   intensity;
	uint32_t   	   param_cnt;
	uint32_t 	   three_d_en;
	uint8_t        channel;

} ThreeDUnit;
typedef struct __ThreeDPlusUnit
{
	ThreeDPlusContext *ct;
	uint32_t 	   enable;
	int32_t  	   intensity;
	uint32_t   	   param_cnt;
	uint32_t 	   three_d_en;
	uint8_t        channel;

} ThreeDPlusUnit;
typedef struct __VBUnit
{
	VBContext 	 *ct;
	uint32_t 	  enable;
	int32_t 	  f_cut;
	int32_t 	  intensity;
	int32_t 	  enhanced;
	uint32_t   	  param_cnt;
	uint32_t 	  vb_en;
	uint32_t      vb_en_bak;
	uint8_t       channel;

} VBUnit;
typedef struct __VBSurroundUnit
{
	VirtualSurroundContext 	 *ct;
	uint16_t 	  enable;
	uint8_t       channel;

} VBSurrounddUnit;

typedef struct __VBClassicUnit
{
	VBClassicContext 	 *ct;
	uint32_t 	  enable;
	int32_t 	  f_cut;
	int32_t 	  intensity;
	uint32_t   	  param_cnt;
	uint32_t 	  vb_en;
	uint32_t      vb_en_bak;
	uint8_t       channel;

} VBClassicUnit;

#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN 
typedef struct __StereoWindenUnit
{
	StereoWidenerContext *ct;
	uint16_t 			 enable;
	int32_t 			 shaping;
	uint8_t              channel;

} StereoWindenUnit;
#endif

typedef struct __VoiceChangerUnit
{
	VoiceChangerContext *ct;
	uint32_t 			 enable;
	int32_t 			 pitch_ratio;
	int32_t 		     formant_ratio;
	uint32_t   	 		 param_cnt;
	uint8_t              channel;

} VoiceChangerUnit;

typedef struct __VoiceChangerProUnit
{
	VoiceChangerProContext *ct;
	uint32_t 			 enable;
	uint32_t 			 enable_bak;
	int32_t 			 pitch_ratio;
	int32_t 		     formant_ratio;
	uint32_t   	 		 param_cnt;
	uint8_t              channel;

} VoiceChangerProUnit;

typedef struct __AecUnit
{
	BlueAECContext *ct;
	uint32_t 			 enable;
	uint8_t				 param_cnt;
	uint8_t				 param1_name_len;
	char				 param1_name[9];
	uint8_t 			 param1_state;
	uint16_t 			 param1_value_min;
	uint16_t 			 param1_value_max;
	uint16_t 			 es_level;
//	uint8_t				 param2_name_len;
//	char				 param2_name[10];
//	uint8_t 			 param2_state;
//	uint16_t 			 param2_value_min;
//	uint16_t 			 param2_value_max;
//	uint16_t 			 ns_level;

} AecUnit;

typedef struct __FilterParams
{
	uint32_t 	enable;
	int32_t		type;           /**< filter type, @see EQ_FILTER_TYPE_SET                               */
	uint32_t	f0;             /**< center frequency (peak) or mid-point frequency (shelf)             */
	int32_t		Q;              /**< quality factor (peak) or slope (shelf), format: Q6.10              */
	int32_t		gain;           /**< Gain in dB, format: Q8.8 */
} FilterParams;

typedef struct __EQUnit
{
	EQContext 		*ct;
	uint16_t         enable;
	int16_t 		 pregain;
	uint16_t         calculation_type;
	FilterParams	 eq_params[10];
	EQFilterParams  *filter_params;
	uint32_t   		 param_cnt;
	uint32_t 		 filter_count;
	uint8_t          channel;

} EQUnit;

typedef struct __PingPongUnit
{
	PingPongContext  *ct;
	uint16_t         enable;
	int16_t          attenuation;
	int32_t          delay;
	int32_t  		 max_delay;
	int32_t          high_quality;
	int32_t          wetdrymix;
	int32_t          delay_samples;
	int32_t 		 max_delay_samples;
	uint8_t          *s;
} PingPongUnit;

typedef struct __AutoWahUnit
{
	AutoWahContext  *ct;
	uint16_t         enable;
	uint16_t         modulation_rate;
	uint16_t         min_frequency;
	uint16_t         max_frequency;
	uint16_t         depth;
	uint16_t 		 dry;
	uint16_t 		 wet;
} AutoWahUnit;

typedef struct __ns2micUnit
{

	BlueNSContext128 	   *aec1_ct;//BlueAECContext
	BlueNSContext128 	   *aec2_ct;
	BeamformingContext *bf_ct;

	int16_t            enable;
	int16_t            es_level;
	int16_t			   ns_level;
	int16_t			   mic_num;

} ns2micUnit;

typedef struct __PhaseControlUnit
{
	uint32_t      enable;
	uint32_t      phase_difference;
	uint8_t       channel;
} PhaseControlUnit;

typedef struct __GainControlUnit
{
	uint16_t      enable;
	uint16_t      mute;
	uint16_t      gain;
	uint16_t      gain_backup;	
	uint8_t       channel;
} GainControlUnit;


typedef struct __FlangerUnit
{
	FlangerContext  *ct;
	int16_t          enable;
	int16_t          delay_length;
	int16_t          mod_depth;
	int16_t  		 mod_rate;
	int16_t          feedback;
	int16_t  		 dry;
	int16_t  		 wet;
} FlangerUnit;

typedef struct __OverdriveUnit
{
	OverdriveContext  *ct;
	int16_t          enable;
	int16_t          threshold_compression;
} OverdriveUnit;

typedef struct __OverdrivePolyUnit
{
	OverdrivePolyContext  *ct;
	int16_t          enable;
	int16_t          gain;
	int16_t          out_level;
} OverdrivePolyUnit;
typedef struct __DistortionUnit
{
	DistortionExpContext  *ct;
	int16_t          enable;
	int16_t          gain;
	int16_t  		 dry;
	int16_t  		 wet;
} DistortionUnit;
typedef struct __DistortionDS1Unit
{
	DistortionDS1Context  *ct;
	int16_t          enable;
	int16_t          distortion_level;
	int16_t          out_level;
} DistortionDS1Unit;

typedef struct __PitchDetectorUnit
{
	PitchDetectorContext  *ct;
	int16_t          enable;
	int16_t          pitch_min;
	int16_t  		 pitch_max;
	int16_t  		 window_size;
	int16_t          step_size;
	int16_t          confidence_threshold;
	int32_t          confidence;
	int32_t  		  sample_rate;
	int32_t        	  freq;
	int32_t        	  freq_bak;
	uint8_t           channel;

} PitchDetectorUnit;

typedef struct __BlueNsUnit
{
	BlueNSContext128  *ct_128;
	BlueNSContext256  *ct_256;
	BlueNSContext512  *ct_512;
	int16_t            enable;
	int16_t 			 ns_level;
	int16_t              block_size;
} BlueNsUnit;
//----------------------//

typedef struct __EQDRCUnit
{
	EQDRCContext  *ct;
	int16_t       enable;
	int16_t       reserve1;
	int16_t       reserve2;
	//eq-----------------------------//
	FilterParams  eq_params[10];
	//drc-----------------------------//
	int16_t 	  drc_mode;
	int16_t       cf_type;
	int16_t 	  q_l;
	int16_t 	  q_h;
	int32_t 	  fc[2];
	int32_t  	  threshold[4];
	int32_t  	  ratio[4];
	int32_t  	  attack_tc[4];
	int32_t  	  release_tc[4];
	int32_t  	  pregain[4];
	//eq------------------------------//
	EQFilterParams  *filter_params;
	uint16_t   	  param_cnt;
	uint16_t 	  filter_count;
	uint8_t       channel;

} EQ_DRCUnit;


typedef struct __BeatTrackerUnit
{
	BeatTrackerContext  *ct;
	uint16_t  			enable;
	uint16_t            silence_threshold;
	float               bpm;
} BeatTrackerUnit;
//-----------------------------------//
typedef struct __FaderUnit
{
	FaderContext  *in_ct;
	FaderContext  *out_ct;
	int16_t       enable;
	int16_t       pitch_min;
} FaderUnit;
//---------------------------------------//
typedef struct __CompanderUnit
{
	CompanderContext  *ct;
	int16_t            enable;
	int16_t 		   threshold;
	int16_t            ratio_below;
	int16_t 		   ratio_above;
	int16_t            attack_time;
	int16_t 		   release_time;
	int16_t            pregain;
	int16_t            channel;
} CompanderUnit;

typedef struct __LowLevelCompressorUnit
{
	LowLevelCompressorContext  *ct;
	int16_t                    enable;
	int16_t 		           threshold;
	int16_t                    gain;
	int16_t                    attack_time;
	int16_t 		           release_time;
	int16_t                    channel;
} LowLevelCompressorUnit;
typedef struct _ControlVariablesContext
{
    //Syncword
    uint32_t 			SyncWord;
    uint32_t 			Version;
    uint16_t 			VarsSize;
    uint16_t 			CrcValue;
	uint32_t 			SamplesPerFrame;
	uint32_t 			SamplesPerFrameBak;
	uint32_t            pll_clk_source;

	//for system control 0x01
	uint32_t            sys_mode;
	uint32_t            sys_reset;
	uint32_t            sys_sample_rate_en;
	uint32_t 		    sample_rate;
	uint32_t 		    sys_sample_rate;
	uint32_t            sys_mclk_src_en;
	uint32_t            mclk_source;
	uint32_t            CpuMaxFreq;
	
	//for System status 0x02
    uint16_t 			cpu_mips;
	uint32_t 			UsedRamSize;
	uint8_t 			AutoRefresh;//调音时音效参数发生改变，上位机会自动读取音效数据，1=允许上位读，0=不需要上位机读取
    
	//for ADC0 PGA      0x03
    volatile uint32_t   pga0_l_channel;
    volatile uint32_t   pga0_r_channel;
    uint32_t            pga0_l_gain;
    uint32_t            pga0_r_gain;	
    uint8_t             pga0_r_boost;
    uint8_t             pga0_l_boost;
	uint32_t            pga0_zero_cross;
	uint32_t            pga0_diff_en;
	uint32_t            pga0_diff_mode;
	uint32_t            pga0_diff_l_gain;
	uint32_t            pga0_diff_r_gain;
	uint32_t            pga0_l_mute;
	uint32_t            pga0_r_mute;
	
    uint32_t            line1_l_gain;
    uint32_t            line1_r_gain;	
    uint32_t            line2_0_l_gain;///PGA0 for line2
    uint32_t            line2_0_r_gain;///PGA0 for line2
    uint8_t             mic4_l_gain;
    uint8_t             mic3_r_gain;	
    uint8_t             mic4_l_boost;
    uint8_t             mic3_r_boost;
	

	//for ADC0 DIGITAL  0x04
	uint32_t 		    adc0_sample_rate;
    uint32_t         	adc0_dig_channel_en;
	uint32_t  			adc0_dig_mute;
	uint32_t  		    adc0_dig_l_mute;
	uint32_t  		    adc0_dig_r_mute;
    uint32_t  			adc0_dig_l_vol;
    uint32_t  			adc0_dig_r_vol;
	bool  			    adc0_lr_swap;
	uint16_t            adc0_dc_blocker;
	uint8_t             adc0_fade_time;
	uint32_t            adc0_mclk_src;
	uint32_t            adc0_dc_blocker_en;
	
	//for AGC0 ADC0     0x05
	uint32_t            agc0_mode;
	uint32_t            agc0_max_level;
	uint32_t            agc0_target_level;
	uint32_t            agc0_max_gain;
	uint32_t            agc0_min_gain;
	uint32_t            agc0_gainoffset;
	uint32_t            agc0_fram_time;
	uint32_t            agc0_hold_time;
	uint32_t            agc0_attack_time;
	uint32_t            agc0_decay_time;
	uint32_t            agc0_noise_gate_en;
	uint32_t            agc0_noise_threshold;
	uint32_t            agc0_noise_gate_mode;
	uint32_t            agc0_noise_time;
	
	//for ADC1 PGA      0x06
	volatile uint32_t   pga1_l_channel;
    volatile uint32_t  	pga1_r_channel;	
    uint32_t            pga1_l_gain;
    uint32_t            pga1_r_gain;	
    uint8_t             pga1_r_boost;
    uint8_t             pga1_l_boost;
	uint32_t            pga1_zero_cross;
	uint32_t            pga1_l_mute;
	uint32_t            pga1_r_mute;

    uint32_t            line3_l_gain;
    uint32_t            line3_r_gain;	
    uint32_t            line2_1_l_gain;///PGA1 for line2
    uint32_t            line2_1_r_gain;///PGA1 for line2
    uint32_t            fm_l_gain;
    uint32_t            fm_r_gain;	    
    uint8_t             mic2_l_gain;
    uint8_t             mic1_r_gain;	
    uint8_t             mic2_l_boost;
    uint8_t             mic1_r_boost;	

	//for ADC1 DIGITAL  0x07
	uint32_t 		    adc1_sample_rate;
    uint32_t         	adc1_dig_channel_en;
	uint32_t  			adc1_dig_mute;
	uint32_t  			adc1_dig_l_mute;
	uint32_t  	        adc1_dig_r_mute;	
    uint32_t  			adc1_dig_l_vol;
    uint32_t  			adc1_dig_r_vol;
	bool  			    adc1_lr_swap;
	uint16_t            adc1_dc_blocker;
	uint8_t             adc1_fade_time;
	uint32_t            adc1_mclk_src;
	uint32_t            adc1_dc_blocker_en;
	
	//for AGC1  ADC1    0x08
	uint32_t            agc1_mode;
	uint32_t            agc1_max_level;
	uint32_t            agc1_target_level;
	uint32_t            agc1_max_gain;
	uint32_t            agc1_min_gain;
	uint32_t            agc1_gainoffset;
	uint32_t            agc1_fram_time;
	uint32_t            agc1_hold_time;
	uint32_t            agc1_attack_time;
	uint32_t            agc1_decay_time;
	uint32_t            agc1_noise_gate_en;
	uint32_t            agc1_noise_threshold;
	uint32_t            agc1_noise_gate_mode;
	uint32_t            agc1_noise_time;

	//for DAC0          0x09
	uint32_t            dac0_en;
	uint32_t            dac0_sample_rate;
	uint32_t            dac0_dig_mute;
	uint32_t            dac0_dig_l_mute;
	uint32_t            dac0_dig_r_mute;
	uint32_t            dac0_dig_l_vol;
	uint32_t            dac0_dig_r_vol;
	uint32_t            dac0_dither;
	uint32_t            dac0_scramble;
	uint8_t             dac0_out_mode;
	uint8_t             dac0_pause_en;
	uint8_t             dac0_sample_mode;
	uint32_t            dac0_scf_mute; 
	uint8_t             dac0_fade_time;
	uint8_t             dac0_zeros_number;
	uint32_t            dac0_mclk_src;
	
	//for DAC1          0x0a
	uint32_t            dac1_en;
	uint32_t            dac1_sample_rate;
	uint32_t            dac1_dig_mute;
	uint32_t            dac1_dig_vol;
	uint32_t            dac1_dither;
	uint32_t            dac1_scramble;
	uint8_t             dac1_out_mode;
	uint8_t             dac1_pause_en;
	uint8_t             dac1_sample_mode;
	uint32_t            dac1_scf_mute; 
	uint8_t             dac1_fade_time;
	uint8_t             dac1_zeros_number;	
	uint32_t            dac1_mclk_src;
	
	//for i2s0          0x0b
    uint32_t  			i2s0_dig_vol;
	uint32_t            i2s0_tx_en;
	uint32_t            i2s0_rx_en;
	uint32_t            i2s0_sample_rate;
	uint32_t            i2s0_mclk_src;
	uint32_t            i2s0_work_mode;
	uint32_t            i2s0_word_len;
	bool                i2s0_mono;
	uint32_t            i2s0_fade_time;
	uint32_t            i2s0_format;
	uint32_t            i2s0_bclk_invert_en;
	uint32_t            i2s0_lrclk_invert_en;
	
	//for i2s1          0x0c
    uint32_t  			i2s1_dig_vol;
	uint32_t            i2s1_tx_en;
	uint32_t            i2s1_rx_en;
	uint32_t            i2s1_sample_rate;
	uint32_t            i2s1_mclk_src;
	uint32_t            i2s1_work_mode;
	uint32_t            i2s1_word_len;
	bool                i2s1_mono;
	uint32_t            i2s1_fade_time;
	uint32_t            i2s1_format;
	uint32_t            i2s1_bclk_invert_en;
	uint32_t            i2s1_lrclk_invert_en;

	//for spdif
	uint32_t  			spdif_en;
	uint32_t  			spdif_sample_rate;
	uint32_t  			spdif_channel_mode;
	uint32_t  			spdif_in_gpio;
	uint16_t  			spdif_lock_status;
    uint32_t 		    spdif_dig_vol;
	
	//for usb
    uint32_t 			usb_dig_vol;
	
	//for remind
    uint32_t 			remind_dig_vol;
	uint8_t* 			RemindSoundAddr;
    uint32_t 			RemindSoundSize;

    //adc channel flags
    uint32_t			adc_line_channel_num;
    uint32_t			adc_mic_channel_num;

    //Audio Effects
    ns2micUnit			ns_2mic_unit;
	AecUnit             mic_aec_unit;
	BlueNsUnit          mic_blue_ns_unit;
    PcmDelayUnit        music_delay_unit;
	ExciterUnit         music_exciter_unit;
    AutoTuneUnit 		auto_tune_unit;
    DRCUnit 	   		music_drc_unit;
	DRCUnit 	   		mic_drc_unit;
    DRCUnit     		rec_drc_unit;
    EchoUnit     		echo_unit;
    ExpanderUnit		music_expander_unit;
    ExpanderUnit		mic_expander_unit;
	ThreeDUnit          music_threed_unit;
	VBUnit              music_vb_unit;
	VBSurrounddUnit     music_vb_surround_unit;
	VBClassicUnit       music_vb_classic_unit;
	#if CFG_AUDIO_EFFECT_STEREO_WIDEN_EN
	StereoWindenUnit    stereo_winden_unit;
	#endif
    PitchShifterUnit    pitch_shifter_unit;
	PitchShifterProUnit pitch_shifter_pro_unit;
    ReverbUnit  		reverb_unit;
	PlateReverbUnit     plate_reverb_unit;
	ReverbProUnit       reverb_pro_unit;
    VoiceChangerUnit    voice_changer_unit;
	VoiceChangerProUnit voice_changer_pro_unit;
	FreqShifterUnit     freq_shifter_unit;
    #if CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN
	FreqShifterFineUnit freq_shifter_fine_unit;
    #endif
	HowlingDectorUnit   howling_dector_unit;

	HowlingDectorFineUnit howling_dector_fine_unit;

	SilenceDetectorUnit MicAudioSdct_unit;
	SilenceDetectorUnit MusicAudioSdct_unit;
	VocalCutUnit        vocal_cut_unit;
	VocalRemoveUnit     vocal_remove_unit;
	ChorusUnit          chorus_unit;
    EQUnit	   			music_eq_unit;
	EQUnit	   			mic_pre_eq_unit;
    EQUnit	   			mic_bypass_eq_unit;
    EQUnit	   			mic_echo_eq_unit;
    EQUnit	   			mic_reverb_eq_unit;
    EQUnit	   			mic_out_eq_unit;
    EQUnit	   			rec_eq_unit;
    #if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
    EQ_DRCUnit          music_eq_drc_unit;
    EQ_DRCUnit          rec_eq_drc_unit;
    #endif

    #if CFG_AUDIO_EFFECT_FADER_EN
    FaderUnit           fader_unit;
    #endif
	PhaseControlUnit    phase_control_unit;
	PingPongUnit        ping_pong_unit;
	AutoWahUnit         auto_wah_unit;
	FlangerUnit         flanger_uint;
    #if CFG_AUDIO_EFFECT_OVERDRIVER_EN
	OverdriveUnit       overdrive_unit;
    #endif
    #if CFG_AUDIO_EFFECT_DISTORTION_EN
    DistortionUnit      distortion_unit;
    #endif
    #if CFG_AUDIO_EFFECT_PITCH_DECTOR_EN
    PitchDetectorUnit   pitch_detector_unit;
    #endif
	//gain control
    GainControlUnit		aux_gain_control_unit;
    GainControlUnit		mic_bypass_gain_control_unit;
    GainControlUnit		mic_echo_control_unit;
    GainControlUnit		mic_reverb_gain_control_unit;
    GainControlUnit		mic_out_gain_control_unit;
    GainControlUnit		rec_bypass_gain_control_unit;
	GainControlUnit		rec_effect_gain_control_unit;
    GainControlUnit		rec_aux_gain_control_unit;
	GainControlUnit		rec_remind_gain_control_unit;
    GainControlUnit		rec_out_gain_control_unit;
    GainControlUnit		remind_key_gain_control_unit;
    GainControlUnit		remind_effect_gain_control_unit;
	GainControlUnit		i2s0_gain_control_unit;
	GainControlUnit		i2s1_gain_control_unit;
	GainControlUnit		spdif_gain_control_unit;
	GainControlUnit		usb_gain_control_unit;
	GainControlUnit		Fade_gain_control_unit;
	GainControlUnit		rec_usb_out_gain_control_unit;
	GainControlUnit		user_mic_out_gain_control_unit;
	GainControlUnit		user_rec_out_gain_control_unit;
	GainControlUnit		user_guitar_gain_control_unit;
	GainControlUnit		user_rec_bypass_gain_control_unit;
	GainControlUnit		user_rec_effect_gain_control_unit;
	GainControlUnit		user_rec_mic_gain_control_unit;
	GainControlUnit		user_rec_music_gain_control_unit;
	
    #if CFG_AUDIO_EFFECT_COMPANDER_EN
	CompanderUnit       mic_compander_unit;
    #endif
#if CFG_AUDIO_EFFECT_BEAT_TRACKER_EN
	BeatTrackerUnit     beat_tracker_unit;
#endif
    //system define
    #if CFG_SHUNNING_EN
	uint32_t            aux_out_dyn_gain;
	uint32_t            remind_out_dyn_gain;
    #endif
	uint8_t             EarReturn;        //////耳返功能标志
	uint8_t             UsbRevTimerout;
	uint8_t             RemaindTimerout;
	uint8_t             I2s0Timerout;
	uint8_t             I2s1Timerout;
	uint8_t             SpdifTimerout;
	uint8_t             remind_type;

    volatile uint32_t   mic_channel;
	volatile uint32_t	line_channel;
    volatile uint32_t   mic_hw_channel;
	volatile uint32_t	line_hw_channel;	
	volatile uint32_t	line2_adc_l_channel;
	volatile uint32_t	line2_adc_r_channel;
	volatile uint32_t   pga0_att;///audio_adc.h   INPUT_NONE,   INPUT_MIC1,      INPUT_LINEIN1_LEFT,
	volatile uint32_t   pga1_att;///audio_adc.h   INPUT_NONE,   INPUT_MIC1,     INPUT_LINEIN1_LEFT,
	uint8_t             crypto_en;//////通讯加密允许?????
	uint32_t            password;//////密码为四个字符
	#if CFG_BEEP_EN
	uint32_t            beep_en;	
	uint32_t            beepAddr;
	uint32_t            beepSize;
	#endif
    #if CFG_USB_EN
	uint32_t            UsbMicSampleRate;
	uint32_t            UsbAudioSampleRate;
	uint32_t            UsbAudioVolume;
	uint32_t            UsbAudioMute;
	uint32_t            UsbMicVolume;//MIC上传音量
	uint32_t            UsbMicToSpeakerVolume;//MIC本地监听音量，电竞耳机类应用中使用；
	uint32_t            UsbMicMute;
	uint32_t            UsbMicToSpeakerMute;//MIC本地监听MUTE，电竞耳机类应用中使用；
	uint16_t            usb_timecounter;
	bool                usb_online;////是否连接上PC，1=连上PC，0=无连接
	uint8_t             usb_uploading;////为 0 无动作，其它值MIC数据正在上传
	uint8_t             usb_downloading;///为 0 无动作，其它值音频数据正在下传数据到DAC
	uint8_t             usb_audio_upload_flag;//usb下传音频是否再上传使能标志	
	uint8_t             usb_android;
	uint8_t             UsbFirstData;
	uint8_t             usb_in_sample_adjust;
	uint8_t             usb_out_sample_adjust;
	uint32_t            usb_link_flag;
	#endif	

	uint32_t            init_param;////
	uint8_t             debug_effect;/////调试参数保存到SPI FLASH中去
    uint8_t             music_ana_channel;
    uint8_t             init_one_digital;////此标志用于AD，DA，PGA，I2S，上电首次初始化，进行模式切换时消除杂音，及其它应用
    uint8_t             fade_ctl;
	
    //--user define-----------------------//
    uint8_t             EffectMode;
    uint8_t             EffectModeBak;
    int16_t 			BassGain;
    int16_t 			TrebGain;
	int16_t				MidGain;
	uint8_t 			BassTrebEqFlag;
	int16_t 			BassGainBak;
    int16_t 			TrebGainBak;
	uint8_t  			ReverbRoom;
	uint8_t  			ReverbRoomBak;	
	uint8_t				EchoStep;
	uint8_t				recgain;
	uint8_t				guitargain;
	int16_t				BassStep;
	int16_t				TrebStep;
    //-------------------------------------------//
    uint8_t             mic_vol;
    uint8_t             mic_vol_bak;
	
	uint8_t             mic_echo_delay;
	uint8_t             mic_echo_delay_bak;
	
	uint8_t             aux_gain;
	uint8_t             aux_gain_bak;
	
	uint8_t             rec_gain;
	uint8_t             rec_gain_bak;

	uint8_t             ShunningMode;
	uint8_t             MicOnlin;
	uint8_t             Mic2Onlin;
	uint8_t             Mic3Onlin;	
	uint8_t             MicSegment;
	uint8_t             EarPhoneOnlin;
	uint8_t             LineInOnlin;
    uint32_t			max_dac0_dig_l_vol;
    uint32_t            max_dac0_dig_r_vol;
    uint32_t            max_dac1_dig_vol;
    int32_t			    max_reverb_pro_wet;
    int32_t             max_reverb_pro_erwet;	
//------音效参数的最大值 来自调音参数数据-------------------------------//	
    uint32_t            max_chorus_wet;
    uint32_t            max_plate_reverb_roomsize;
    uint32_t            max_plate_reverb_wetdrymix;
	uint32_t            max_echo_delay;
	uint32_t            max_pingpang_delay;
	uint32_t            max_echo_depth;
	uint32_t 		    max_reverb_wet_scale;
	uint32_t 		    max_reverb_roomsize;
	uint8_t             vb71;
//----------------------------------//
	uint8_t             play_sound_f;///////消除播放提示音有杂音
    #if !CFG_INT_MODE_EN
    uint8_t 			CodeKey;
    #endif
    uint8_t  			AutoTuneStep;	
	uint8_t             mute_on;
	#if CFG_HDMI_IN_EN
	uint8_t             hdmi_sleep_flag;
	#endif
	uint8_t             music_vol;
	uint8_t             music_channel;
	#if CFG_EQ_MODE_SET_EN
	int8_t 			    EqMode;
	#endif
	#if CFG_HW_PWM_EN
	PWM_StructInit      hw_pwm_param;
	#endif
	
	uint8_t				uart_switch_flag;   
	uint8_t				Mic_Link_Flag;
	uint8_t				ADC_LEVEL_CHANGE_Flag;
	uint8_t 			ADC_LEVEL_INIT_Flag;

}ControlVariablesContext;


EQFilterParams eq1_filter_buf[10];
EQFilterParams eq2_filter_buf[10];
EQFilterParams eq3_filter_buf[10];
EQFilterParams eq4_filter_buf[10];
EQFilterParams eq5_filter_buf[10];
EQFilterParams eq6_filter_buf[10];
EQFilterParams eq7_filter_buf[10];
#if  CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN
EQFilterParams eq_drc_1_filter_buf[10];
EQFilterParams eq_drc_2_filter_buf[10];
extern EQ_DRCUnit *eq_drc_unit[2];
#endif

extern uint32_t StartWriteCmd;
extern uint32_t DynamicStartAddr;
extern ControlVariablesContext gCtrlVars;

extern const uint8_t ReverbRoomTab[16];
const uint8_t PlateReverbRoomTab[16];
extern const int16_t DigVolTab_16[16];
extern const int16_t DigVolTab_32[];
extern const int16_t Rec_Music_DigVolTab_32[];
extern const int16_t Rec_Mic_DigVolTab_32[];
extern const int16_t DigVolTab_64[];
extern const uint16_t DigVolTab_256[];
extern const int32_t DRC_DEFAULT_TABLE[][3];
extern const int32_t EQ_DEFAULT_TABLE[][7];
extern const int32_t EXPANDER_DEFAULT_TABLE[][2];
extern const int32_t GAIN_CONTROL_TABLE[][16];
extern const uint8_t AutoTuneKeyTbl[];
extern const uint8_t AutoTuneSnapTbl[];
extern const int16_t DeltafTable[];
extern EQUnit *eq_unit_aggregate[7];
extern DRCUnit *drc_unit_aggregate[3];
extern ExpanderUnit *expander_unit_aggregate[2];
extern EQFilterParams *eq_param_aggregate[7];
extern GainControlUnit *gain_unit_aggregate[16];
extern const int16_t BassTrebGainTable[];
#if !CFG_DEBUG_EFFECT_EN
const extern uint8_t *Audio_mode_buff;
#else
extern uint8_t Audio_mode_buff[4096];
#endif
extern const int16_t EchoDlyTab_16[16];

//---------调音参数数组，由调音工具导出---------//	 
extern const unsigned char HunXiang[1972];
extern const unsigned char HunXiang2[1972];
extern const unsigned char MoYin[1946];
extern const unsigned char BaoYin[1946];
extern const unsigned char DianYin[1946];
extern const unsigned char HanMai[1946];
extern const unsigned char NanBianNv[1972];
extern const unsigned char NvBianNan[1972];
extern const unsigned char WaWaYin[1946];
#if CFG_NOISE_REDUCTION_MODE_EN
extern const unsigned char UsbMicNS[459];
#endif
extern const AUDIO_EFF_PARAMAS EFFECT_TAB[];
extern const uint16_t  beep_44k[32/2];
#if CFG_NOISE_REDUCTION_MODE_EN
#define AUDIO_EFF_PARAMAS_SIZE    sizeof(UsbMicNS)
#else
#define AUDIO_EFF_PARAMAS_SIZE    sizeof(HunXiang)  
#endif
void AudioEffectStereoWidenerInit(StereoWindenUnit *unit, uint32_t sample_rate);
void AudioEffectStereoWidenerApply(StereoWindenUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectPinPongApply(PingPongUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectPingPongInit(PingPongUnit *unit, uint32_t sample_rate);
void AudioEffectAutoWahInit(AutoWahUnit *unit, uint32_t sample_rate);
void AudioEffectAutoWahApply(AutoWahUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectFlangerInit(FlangerUnit *unit,  uint32_t sample_rate);
void AudioEffectFlangerApply(FlangerUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectOverdriveInit(OverdriveUnit *unit,  uint32_t sample_rate);
void AudioEffectOverdriveApply(OverdriveUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectDistortionDS1Apply(DistortionDS1Unit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectDistortionDS1Configer(DistortionDS1Unit *unit);
void AudioEffectDistortionDS1Init(DistortionDS1Unit *unit,  int32_t sample_rate);
void AudioEffectDistortionExpInit(DistortionUnit *unit,  uint32_t sample_rate);
void AudioEffectDistortionExpApply(DistortionUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectPitchDetectorInit(PitchDetectorUnit *unit,  uint32_t sample_rate);
void AudioEffectPitchDetectorApply(PitchDetectorUnit *unit, int16_t *pcm_in,uint32_t n);
void AudioEffectPitchDetectorParameterInit(void);

void AudioEffectEqDrcInit(EQ_DRCUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectEqDrcFilterConfig(EQ_DRCUnit *unit, uint32_t sample_rate);
void AudioEffectEqDrcFilterConfigForEq(EQ_DRCUnit *unit, uint32_t sample_rate);
void AudioEffectEqDrcApply(EQ_DRCUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectBlueNSInit(BlueNsUnit *unit,uint16_t block_size);
void AudioEffectBlueNSApply(BlueNsUnit *unit, int16_t *pcm_in, int16_t *pcm_out);


void AudioEffectFaderInit(FaderUnit *unit,uint8_t channel, uint32_t fade_samples);
void AudioEffectFaderDenit(FaderUnit *unit);
void AudioEffectFaderInApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectFaderOutApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectFaderInApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectFaderOutApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);

void AudioEffectCompanderInit(CompanderUnit *unit,uint8_t channel, uint32_t sample_rate);
void AudioEffectCompanderApply24(CompanderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectCompanderApply(CompanderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectLowLevelCompressorInit(LowLevelCompressorUnit *unit,uint8_t channel, uint32_t sample_rate);
void AudioEffectLowLevelCompressorApply(LowLevelCompressorUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectLowLevelCompressorApply24(LowLevelCompressorUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);


void CtrlVarsInit(void);
void AudioAna_ChannelSet(void);
void DefaultParamgsInit(void);
void AudioMusic_ChannelSet(uint8_t MusicChannelSel);
void GlobalSampeRateSet(void);
void CpuVerification(void);
int32_t Get_Resampler_Polyphase(uint32_t SourceSampleRate,uint32_t TargetSampleRate);
void UsbOutSampleRateAdjust(void);
#if CFG_BEEP_EN
void Beep(uint8_t *Buf, uint16_t Len);
#endif

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__CTRLVARS_H__
