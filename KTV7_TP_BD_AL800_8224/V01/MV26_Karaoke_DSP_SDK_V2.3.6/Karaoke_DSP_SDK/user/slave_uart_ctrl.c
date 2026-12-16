/*
*****************************************************************************
*					Mountain View Silicon Tech. Inc.
*	Copyright 2007, Mountain View Silicon Tech. Inc., ShangHai, China
*					All rights reserved.
*
* Filename:			uart_event.c
* Description:		sysctrl control c file
*
*write by			richard					
******************************************************************************
*/

#include <stdint.h>
#include <string.h>
#include "type.h"
#include <nds32_intrinsic.h>
#include "gpio.h"
#include "timeout.h"
#include "debug.h"
#include "config.h"
#include "i2s.h"
#include "clk.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "audio_effect.h"
#include "audio_adc.h"
#include "dac.h"
#include "audio_effect_interface.h"
#include "misc.h"
//#include "communication.h"
#include "audio_effect_library.h"
#include "slave_uart_cmd.h"
#include "slave_uart_ctrl.h"
#include "key_process.h"
#include "version.h"




#if CFG_SLAVE_UART_EN
static uint8_t AP80XX_SlaveRespBuf[251];
uint8_t AP80XX_SuspendTick = 0;
#if CFG_UART_UPGRADE_EN
TIMER	SlaveUpgradeDelTimer;
#endif

bool SlaveCmdRespSuccessFlag = FALSE;

void AP80XX_MasterSetLedDisp(uint8_t LedStatBitMap)
{
    AP80XX_SuspendTick = 0;
    AP80XX_SlaveRespBuf[0] = LedStatBitMap;
	AP80XX_SlaveSendResp(MASTER_LED_SET, AP80XX_SlaveRespBuf, 1);
	//gSys.WaitAckFlag = 0;
}

void AP80XX_MasterSetBTSwitch(uint8_t BtOnOff)
{
    AP80XX_SuspendTick = 0;
    AP80XX_SlaveRespBuf[0] = BtOnOff;
	AP80XX_SlaveSendResp(MASTER_BT_SWITCH, AP80XX_SlaveRespBuf, 1);
	//gSys.WaitAckFlag = 0;
}

void AP80XX_SlaveUartCtrlInit(void)
{
	SlaveUartInit();
	#if CFG_UART_UPGRADE_EN
	TimeOutSet(&SlaveUpgradeDelTimer, 0);
	#endif
}

void AP80XX_SlaveSysModeProcess(uint16_t cmd)
{
	uint8_t temp = 0;
//	TIMER Timer;
	switch(cmd)
	{
		case SLAVE_NEXT_MODE:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveSendResp(SLAVE_NEXT_MODE, AP80XX_SlaveRespBuf, 1);
			break;

		case SLAVE_SELECT_MODE:
			AP80XX_SuspendTick = 0;
			break;

		case SLAVE_GET_MODE:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveSendResp(SLAVE_GET_MODE, AP80XX_SlaveRespBuf, 1);
			break;

		case SLAVE_GET_DEVICE_LINK:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveSendResp(SLAVE_GET_DEVICE_LINK, AP80XX_SlaveRespBuf, 1);
			break;
#if CFG_UART_UPGRADE_EN
        case SLAVE_MCU_START_UPGRADE:
			AP80XX_SuspendTick = 0;
			if(DualBankFlashErase())
			{
				AP80XX_SlaveRespBuf[0] = AP80XX_MCU_UPGRADE_CONTINUE;
				AP80XX_SlaveSendResp(SLAVE_MCU_START_UPGRADE, AP80XX_SlaveRespBuf, 1);
				APP_DBG("flash erase ok,ready for upgrade!\n");
				
			}
			else
			{
				AP80XX_SlaveRespBuf[0] = AP80XX_MCU_UPGRADE_FAIL;
				AP80XX_SlaveSendResp(SLAVE_MCU_START_UPGRADE, AP80XX_SlaveRespBuf, 1);
				APP_DBG("flash erase fail!\n");
			}
			UpdateSoftTotalSize = 0;	
			UpdateSoftRecvLen = 0;
			UpdateDataSendEnFlag = FALSE;
			break;
		case SLAVE_MCU_UPGRADE_SIZE:
			AP80XX_SuspendTick = 0;
			BYTE0(UpdateSoftTotalSize) = gSlaveCmdData[3];
			BYTE1(UpdateSoftTotalSize) = gSlaveCmdData[2];
			BYTE2(UpdateSoftTotalSize) = gSlaveCmdData[1];
			BYTE3(UpdateSoftTotalSize) = gSlaveCmdData[0];
			AP80XX_SlaveRespBuf[0] = AP80XX_MCU_UPGRADE_CONTINUE;
			AP80XX_SlaveSendResp(SLAVE_MCU_START_UPGRADE, AP80XX_SlaveRespBuf, 1);
			DBG("UpdateSoftTotalSize %LX \n", UpdateSoftTotalSize);
			UpdateDataSendEnFlag = TRUE;
			break;
		case SLAVE_MCU_UPGRADING:
			AP80XX_SuspendTick = 0;
			if(UpdateDataReadyFlag)
			{
			    UpdateDataReadyFlag = FALSE;
			    AP80XX_SlaveRespBuf[0] = AP80XX_MCU_UPGRADE_ON;
				AP80XX_SlaveSendResp(SLAVE_MCU_START_UPGRADE, AP80XX_SlaveRespBuf, 1);
				APP_DBG("upgrading,please wait!\n");
				DualBankDataUpgrade(UpdateSoftTotalSize);	
				break;
			}
			AP80XX_SlaveRespBuf[0] = AP80XX_MCU_UPGRADE_CONTINUE;
			AP80XX_SlaveSendResp(SLAVE_MCU_START_UPGRADE, AP80XX_SlaveRespBuf, 1);
			APP_DBG("received current packet data,please send next packet data!\n");
			break;
#endif
	}
}

