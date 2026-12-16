/**
 **************************************************************************************
 * @file    beamforming.h
 * @brief   beamforming
 *
 * @author  Cecilia Wang
 * @version V1.0.0
 *
 * $Created: 2019-10-11 13:32:38$
 *
 * @copyright Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#ifndef __BEAMFORMING_H__
#define __BEAMFORMING_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include "type.h"

//#define  FRAME_CHUNK_MS			  10
#define  FRAME_PER_BLOCK		  512
#define  CHANNEL_NUMBER       	  2

#define  FRAME_MAX_WINDOW_SIZE 	  1024
#define  BEAMFORMING_RELEVANT_CNT 50
#define  FRAME_MAX_DELAY	      4


/** error code for beamforming */
typedef enum _BEAMFORMING_ERROR_CODE
{
	BEAMFORMING_ERROR_SAMPLE_RATE_NOT_SUPPORTED = -256,
	BEAMFORMING_ERROR_NUM_CHANNELS_NOT_SUPPORTED,
	BEAMFORMING_ERROR_BEAMFORMING_CONTEXT_NULL,

	// No Error
	BEAMFORMING_ERROR_OK = 0,					/**< no error              */

} BEAMFORMING_ERROR_CODE;

/** Beamforming Context */
typedef struct _BeamformingContext
{
	int32_t num_channels;
	int32_t sample_rate;
	int32_t frame_size;
	int32_t window_size;
	int32_t high_quality;
	int16_t pcm_in[CHANNEL_NUMBER][FRAME_MAX_WINDOW_SIZE];
	int32_t pcm_tmp[CHANNEL_NUMBER][FRAME_MAX_WINDOW_SIZE];
	int32_t pcm_frame[CHANNEL_NUMBER][256*4];
	int32_t pcm_frame_b[CHANNEL_NUMBER][256*4];
	int32_t window_sample[FRAME_MAX_WINDOW_SIZE];
	int32_t ave_relevant_buf[BEAMFORMING_RELEVANT_CNT];
	int32_t ave_relevant_sort[BEAMFORMING_RELEVANT_CNT];
	int32_t relevant_weight;
	int32_t delay_b[CHANNEL_NUMBER];


} BeamformingContext;

/**
 * @brief Initialize the beamforming module.
 * @param ct Pointer to an BeamformingContext object.
 * @param num_channels Number of channels, range from 2 to CHANNEL_NUMBER.
 * @param sample_rate Sample rate. 8khz and 16khz are the only sample rate that is currently designed for.
 * @return error code. BEAMFORMING_ERROR_OK means successful, other codes indicate error.
 */
int32_t beamforming_init(BeamformingContext *ct, int32_t num_channels, int32_t sample_rate);


/**
 * @brief Apply the beamforming.
 * @param ct Pointer to an BeamformingContext object.
 * @param pcm_in Address of the PCM input.
 * @param pcm_out Address of the PCM output.
 * @return error code. BEAMFORMING_ERROR_OK means successful, other codes indicate error.
 * @note The length of PCM samples = FRAME_PER_BLOCK.
 */
int32_t beamforming_apply(BeamformingContext *ct, int16_t pcm_in[][CHANNEL_NUMBER], int16_t *pcm_out);


#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__BEAMFORMING_H__

/**
 * @}
 * @}
 */
