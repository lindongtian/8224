/**
 *************************************************************************************
 * @file	key_comm.h
 * @author	llh
 * @version	v1.0.0
 * @date    2018/02/27
 * @brief	 key General process
 * @ maintainer: 
 * Copyright (C) Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 *************************************************************************************
 */

 
#ifndef __KEY_COMM_H__
#define __KEY_COMM_H__

#include "timeout.h"

#define  NO_MSG                 0xffff

#define  KEY_SCAN_TIME		    (4)
#define  KEY_SHORT_PRESS_TIME	(10)
#define  KEY_LONG_PRESS_TIME	(200)
#define  KEY_HOLD_TIME			(60)

#define  MSG_POOL_LEN            16
#define  MSG_POOL_PRG_LEN        4


enum
{
  ADK1_ID   = 1,
  ADK2_ID,
  IOKEY_ID,
  UARTKEY_ID,
  IRKEY_ID,
  UNKNOW_KEY_ID,
};

typedef enum _KEY_SCAN_STATE_
{
    KEY_SCAN_STATE_IDLE            =0,
    KEY_SCAN_STATE_SHORT_PRESS     ,
    KEY_SCAN_STATE_LONG_PRESS      ,
    KEY_SCAN_STATE_LONG_PRESS_HOLD ,
}KEY_SCAN_STATE;

typedef enum _KEY_STATUS_
{
    KEY_UNKOWN_TYPE      = 0x00,
    KEY_PRESSED          = 0x01,
    KEY_SHORT_RELEASED   = 0x02,
    KEY_LONG_PRESSED     = 0x03,
    KEY_LONG_PRESS_HOLD  = 0x04,
    KEY_LONG_RELEASED    = 0x05,
}MSG_STATUS_TYPE;

typedef struct _KeyMsg_
{
    uint16_t index;
    uint16_t type;
}KeyMsg;

typedef struct _KeyMsg_1_
{
    uint16_t key_pre_value;
	uint16_t key_value;
	uint16_t key_pre_type;
    uint16_t key_type;
    uint16_t key_type_bakup;
	uint16_t key_state;
	uint16_t key_scan_state;
	uint16_t key_scan_counter;
	uint16_t key_dbclick_en;
	uint16_t key_dbclick_counter;
	uint16_t key_dbclick_timeout;
	uint32_t key_dbclick_msg;
	uint32_t key_click_msg;
}KEYBOARD_MSG;

void GetMessage(uint32_t *msg,uint8_t *prg,uint32_t timeout);
void SendMessage(uint32_t *msg,uint8_t *prg);
void FlushMessage(void);
void TranslateMessage(KEYBOARD_MSG *Msg);
void  KeyJitter(KEYBOARD_MSG *Msg);

#endif//__KEY_COMM_H__