void AP80XX_SlaveAudioProcess(uint16_t Cmd)
{
#if 0
	//if(!gPlayContrl)
	//{
	//	return;
	//}
	switch(Cmd)
	{
		case SLAVE_VOLADD:
			AP80XX_SuspendTick = 0;
			if(gCtrlVars.MicDigVol < MAX_VOLUME)
            {
                gCtrlVars.MicDigVol++;
            }
            DBG("[SLAVE UART]: KEY_ID_MIC_DIG_VOL_INC -> %d\n", gCtrlVars.MicDigVol);
			AP80XX_SlaveSendResp(SLAVE_VOLADD, AP80XX_SlaveRespBuf, 0);
			break;

		case SLAVE_VOLSUB:
			AP80XX_SuspendTick = 0;
			if(gCtrlVars.MicDigVol > MIN_VOLUME)
            {
                gCtrlVars.MicDigVol--;
            }
            DBG("[SLAVE UART]: KEY_ID_MIC_DIG_VOL_DEC -> %d\n", gCtrlVars.MicDigVol);
			AP80XX_SlaveSendResp(SLAVE_VOLSUB, AP80XX_SlaveRespBuf, 0);
			break;
		case SLAVE_SET_VOL:
			AP80XX_SuspendTick = 0;
			if(gSlaveCmdData[0] <= MAX_VOLUME)
			{
				gCtrlVars.MicDigVol = gSlaveCmdData[0];
			}
			AP80XX_SlaveSendResp(SLAVE_SET_VOL, AP80XX_SlaveRespBuf, 0);
			break;
		case SLAVE_GET_VOL:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveRespBuf[0] = gCtrlVars.MicDigVol;
			AP80XX_SlaveSendResp(SLAVE_GET_VOL, AP80XX_SlaveRespBuf, 1);
			break;
		case SLAVE_SET_EQ:
			if(gSlaveCmdData[0] < EQ_STYLE_SUM)
			{
				AP80XX_SuspendTick = 0;
				#if CFG_AUDIO_EFFECT_NORMAL_EQ_EN
				gCtrlVars.NormalEqIndex = gSlaveCmdData[0];
	            EqStyleSelect(&gNormalEq, gCtrlVars.SampleRate, gCtrlVars.NormalEqIndex);
	            DBG("[SLAVE UART]: FUNC_ID_NORMAL_EQ_NEXT: %s\n", EqStyleNameGet(gCtrlVars.NormalEqIndex));
				#endif
				AP80XX_SlaveSendResp(SLAVE_SET_EQ, AP80XX_SlaveRespBuf, 0);
			}
			break;
		case SLAVE_GET_EQ:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveRespBuf[0] = gCtrlVars.NormalEqIndex;
			AP80XX_SlaveSendResp(SLAVE_GET_EQ, AP80XX_SlaveRespBuf, 1);
			break;
		case SLAVE_MUTE:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveSendResp(SLAVE_MUTE, AP80XX_SlaveRespBuf, 0);
			break;
		case SLAVE_UNMUTE:
			AP80XX_SuspendTick = 0;
			AP80XX_SlaveSendResp(SLAVE_UNMUTE, AP80XX_SlaveRespBuf, 0);
			break;
		case SLAVE_SET_LINEIN_GAIN:		//增益最大64级，0 ~63
			AP80XX_SuspendTick = 0;
			if(gSlaveCmdData[0] < MAX_VOLUME)
            {
                gCtrlVars.LinAnaVol = gSlaveCmdData[0];
                CodecAdcLineInGainConfig(A_VOL(gCtrlVars.LinAnaVol), A_VOL(gCtrlVars.LinAnaVol));
            }
            DBG("[SLAVE UART]: KEY_ID_LIN_ANA_VOL_INC -> %d\n", gCtrlVars.LinAnaVol);
			AP80XX_SlaveSendResp(SLAVE_SET_LINEIN_GAIN, AP80XX_SlaveRespBuf, 0);
			break;

		default:
			break;
	}
#endif
}
		

