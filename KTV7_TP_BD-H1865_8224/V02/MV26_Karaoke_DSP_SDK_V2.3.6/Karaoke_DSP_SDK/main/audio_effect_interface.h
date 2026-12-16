/*******************************************************
 *         MVSilicon Audio Effects declaration
 *
 *                All Right Reserved
 *******************************************************/

#ifndef __AUDIO_EFFECT_INTERFACE__
#define __AUDIO_EFFECT_INTERFACE__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

/***********     Audio effects  function  declaration **************/
void AudioEffectNs2MicInit(ns2micUnit *unit);
void AudioEffectPcmDelayInit(PcmDelayUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectExciterInit(ExciterUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectExpanderInit(ExpanderUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectFreqShifterInit(FreqShifterUnit *unit);
void AudioEffectHowlingSuppressorInit(HowlingDectorUnit *unit);
void AudioEffectPitchShifterInit(PitchShifterUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectPitchShifterProInit(PitchShifterProUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectAutoTuneInit(AutoTuneUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVoiceChangerInit(VoiceChangerUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVoiceChangerProInit(VoiceChangerProUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectEchoInit(EchoUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectReverbInit(ReverbUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectPlateReverbInit(PlateReverbUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectReverbProInit(ReverbProUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectDRCInit(DRCUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectEQInit(EQUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectSilenceDectorInit(SilenceDetectorUnit *unit,uint8_t channel, uint32_t sample_rate);
void AudioEffectAutoWahInit(AutoWahUnit *unit, uint32_t sample_rate);

void AudioEffectExpanderConfig(ExpanderUnit *unit);
void AudioEffectPitchShifterConfig(PitchShifterUnit *unit);
void AudioEffectPitchShifterProConfig(PitchShifterProUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectReverbConfig(ReverbUnit *unit);
void AudioEffectPlateReverbConfig(PlateReverbUnit *unit);
void AudioEffectReverProbConfig(ReverbProUnit *unit,uint32_t sample_rate);
void AudioEffectEQPregainConfig(EQUnit *unit);
void AudioEffectEQFilterConfig(EQUnit *unit, uint32_t sample_rate);
void AudioEffectVocalCutInit(VocalCutUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVocalRemoveInit(VocalRemoveUnit *unit,  uint8_t channel, uint32_t sample_rate);
void AudioEffectChorusInit(ChorusUnit *unit,  uint8_t channel, uint32_t sample_rate);
void AudioEffectThreeDInit(ThreeDUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVBInit(VBUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVBSurroundInit(VBSurrounddUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectVBClassicInit(VBClassicUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectStereoWidenerInit(StereoWindenUnit *unit, uint32_t sample_rate);

void AudioEffectPhaseApply(PhaseControlUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n,  uint8_t channel);
void AudioEffectPcmDelayApply(PcmDelayUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectExciterApply(ExciterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectExciterApply24(ExciterUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectExpanderApply(ExpanderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectFreqShifterApply(FreqShifterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectHowlingSuppressorApply(HowlingDectorUnit *unit, int16_t *pcm_in, int16_t *pcm_out, int32_t n);
void AudioEffectPregainApply(GainControlUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n, uint8_t channel);
void AudioEffectPitchShifterApply(PitchShifterUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n, uint8_t channel);
void AudioEffectPitchShifterProApply(PitchShifterProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectAutoTuneApply(AutoTuneUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVoiceChangerApply(VoiceChangerUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVoiceChangerProApply(VoiceChangerProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectReverbApply(ReverbUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectPlateReverbApply(PlateReverbUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectReverbProApply(ReverbProUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectEchoApply(EchoUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectDRCApply(DRCUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectDRCApply24(DRCUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectEQApply(EQUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n, uint8_t channel);
void AudioEffectEQApply24(EQUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n, uint8_t channel);
void AudioEffectSilenceDectorApply(SilenceDetectorUnit *unit, int16_t *pcm_in, int32_t n);
void AudioEffectVocalCutApply(VocalCutUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVocalRemoveApply(VocalRemoveUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectChorusApply(ChorusUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectPinPongApply(PingPongUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectThreeDApply(ThreeDUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectThreeDApply24(ThreeDUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectVBApply(VBUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVBApply24(VBUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectVBSurroundApply(VBSurrounddUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVBClassicApply(VBClassicUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectVBClassicApply24(VBClassicUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectAutoWahApply(AutoWahUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectStereoWidenerApply(StereoWindenUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectStereoWidenerApply24(StereoWindenUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectNS2MicAECApply(ns2micUnit *unit, int16_t *mic_in, int16_t *ref_in, int16_t *pcm_out, uint32_t n);
void AudioEffectNS2MicNSApply(ns2micUnit *unit, int16_t *mic_in, int16_t *pcm_out, uint32_t n);

void AudioEffectHowlingSuppressorFineInit(HowlingDectorFineUnit *unit,uint32_t sample_rate);
void AudioEffectHowlingSuppressorFineApply(HowlingDectorFineUnit *unit, int16_t *pcm_in, int16_t *pcm_out, int32_t n);

void AudioEffectFlangerInit(FlangerUnit *unit,  uint32_t sample_rate);
void AudioEffectFlangerApply(FlangerUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectOverdriveInit(OverdriveUnit *unit,  uint32_t sample_rate);
void AudioEffectOverdriveApply(OverdriveUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectDistortionExpInit(DistortionUnit *unit,  uint32_t sample_rate);
void AudioEffectDistortionExpApply(DistortionUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);

void AudioEffectPitchDetecorInit(PitchDetectorUnit *unit,  uint32_t sample_rate);
void AudioEffectPitchDetecorApply(PitchDetectorUnit *unit, int16_t *pcm_in,uint32_t n);
void AudioEffectPitchDetecorParameterInit(void);

void AudioEffectEqDrcInit(EQ_DRCUnit *unit, uint8_t channel, uint32_t sample_rate);
void AudioEffectEqDrcFilterConfig(EQ_DRCUnit *unit, uint32_t sample_rate);
void AudioEffectEqDrcFilterConfigForEq(EQ_DRCUnit *unit, uint32_t sample_rate);
void AudioEffectEqDrcApply(EQ_DRCUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectEqDrcApply24(EQ_DRCUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectBlueNSInit(BlueNsUnit *unit,uint16_t block_size);
void AudioEffectBlueNSApply(BlueNsUnit *unit, int16_t *pcm_in, int16_t *pcm_out);
void AudioEffectFaderInit(FaderUnit *unit,uint8_t channel, uint32_t fade_samples);
void AudioEffectFaderDenit(FaderUnit *unit);
void AudioEffectFaderInApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectFaderOutApply(FaderUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void AudioEffectFaderInApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectFaderOutApply24(FaderUnit *unit, int32_t *pcm_in, int32_t *pcm_out, uint32_t n);
void AudioEffectsInit(void);
void AudioEffectsDeInit(void);

void AudioEffectBeatTrackerInit(BeatTrackerUnit *unit, int32_t channel, int32_t sample_rate);
void AudioEffectBeatTrackerApply(BeatTrackerUnit *unit, int16_t *pcm_in);
void AudioEffectBeatTrackerGetBPM(BeatTrackerUnit *unit);

void AudioEffectFreqShifterFineInit(FreqShifterFineUnit *unit, int32_t sample_rate);
void AudioEffectFreqShifterFineApply(FreqShifterFineUnit *unit, int16_t *pcm_in, int16_t *pcm_out, uint32_t n);
void BassTrebAjust(void);
void AudioEffectsAllDisable(void);

void AudioEffectOverdrivePolyInit(OverdrivePolyUnit *unit,  uint32_t sample_rate);

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__AUDIO_EFFECT_INTERFACE__
