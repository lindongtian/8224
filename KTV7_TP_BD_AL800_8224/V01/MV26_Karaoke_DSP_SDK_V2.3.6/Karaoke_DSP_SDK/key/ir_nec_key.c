/**
 **************************************************************************************
 * @file    ir_nec_key.c
 * @brief   nec key
 *
 * @author  Cecilia Wang
 * @version V1.1.0
 *
 * $Created: 2015-08-25 16:24:11$
 *
 * @Copyright (C) 2015, Shanghai Mountain View Silicon Co.,Ltd. All rights reserved.
 **************************************************************************************
 */
#include <string.h>
#include "gpio.h"
#include "type.h"
#include "delay.h"
#include "debug.h" 
#include "ir_nec_key.h" 
#include "pwc.h"
#include "dma.h"
#include "clk.h"
#include "key_process.h"
#include "user_config.h"
#include "ctrlvars.h"

#if CFG_IR_KEY_EN
extern uint16_t IR_TimeoutCounter;
#define IR_RECBUF_SIZE	 100
uint16_t  IRNecDmaRcvBuf[IR_RECBUF_SIZE];
uint8_t  IRNecRcvBuf[IR_RECBUF_SIZE];
uint32_t IRNecRcvCnt = 0;
uint32_t IRNecLastVal = 0;

//初始化配置
void IRNecKeyInit(void)
{
	uint32_t TimerCnt;
    PWC_StructInit PWCParam;
    DMA_CONFIG     DMAParam;
    
    //pwc 选择为RC12M，可用于DeepSleep模式下休眠唤醒
    //DeepSleep下唤醒需要1、不关闭RC时钟，2、GPIO设置为wakeup唤醒源，唤醒。

    //Clock_Timer3ClkSelect(PLL_CLK_MODE);
    #if IR_KEY_PORT == TIMER3_PWC_A23_A27_B0_B2
    Clock_Timer3ClkSelect(RC_CLK_MODE);
	#else    
	Clock_Timer4ClkSelect(RC_CLK_MODE);
	#endif
    //配置GPIO
    PWC_GpioConfig(IR_KEY_PORT, IR_KEY_PIN, PWC_IO_MODE_IN);
    
    //配置并使能DMA通道
    //DMA_SetChannelAllocTable(DMAChannelAllocMap);//在main中初始化
    DMAParam.Dir                = DMA_CHANNEL_DIR_PERI2MEM;
    DMAParam.Mode               = DMA_CIRCULAR_MODE;
    DMAParam.ThresholdLen       = 1;
    DMAParam.SrcDataWidth       = DMA_SRC_DWIDTH_HALF_WORD;
    DMAParam.DstDataWidth       = DMA_DST_DWIDTH_HALF_WORD;
    DMAParam.SrcAddrIncremental = DMA_SRC_AINCR_NO;
    DMAParam.DstAddrIncremental = DMA_DST_AINCR_DST_WIDTH; 
    DMAParam.SrcAddress         = IR_NEC_PWC_DATA_ADDR;    
    DMAParam.DstAddress         = (uint32_t)IRNecDmaRcvBuf;  
    DMAParam.BufferLen          = sizeof(IRNecDmaRcvBuf);                
    DMA_TimerConfig(IR_NEC_DMA_PERIPHERAL_ID, &DMAParam);
    
    DMA_ChannelEnable(IR_NEC_DMA_PERIPHERAL_ID);
    
    TimerCnt = (480 / 10) * Clock_RcFreqGet(1) / (120 * 1000 * 1000 / 10);
    //DBG("TimerCnt set = %d\n", TimerCnt);
    //配置并使能PWC
    PWCParam.Polarity     = PWC_POLARITY_FALLING;
    PWCParam.SingleGet    = 0;
    PWCParam.DMAReqEnable = 1;
    PWCParam.FilterTime   = 6;
	//PWCParam.TimeScale    = 480; //120M主频，最小单位4us，如果系统时钟变化则需要重新调整
    TimerCnt = (480 / 10) * Clock_RcFreqGet(1) / (120 * 1000 * 1000 / 10);
    PWCParam.TimeScale = TimerCnt;
    //DBG("TimerCnt set = %d\n", TimerCnt);

    PWC_Config(IR_NEC_TIMER_INDEX, &PWCParam);

    PWC_Enable(IR_NEC_TIMER_INDEX);
    IRNecRcvCnt = 0;
    memset(IRNecRcvBuf, 0, sizeof(IRNecRcvBuf));
	memset(IRNecDmaRcvBuf, 0, sizeof(IRNecDmaRcvBuf));
}

