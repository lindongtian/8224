/**
 *************************************************************************************
 * @file	howling_detector_fft.h
 * @brief	Howling detector based on FFT for 44.1kHz mono signals
 *
 * @author	Zhao Ying (Alfred)
 * @version	V1.7.2
 *
 * &copy; Shanghai Mountain View Silicon Co.,Ltd. All rights reserved.
 *
 *************************************************************************************
 */

#ifndef _HOWLING_DETECTOR_FFT_H
#define _HOWLING_DETECTOR_FFT_H

#include <stdint.h>

//#define BLK_LEN 128	// 128 for 16kHz sample rate
//#define BLK_BITS 7	// 2^7 = 128
#define BLK_LEN 512	// 512 for 44.1kHz sample rate
#define BLK_BITS 9	// 2^9 = 512
#define PAST_FRAMES 5

typedef struct _HowlingContext
{	
	int32_t ibuf;
	int32_t suppression_bits;
	int32_t suppression_mode;
	int32_t howling_detected;		
	int32_t pcm_win[BLK_LEN];
	int16_t pcm_buf[BLK_LEN*2];
	int32_t x[BLK_LEN*2];
	int64_t x_abs[BLK_LEN];
	uint8_t peaks[BLK_LEN];
	int32_t howling_candidates[PAST_FRAMES*3];
	int32_t fc[3];	
	int32_t d[3][4];
	int32_t dp[3][4];
} HowlingContext;



#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * @brief Initialize howling detector module
 * @param ct Pointer to a HowlingContext object. 
 * @param suppression_mode Suppression mode. 0: No suppression, 1: Precise suppression, 2: Massive suppression
 * @return error code. 0 always, i.e. always successful.
 */
int32_t howling_detector_init(HowlingContext *ct, int32_t suppression_mode);

/**
 * @brief Apply howling detection to a frame of PCM data.
 * @param vb Pointer to a HowlingContext object.
 * @param pcm_in Address of the PCM input. The PCM layout must be the same as in Microsoft WAVE format for both mono and stereo cases.
 * @param pcm_out Address of the PCM output. The PCM layout must be the same as in Microsoft WAVE format for both mono and stereo cases.
 *        pcm_out can be the same as pcm_in. In this case, the PCM is changed in-place. 
 * @return none.
 * @note Input signals should be always 44.1kHz mono PCM values. Number of PCM samples in the frame must be equal to BLK_LEN.
 */
void howling_detector_apply(HowlingContext *ct, int16_t *pcm_in, int16_t *pcm_out);


#ifdef __cplusplus
}
#endif // __cplusplus

#endif // _HOWLING_DETECTOR_FFT_H

