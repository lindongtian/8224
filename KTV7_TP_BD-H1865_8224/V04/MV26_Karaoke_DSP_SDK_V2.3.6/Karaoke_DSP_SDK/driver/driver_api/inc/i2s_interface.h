/**
 **************************************************************************************
 * @file    adc_interface.h
 * @brief   audio adc interface
 *
 * @author  Cecilia Wang
 * @version V1.0.0
 *
 * $Created: 2017-11-23 14:01:05$
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */
#ifndef		__AudioI2S_INTERFACE_H__
#define		__AudioI2S_INTERFACE_H__

extern int16_t i2s_get_buff[];

void AudioI2S_RXInit(I2S_MODULE I2SModuleIdx, uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize);
void AudioI2S_TXInit(I2S_MODULE I2SModuleIdx, uint32_t SampleRate, void *PcmFifo, uint16_t PcmFifoSize);
uint16_t AudioI2S_GetSpaceLen(I2S_MODULE I2SModuleIdx);
uint16_t AudioI2S_GetDataInMainLoop(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen);
void  AudioI2S_DataSet(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t Len);
uint16_t AudioI2S_GetDataLen(I2S_MODULE I2SModuleIdx);
uint16_t AudioI2S_GetData(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t MaxLen);

void I2S0_MasterMode(void);
void I2S0_SlaveMode(void);

void I2S1_MasterMode(void);
void I2S1_SlaveMode(void);

void I2sInSampleRateCheckBySW(void);

void I2S0_SraOutData(void);
void I2S0_SraInData(I2S_MODULE I2SModuleIdx, void* Buf, uint16_t Len);
void I2S0_OutSraInit(void);
#endif