//清空数据buf 避免数据滞留  典型：sleep前，连续的电源键数据需清理
void IRNecKeyReset(void)
{
	PWC_Disable(IR_NEC_TIMER_INDEX);
    IRNecRcvCnt = 0;
    memset(IRNecRcvBuf, 0, sizeof(IRNecRcvBuf));
	memset(IRNecDmaRcvBuf, 0, sizeof(IRNecDmaRcvBuf));
	PWC_Enable(IR_NEC_TIMER_INDEX);
}
//解析IR数据
uint32_t GetIRNecKeyIndex(void)
{
    uint16_t *Ptr16   = (uint16_t *)IRNecRcvBuf;
    uint32_t i, Cnt   = 0;
    bool     ValFlg   = 0;
    uint8_t  ValCnt   = 0;
    uint32_t KeyVal   = 0;
    uint32_t RemainCnt = 0;
  
  	//获取捕获的脉宽数据
    if(IR_TimeoutCounter==0) IRNecLastVal = 0;

    Cnt = DMA_CircularDataLenGet(IR_NEC_DMA_PERIPHERAL_ID);
    if(Cnt > 0)
    {
        if(IRNecRcvCnt >= IR_RECBUF_SIZE)
        {
            IRNecRcvCnt = 0;
        }
        if(Cnt > IR_RECBUF_SIZE - IRNecRcvCnt)
        {   
            Cnt = IR_RECBUF_SIZE - IRNecRcvCnt;
        }
        DMA_CircularDataGet(IR_NEC_DMA_PERIPHERAL_ID, (void *)(IRNecRcvBuf + IRNecRcvCnt), Cnt);
        IRNecRcvCnt += Cnt;
    }
    //扫描数据 串行解析。
    for(i=0; i<(IRNecRcvCnt>>1); i++)
    {	//帧头有效时 解析
        if(ValFlg)
        {	//通过脉宽解析 移位获取数据
            KeyVal >>= 1;
            if((Ptr16[i] > 200) && (Ptr16[i] < 400))//逻辑0: 1.12ms
            {
                KeyVal &= ~0x80000000; 
            }
            else if((Ptr16[i] > 400) && (Ptr16[i] < 750))//逻辑1: 2.25ms
            {
                KeyVal |= 0x80000000;
            }
            else//不合规脉宽 丢弃解析数据，结束解析
            {	//残留数据，移动到buf首
                RemainCnt = IRNecRcvCnt - (i << 1);
                if(RemainCnt > 0)
                {
                    memcpy(IRNecRcvBuf, &IRNecRcvBuf[i << 1], RemainCnt);
                }
                break;
            }
			//解析数据满足32bit，备份解析数据，结束解析
            if(++ValCnt >= 32)
            {
                IRNecLastVal = KeyVal;
                
                RemainCnt = IRNecRcvCnt - (i << 1);
                if(RemainCnt > 0)
                {
                    memcpy(IRNecRcvBuf, &IRNecRcvBuf[i << 1], RemainCnt);
                }
                
                PWC_IOCTRL(IR_NEC_TIMER_INDEX, PWC_OVER_CAPTURE_STATUS_CLR, NULL);
                break;
            }
        }
        //帧头脉宽  检测
        else if((Ptr16[i] > 3000) && (Ptr16[i] < 3700))    //头码: 13.5ms,范围调宽一点，增加识别率
        {	//残留数够解析出32bit和帧尾时
            if((IRNecRcvCnt>>1) - i >= 33)
            {
                ValFlg = 1;
                ValCnt = 0;
            }
            else
            {
                RemainCnt = IRNecRcvCnt - (i<<1);
                if(RemainCnt > 0)
                {
                    memcpy(IRNecRcvBuf, &IRNecRcvBuf[(i<<1)], RemainCnt);
                }
                break;
            }
        }
		//帧尾脉宽 检测
        else if((Ptr16[i] > 2500) && (Ptr16[i] < 3100)) //重复码: 11.25ms
        {	//键值有效
            KeyVal = IRNecLastVal;
            RemainCnt = IRNecRcvCnt - ((i+1)<<1);
            if(RemainCnt > 0)
            {
                memcpy(IRNecRcvBuf, &IRNecRcvBuf[((i+1)<<1)], RemainCnt);
            }
            //查询按键是否松开，overflow，松开之后删除剩余的键值
            if(PWC_IOCTRL(IR_NEC_TIMER_INDEX, PWC_OVER_CAPTURE_STATUS_GET, NULL))
            {
                KeyVal = 0;
                Cnt = DMA_CircularDataLenGet(IR_NEC_DMA_PERIPHERAL_ID);
                if(Cnt > 0)
                {
                    DMA_CircularDataGet(IR_NEC_DMA_PERIPHERAL_ID, (void *)(IRNecRcvBuf), Cnt);
                }
                IRNecRcvCnt = 0;
                IRNecLastVal = 0;
                memset(IRNecRcvBuf, 0, sizeof(IRNecRcvBuf));

                PWC_IOCTRL(IR_NEC_TIMER_INDEX, PWC_OVER_CAPTURE_STATUS_CLR, NULL);
            }
            break;
        }
    }
	//数据全部扫描
    if(i >= (IRNecRcvCnt >> 1))
    {
        IRNecRcvCnt = 0;
        memset(IRNecRcvBuf, 0, sizeof(IRNecRcvBuf));
    }
    else//解析提前结束
    {
        IRNecRcvCnt = RemainCnt;
    }

    return KeyVal;
}

#endif