/**
 **************************************************************************************
 * @file    IR_NEC_Key.h
 * @brief   nec decoder
 *
 * @author  Cecilia Wang
 * @version V1.0.0
 *
 * $Created: 2015-08-25 13:25:30$
 *
 * @copyright Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#ifndef __IR_NEC_KEY_H__
#define __IR_NEC_KEY_H__

#include "user_config.h"
#include "timer.h"
#include "pwc.h"

#ifdef __cplusplus
extern "C" {
#endif//__cplusplus

#if (IR_PIN== IR_A23)
#define IR_KEY_PORT TIMER3_PWC_A23_A27_B0_B2
#define IR_KEY_PIN  0
#elif (IR_PIN== IR_A27)
#define IR_KEY_PORT TIMER3_PWC_A23_A27_B0_B2
#define IR_KEY_PIN  1
#elif (IR_PIN== IR_B0)
#define IR_KEY_PORT TIMER3_PWC_A23_A27_B0_B2
#define IR_KEY_PIN  2
#elif (IR_PIN== IR_B2)
#define IR_KEY_PORT TIMER3_PWC_A23_A27_B0_B2
#define IR_KEY_PIN  3

#elif (IR_PIN== IR_A24)
#define IR_KEY_PORT TIMER4_PWC_A24_A28_B1_B3
#define IR_KEY_PIN  0
#elif (IR_PIN== IR_A28)
#define IR_KEY_PORT TIMER4_PWC_A24_A28_B1_B3
#define IR_KEY_PIN  1
#elif (IR_PIN== IR_B1)
#define IR_KEY_PORT TIMER4_PWC_A24_A28_B1_B3
#define IR_KEY_PIN  2
#elif (IR_PIN== IR_B3)
#define IR_KEY_PORT TIMER4_PWC_A24_A28_B1_B3
#define IR_KEY_PIN  3
#else
#error "IR KEY Seting Error!!!!!!!!!!!"
#endif///end of	#if (IR_PIN==xx)


#if	(IR_KEY_PORT == TIMER3_PWC_A23_A27_B0_B2)
#define	TIMER3_PWC_DATA_ADDR			(0x4002F034)	
#define IR_NEC_TIMER_INDEX          	TIMER3
#define IR_NEC_PWC_DATA_ADDR        	TIMER3_PWC_DATA_ADDR
#define IR_NEC_DMA_PERIPHERAL_ID    	PERIPHERAL_ID_TIMER3
#else
#define	TIMER4_PWC_DATA_ADDR			(0x4002F834)
#define IR_NEC_TIMER_INDEX          	TIMER4
#define IR_NEC_PWC_DATA_ADDR        	TIMER4_PWC_DATA_ADDR
#define IR_NEC_DMA_PERIPHERAL_ID    	PERIPHERAL_ID_TIMER4
#endif
/**
 * @brief      NEC协议的红外按键初始化
 * @param[in]  无
 * @return     无
 */
void IRNecKeyInit(void);

void IRNecKeyReset(void);

/**
 * @brief      获取NEC协议的红外按键的索引号
 * @param[in]  无
 * @return     0xff -- 无正确红外命令索引号
 *             其他 -- 红外命令索引号
 */
uint32_t GetIRNecKeyIndex(void);


#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__IR_NEC_KEY_H__

/**
 * @}
 * @}
 */
