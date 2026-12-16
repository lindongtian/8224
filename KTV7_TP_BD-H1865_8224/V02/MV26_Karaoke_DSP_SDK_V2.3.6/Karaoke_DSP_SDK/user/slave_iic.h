/******************************************************************************
 * @file    slave_iic.h 
 * @author  chf
 * @version V1.3.0
 * @date    19-02-2016	
 * @brief   iicslave function implement 
 */
 
#ifndef __IIC_INTERFACE_H__
#define __IIC_INTERFACE_H__

#if 1
void IICDeviceInit(void);
#else
/**
 * @brief  iic slave device init
 * @param  NONE
 * @return NONE
 */
void IICDeviceInit(uint8_t GpioPort, uint32_t Scl, uint32_t Sda);


/**
 * @brief  iic slave device bus data proess
 * @param  NONE
 * @return NONE
 */
void IICDeviceRequestProcess(void);


/**
 * @brief  Judge the queue is full or not
 * @param  NONE
 * @return TRUE-empty FALSE-not empty
 */
uint8_t IICMsgQueueIsEmpty(void);


/**
 * @brief  Get register index from queue buffer
 * @param  Index  register index
 * @param  Value  register value
 * @return Index and Value
 */
void IICMsgQueueDataGet(uint8_t* Index, uint8_t* Value);


/**
 * @brief  Set register to queue buffer by index 
 * @param  Index
 *         Value 
 * @return TRUE: succuss, FALSE: fail
 */
bool IICMsgQueueDataSet(uint8_t Index, uint8_t Value);

/**
 * @brief  Get IIC Register table Value by Index
 *
 * @param  Index IIC Register table index
 * @return Index IIC Register table value by index
 */
uint16_t IICRegTabGet(uint16_t Index);

/**
 * @brief  Set IIC Register table Value by Index
 *
 * @param  Index IIC Register table index
 * @param  Value IIC Register table Value by index
 * @return NONE
 */
void IICRegTabSet(uint16_t Index, uint16_t Value);

void IICMsgQueueDataProcess(void);
#endif
#endif 

