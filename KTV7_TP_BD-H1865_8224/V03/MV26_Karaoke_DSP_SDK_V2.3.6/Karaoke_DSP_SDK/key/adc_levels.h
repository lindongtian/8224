/**
 *************************************************************************************
 * @file	adc_levels.h
 * @author	
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 for  Sliding rheostat
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#ifndef __ADC_LEVELS_H__
#define __ADC_LEVELS_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include <stdint.h>


#define ADCLevelsTimer  10

typedef struct _ADCLevelsMsg
{
    uint16_t index;
    uint16_t value;
    
} ADCLevelsMsg;

void ADCLevelsKeyInit(void);

void ADCLevelsScan(void);

void AdcLevelKeyProcess(void);


#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__POTENTIOMETER_KEY_H__
