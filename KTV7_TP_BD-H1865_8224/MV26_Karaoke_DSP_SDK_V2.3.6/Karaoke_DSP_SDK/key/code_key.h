/**
 **************************************************************************************
 * @file    code_key.h
 * @brief   Code Key API
 * 
 * @author  Aissen Li
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#ifndef __CODE_KEY_H__
#define __CODE_KEY_H__

#include <stdint.h>

typedef enum _CodeKeyType
{
    CODE_KEY_NONE = 0,
    CODE_KEY_FORWARD,
    CODE_KEY_BACKWARD,
}CodeKeyType;

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus

// Initialize coding key scan (GPIO) operation.
// Config interrupt at negative edge of signal-A
void CodeKeyInit(void);
void CodingKeyCheckInTimer(void);

// Key process, image key value to key event.
int32_t CodeKeyScan(void);

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__CODE_KEY_H__
