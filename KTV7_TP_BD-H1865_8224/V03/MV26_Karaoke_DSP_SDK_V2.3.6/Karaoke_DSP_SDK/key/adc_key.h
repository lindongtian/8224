/**
 *************************************************************************************
 * @file	adc_key.h
 * @author	 
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 for adc key
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#ifndef __ADC_KEY_H__
#define __ADC_KEY_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include <stdint.h>
#include "key_comm.h"

uint16_t AdcKeyGetIndexForWakeUp(void);

void AdcKeyScan(void);

void AdcKeyProcess(void);

void AdcKeyInit(void);

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__ADC_KEY_H__
