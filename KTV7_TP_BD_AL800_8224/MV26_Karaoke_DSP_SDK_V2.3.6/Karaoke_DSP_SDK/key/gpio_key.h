/**
 *************************************************************************************
 * @file	gpio_key.h
 * @author	 
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

#ifndef __GPIO_KEY_H__
#define __GPIO_KEY_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

#include <stdint.h>
#include "key_comm.h"


void GpioKeyProcess(void);


void GpioKeyInit(void);


#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__GPIO_KEY_H__
