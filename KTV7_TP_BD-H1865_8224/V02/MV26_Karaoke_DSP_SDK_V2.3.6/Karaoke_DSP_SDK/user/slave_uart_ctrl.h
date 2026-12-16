#ifndef  _SLAVE_CTRL_H_
#define	 _SLAVE_CTRL_H_

#define SLAVE_NEXT_MODE						0X0101
#define SLAVE_SELECT_MODE					0X0102
#define SLAVE_GET_MODE              		0X0103
#define SLAVE_GET_DEVICE_LINK       		0X0104
#define SLAVE_SELECT_MODE_PENDING			0X0105
#define SLAVE_MCU_START_UPGRADE             0X0106
#define SLAVE_MCU_UPGRADE_SIZE              0X0116
#define SLAVE_MCU_UPGRADING                 0X0126
#define SLAVE_GET_BREAKPOINT_INFO  			0X0107
#define SLAVE_GET_CHECKSUM_INFO  			0X0108

#define SLAVE_GET_VALID_FOLDER_SUM  		0X0201
#define SLAVE_GET_FILE_SUM          		0X0202
#define SLAVE_GET_FOLDER_INFO       		0X0203
#define SLAVE_GET_FILE_INFO         		0X0204
#define SLAVE_GET_FOLDER_INFO_IN_STOP       0X0205
#define SLAVE_GET_FILE_INFO_IN_STOP         0X0206
#define SLAVE_PLAY                  		0X0301
#define SLAVE_PAUSE                 		0X0302
#define SLAVE_STOP                  		0X0303
#define SLAVE_NEXT                  		0X0304
#define SLAVE_PRE                   		0X0305
#define SLAVE_PLAY_PAUSE            		0X0306
#define SLAVE_FF                    		0X0307
#define SLAVE_FB                    		0X0308
#define SLAVE_STOP_FF_FB            		0X0309
#define SLAVE_SEEK_PLAY_TIME        		0X030A
#define SLAVE_NEXT_FOLDER        			0X030B
#define SLAVE_PRE_FOLDER        			0X030C
#define SLAVE_SELECT_SONG        			0X030D
#define SLAVE_SELECT_SONG_IN_DISK        	0X030E
#define SLAVE_GET_PLAY_STATUS       		0X0320
#define SLAVE_GET_SONG_INFO         		0X0321
#define SLAVE_SET_REPEAT_MODE       		0X0322
#define SLAVE_GET_REPEAT_MODE       		0X0323
#define SLAVE_ENABLE_FOLDER         		0X0324
#define SLAVE_DISABLE_FOLDER        		0X0325
#define SLAVE_GET_TITLE             		0X0330
#define SLAVE_GET_ARTIST            		0X0331
#define SLAVE_GET_ALBUM             		0X0332
#define SLAVE_GET_COMMENT           		0X0333
#define SLAVE_GET_YEAR              		0X0334
#define SLAVE_MASTER_RESP_ID3              	0X0335
#define SLAVE_GET_FILE_ERR_INFO            	0X0336

#define SLAVE_VOLADD                		0X0401
#define SLAVE_VOLSUB                		0X0402
#define SLAVE_SET_VOL               		0X0403
#define SLAVE_GET_VOL               		0X0404
#define SLAVE_SET_EQ                		0X0405
#define SLAVE_GET_EQ                		0X0406
#define SLAVE_MUTE                  		0X0407
#define SLAVE_UNMUTE                		0X0408
//#define SLAVE_SET_LINEIN_CHANNEL    		0X0409
#define SLAVE_SET_LINEIN_GAIN       		0X040A
//#define SLAVE_ENABLE_MIC            		0X040B
//#define SLAVE_DISABLE_MIC           		0X040C
//#define SLAVE_GET_LINEIN_GAIN       		0X040D
#define SLAVE_SET_MIC_RECORD                0X040B
#define SLAVE_SET_3D                        0X040C
#define SLAVE_SET_VB                        0X040D

#define SLAVE_SET_TIME              		0X0501
#define SLAVE_GET_TIME              		0X0502
#define SLAVE_SET_ALARM_TIME        		0X0503
#define SLAVE_GET_ALARM_TIME        		0X0504
#define SLAVE_ENABLE_ALARM					0x0505
#define SLAVE_DISABLE_ALARM					0x0506
#define SLAVE_GET_ALARM_STATUS      		0X0507
#define SLAVE_GET_ALARM_FLAG				0X0508
#define SLAVE_GET_MONTH_DAYS        		0X0510
#define SLAVE_SOLAR_TO_LUNAR        		0X0511
#define SLAVE_GET_HEAVENLY_STEM     		0X0512
#define SLAVE_GET_EARTHLY_BRANCH    		0X0513
#define SLAVE_SET_GPIO_REG          		0X0601
#define SLAVE_GET_GPIO_REG          		0X0602
#define SLAVE_SET_GPIO_REG_BIT      		0X0603
#define SLAVE_CLR_GPIO_REG_BIT      		0X0604
#define SLAVE_ENABLE_ADC_CHANNEL    		0X0701
#define SLAVE_DISABLE_ADC_CHANNEL   		0X0702
#define SLAVE_GET_ADC_CHANNEL_VALUE 		0X0703
#define SLAVE_GET_VIN_VOLTAGE       		0X0704
#define SLAVE_PWM_CONFIG_CHANNEL    		0X0801
#define SLAVE_ENABLE_PWM_CHANNEL    		0X0802
#define SLAVE_DISABLE_PWM_CHANNEL   		0X0803
#define SLAVE_SET_WAKEUP_MODE       		0X0901
#define SLAVE_GOTO_SLEEP            		0X0902
#define SLAVE_GOTO_DEEP_SLEEP               0X0903

#define SLAVE_SET_RADIO_PARAM        		0X0A01
#define SLAVE_SET_RADIO_FREQ        		0X0A02
#define SLAVE_NEXT_STEP        				0X0A03
#define SLAVE_PREV_STEP        				0X0A04
#define SLAVE_NEXT_STATION        			0X0A05
#define SLAVE_PREV_STATION        			0X0A06
#define SLAVE_AUTO_SCAN        				0X0A07
#define SLAVE_NEXT_SEEK        				0X0A08
#define SLAVE_PREV_SEEK        				0X0A09
#define SLAVE_SAVE_STATION        			0X0A0A
#define SLAVE_SET_MONO_MODE        			0X0A0B
#define SLAVE_GET_CUR_STATUS       			0X0A0C
#define SLAVE_GET_STORED_STATION      		0X0A0D

#define SLAVE_ENABLE_VIRTUAL_BASS   		0X7001
#define SLAVE_DISABLE_VIRTUAL_BASS  		0X7002

#define 	MASTER_LED_SET                  0X0801
#define 	MASTER_BT_SWITCH                0X0802

enum 
{
	AP80XX_MCU_UPGRADE_PAUSE = 0,
	AP80XX_MCU_UPGRADE_CONTINUE,
	AP80XX_MCU_UPGRADE_ON,
	AP80XX_MCU_UPGRADE_FAIL,
	AP80XX_MCU_UPGRADE_END
};
	
void AP80XX_MasterSetLedDisp(uint8_t LedStatBitMap);
void AP80XX_MasterSetBTSwitch(uint8_t BtOnOff);

void AP80XX_SlaveUartCtrlInit(void);
void AP80XX_SlaveStateCtrl(void);
#endif