void parse_new_protocol(uint8_t identify, uint8_t func_code, uint8_t data_len, uint8_t *data) 
{
	uint8_t i;
	uint32_t Msg;

    
    Msg = FUNC_ID_NULL;
    // ===== 	模式切换 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x01) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // And模式
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //U盘模式
		if(data[0] == 0x02) Msg = FUNC_ID_NULL;		  //AUX模式
        if(data[0] == 0x03) Msg = FUNC_ID_NULL;        // 蓝牙模式
        if(data[0] == 0x04) Msg = FUNC_ID_NULL;        //光纤模式
        if(data[0] == 0x05) Msg = FUNC_ID_NULL;        //同轴模式
        if(data[0] == 0x06) Msg = FUNC_ID_NULL;        //ARC模式
        if(data[0] == 0x07) Msg = FUNC_ID_NULL;        //进入K歌系统
        if(data[0] == 0xFF) Msg = FUNC_ID_NULL;        //返回主界面
    }

    // =====		 静音功能 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x02) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        //解除静音
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //静音中
    	}

    // =====		 直调音效类 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x04) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 标准
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //K歌

        if(data[0] == 0x10)
        {
            gCtrlVars.EffectMode = EFFECT_MODE_HunXiang2; //传统
            Msg = FUNC_ID_EFFECT_MODE_APPLE;       
        }
        if(data[0] == 0x11)         
        {
            gCtrlVars.EffectMode = EFFECT_MODE_HunXiang; //专业
            Msg = FUNC_ID_EFFECT_MODE_APPLE;       
        }

        if(data[0] == 0x12) Msg = FUNC_ID_NULL;        //KTV
        if(data[0] == 0x13) Msg = FUNC_ID_NULL;        //会议
        if(data[0] == 0x14) Msg = FUNC_ID_NULL;        //户外
        if(data[0] == 0x15) Msg = FUNC_ID_NULL;        //主播
        if(data[0] == 0x16) Msg = FUNC_ID_NULL;        //原音
        if(data[0] == 0x17) Msg = FUNC_ID_NULL;        //喊麦
        if(data[0] == 0x18) Msg = FUNC_ID_NULL;        //电音

        if(data[0] == 0x19)
        {
            gCtrlVars.EffectMode = EFFECT_MODE_NanBianNv; //男变女
            Msg = FUNC_ID_EFFECT_MODE_APPLE;       
        }

        if(data[0] == 0x1A)
        {
            gCtrlVars.EffectMode = EFFECT_MODE_NvBianNan; //女变男
            Msg = FUNC_ID_EFFECT_MODE_APPLE;       
        }


        if(data[0] == 0x1B) Msg = FUNC_ID_NULL;        //娃娃音
        if(data[0] == 0x1C) Msg = FUNC_ID_NULL;        //魔音
        if(data[0] == 0x1D) Msg = FUNC_ID_NULL;        //萝莉音
        if(data[0] == 0x1E) Msg = FUNC_ID_NULL;        //电影
        if(data[0] == 0x1F) Msg = FUNC_ID_NULL;        //广场舞
        
        if(data[0] == 0x20) 
        {
            gCtrlVars.EqMode = EQ_MODE_CLASSIC;
            Msg = FUNC_ID_EQ_MODE_APPLE;        //室内
        }
        if(data[0] == 0x21)
        {
            gCtrlVars.EqMode = EQ_MODE_FLAT;
            Msg = FUNC_ID_EQ_MODE_APPLE;        //室外
        }
        if(data[0] == 0x22) Msg = FUNC_ID_NULL;        //流行
        if(data[0] == 0x23) Msg = FUNC_ID_NULL;        //乡村
        if(data[0] == 0x24) Msg = FUNC_ID_NULL;        //爵士
        if(data[0] == 0x25) Msg = FUNC_ID_NULL;        //摇滚
        if(data[0] == 0x26) Msg = FUNC_ID_NULL;        //HiFi
        if(data[0] == 0x27) Msg = FUNC_ID_NULL;        //明亮
        if(data[0] == 0x28) Msg = FUNC_ID_NULL;        //低音增强
        if(data[0] == 0x29) Msg = FUNC_ID_NULL;        //混响
        if(data[0] == 0x2A) Msg = FUNC_ID_NULL;        //卡通
        if(data[0] == 0x2B) Msg = FUNC_ID_NULL;        //怪兽
        if(data[0] == 0x2C) Msg = FUNC_ID_NULL;        //自定义
        if(data[0] == 0x2D) Msg = FUNC_ID_NULL;        //大叔
    	}

    if(data_len == 1 && func_code == 0x05)
    {
        if(data[0] == 0x00) Msg = FUNC_ID_DELINK_MIC;
        if(data[0] == 0x01) Msg = FUNC_ID_LINK_MIC;

    }

    // =====		 消原音(数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x06) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //
    	}

    // =====		 充电类 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x07) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //
    	}

    // =====		 充电灯检测 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x08) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //
    	}

    // =====		 关机 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x09) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        //
        if(data[0] == 0xFF) Msg = FUNC_ID_NULL;        // 关机
    	}

    // =====		 监听 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x0A) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;    //监听关
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;  // 监听开
        	
    	}	
	
    // ===== 音量控制命令 (数据长度=2, 功能码0x10 0x20) =====
    if(data_len == 2) {
        uint8_t mode = data[0];
        uint8_t volume = data[1];
        
	if(func_code == 0x20) { // 话筒音量
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                if(volume >= 0x00 && volume <= 0x20) {
 					gCtrlVars.mic_vol = volume;
                    Msg = FUNC_ID_MIC_VOL_SET;
                }
            }
        }
	else if(func_code == 0x21) { //话筒高音
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                if(volume >= 0x00 && volume <= 0x0F) {
					gCtrlVars.TrebStep = volume;
                    Msg = FUNC_ID_TREB_GAIN_SET;
               }
            }
        }
	else if(func_code == 0x22) { //话筒低音
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                     Msg = FUNC_ID_NULL;
               }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {

                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                if(volume >= 0x00 && volume <= 0x0F) {

					gCtrlVars.BassStep = volume;
					Msg = FUNC_ID_BASS_GAIN_SET;
               }
            }
        }
	else if(func_code == 0x23) { //话筒混响
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                    Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
					gCtrlVars.ReverbRoom = volume;
					Msg = FUNC_ID_REVERB_GAIN_SET;
                
            }
        }
	else if(func_code == 0x24) { //话筒延时
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
					gCtrlVars.EchoStep = volume;
                   Msg = FUNC_ID_ECHO_GAIN_SET;
                }
            }
        
	else if(func_code == 0x25) { //直播话筒音量
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                   Msg = FUNC_ID_NULL;
                }
            }
    else if(func_code == 0x27){
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                    gCtrlVars.MidGain = volume;
                   Msg = FUNC_ID_MID_GAIN_SET;
                }
            }

	else if(func_code == 0x28) { //吉他音量
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
		
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {

                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                if(volume >= 0x00 && volume <= 0x0F) {
                   Msg = FUNC_ID_NULL;
                }
            }
        }
	else if(func_code == 0x29) { //直播吉他音量
            if(mode == 0x00) {
                if(volume >= 0x00 && volume <= 0x0F) {
		
                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x01) {
                if(volume >= 0x00 && volume <= 0x0F) {

                   Msg = FUNC_ID_NULL;
                }
            } else if(mode == 0x10) {
                   Msg = FUNC_ID_NULL;
                }
            }
        
        }
	
    // =====		 话筒优先 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x26) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 话筒优先关
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        // 话筒优先开
    	}


    // =====		 蓝牙操作 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x31) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 暂停
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //播放
        if(data[0] == 0x02) Msg = FUNC_ID_NULL;        //上一曲
        if(data[0] == 0x03) Msg = FUNC_ID_NULL;        //下一曲
        if(data[0] == 0x04) Msg = FUNC_ID_NULL;        //蓝牙断开
        if(data[0] == 0x05) Msg = FUNC_ID_NULL;        //蓝牙连接
        if(data[0] == 0x06) Msg = FUNC_ID_NULL;        //蓝牙恢恢复出厂设置
    	}

    // =====		 操作类 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x33) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;   // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;   // 
        if(data[0] == 0x02) Msg = FUNC_ID_NULL;   // 
        if(data[0] == 0x03) Msg = FUNC_ID_NULL;   // 
        if(data[0] == 0xFF) Msg = FUNC_ID_NULL;   // 复位
    	}

    // =====		 按键类 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x40) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //
    	}

    // =====		 直调特效音 (数据长度=1)	 =====
    if(data_len == 1 && func_code == 0x41) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // 
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        //
    	}	

    // =====		 UV消毒 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x46) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        // UV消毒关闭
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        // UV消毒打开
    	}

    // =====		 有线设备接入 (数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x48) {
        if(data[0] == 0x00) Msg = FUNC_ID_NULL;        //无设备插入
        if(data[0] == 0x01) Msg = FUNC_ID_NULL;        // 话筒插入
        if(data[0] == 0x02) Msg = FUNC_ID_NULL;        // 吉他插入
        if(data[0] == 0x03) Msg = FUNC_ID_NULL;        // 话筒+吉他插入
    	}

    // =====		 遥控器按键(数据长度=1) 		=====
    if(data_len == 1 && func_code == 0x4B){
	if(data[0] == 0x00) Msg = FUNC_ID_NULL;
	if(data[0] == 0x01) Msg = FUNC_ID_NULL;
	if(data[0] == 0x02) Msg = FUNC_ID_NULL;
	if(data[0] == 0x03) Msg = FUNC_ID_NULL;
	if(data[0] == 0x04) Msg = FUNC_ID_NULL;
	if(data[0] == 0x05) Msg = FUNC_ID_NULL;
	if(data[0] == 0x06) Msg = FUNC_ID_NULL;
	if(data[0] == 0x07) Msg = FUNC_ID_NULL;
	if(data[0] == 0x08) Msg = FUNC_ID_NULL;
	if(data[0] == 0x09) Msg = FUNC_ID_NULL;
	}

	if(data_len == 1 && func_code == 0x4C)
	{
		if(data[0] == 0x00)		Msg = FUNC_ID_NULL;
		else if(data[0] == 0x01)		Msg = FUNC_ID_NULL;

	}


	
    
	SendMessage(&Msg,NULL);
    
}


void parse0_4byte_cmd(uint8_t header1, uint8_t header2, uint8_t cmd) 
{
        if(header1 == 0xAA && header2 == 0x55) {
        switch (cmd) {

            case 0xE5:  
            DBG("USER_BT_VER \n");
			#if 1	
			{
                UartSendHandle_Version(USER_BT_VER,sizeof(USER_BT_VER));
			}	
			#endif	


                break;
        
        }
    }
}
//
//Deal with the recived cmd
//
void AP80XX_SlaveStateCtrl(void)
{
    uint8_t ErrorAck[1];// = 0xFF;
	uint16_t CmdCode;
	uint8_t Uart_Type;
	uint8_t Data_Len;
	uint8_t Data_Type;
	uint8_t Data_Type2;
	uint8_t Data_Type3;
    ErrorAck[0] = 0xff;
	
	#if CFG_UART_UPGRADE_EN
    if(IsTimeOut(&SlaveUpgradeDelTimer))
	{
		if(UpdateDataSendEnFlag)
		{
			UpdateDataSendEnFlag = FALSE;
			UpdateDataReadyFlag = FALSE;
			UpdateSoftTotalSize = 0;
			UpdateSoftRecvLen = 0;
		}
	}
	#endif

	if(!AP80XX_SlaveRcvCmd())
	{
		return;
	}
  if(gCtrlVars.uart_switch_flag == 1)
    parse0_4byte_cmd(AP80XX_gSlaveCmd[0],AP80XX_gSlaveCmd[1],AP80XX_gSlaveCmd[2]);
    else if(gCtrlVars.uart_switch_flag == 2)
	parse_new_protocol(AP80XX_gSlaveCmd[1],AP80XX_gSlaveCmd[2],AP80XX_gSlaveCmd[3],&AP80XX_gSlaveCmd[4]);
}
#endif
