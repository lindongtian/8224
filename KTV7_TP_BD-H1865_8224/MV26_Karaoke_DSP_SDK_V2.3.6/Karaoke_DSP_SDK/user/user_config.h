/**
 **************************************************************************************
 * @file    user_config.h
 * @brief   Karaoke DSP SDK User Configurations
 *
 * @author  Aissen Li
 * @version V1.0.0
 *
 * &copy; Shanghai Mountain View Silicon Technology Co.,Ltd. All rights reserved.
 **************************************************************************************
 */

#ifndef __USER_CONFIG_H__
#define __USER_CONFIG_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus
#include "i2c_host.h"
#include "chip_info.h"
#include "clk.h"
#include "audio_effect_library.h"
#include "otg_device_standard_request.h"
#include "spdif.h"
#include "powercontroller.h"
//****************************************************************************************
//                 SDK版本号功能配置
// 说明:
//      1.1A：芯片26，01：大版本号， 00：小版本号， 00：用户修订号（由用户设定，可结合补丁号）；实际存储字节序：1A 01 00 00 ;
//      2.开启flash_boot时，用flashboot升级usercode后，boot明码区和code明码(如0xB8和0xB8+0x10000)两个值会不同，前者是burner烧录时版本，后者是mva版本需关注
//      3.每次升级MVA文件时，若AP82XX_PC_Tool上使能了"是否检查版本号"，或使用U盘升级时，则需要手动修改CFG_SDK_PATCH_VERSION的值;
//****************************************************************************************
#define	 CFG_SDK_VER_CHIPID			                     (0x1A)
#define  CFG_SDK_MAJOR_VERSION		                     (2)
#define  CFG_SDK_MINOR_VERSION		                     (3)
#define  CFG_SDK_PATCH_VERSION		                     (6)


//****************************************************************************************
//                 芯片型号选择配置
//1.应用开发时，一定要先选对型号!!!!
//2.若需要运行reverb pro或voicechanger pro，硬件需要焊专业版IC，软件要选择CFG_CHIP_ID_AP8264P2或CFG_CHIP_ID_AP8248P2或CFG_CHIP_ID_AP8224P2!!!
//****************************************************************************************
#define  CFG_CHIP_ID_AP8264A                             (0) //64pin ram=224k flash = xxMbit  External flash
#define  CFG_CHIP_ID_AP8264A2                            (0) //64pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8264P2                            (0) //(pro ver)64pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8248A2                            (0) //48pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8248P2                            (0) //(pro ver)64pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8224B2                            (0) //24pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8224C2                            (1) //24pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8224P2                            (0) //(pro ver)64pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8232A                             (0) //32pin ram=224k flash = XXMbit  External flash
#define  CFG_CHIP_ID_AP8232A2                            (0) //32pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8232C2                            (0) //32pin ram=224k flash = 16Mbit  Built-in flash
#define  CFG_CHIP_ID_AP8220A1                            (0) //20pin ram=224k flash =  8Mbit  Built-in flash
	#if CFG_CHIP_ID_AP8264A
	//--------外置flash容量选择配置 ---------------------------------------//
	#define  EX_SPI_FLASH_SIZE                            2// 1 = 1MByte,2=2MByte,4=4MByte,8=8MByte 16=1MByte
    #endif
//****************************************************************************************
//                 专业版本选择配置
//1.此功能只针对山景专业版本芯片(AP8264P2/AP8248P2/AP8224P2)上有效；
//2.专业版本芯片MCPS最高到300M
//3.打开此功能后，可在山景专业版本芯片(AP8264P2/AP8248P2/AP8224P2)上运行reverb pro;
//4.reverb pro消耗的RAM很大，若连调音工具,无法打开reverb pro,要精简下其他功能；
//****************************************************************************************
#if CFG_CHIP_ID_AP8264P2 || CFG_CHIP_ID_AP8248P2 || CFG_CHIP_ID_AP8224P2 
#define  CFG_OVER_FREQ_FOR_PRO_VER                       (1)
#else
#define  CFG_OVER_FREQ_FOR_PRO_VER                       (0)
#endif


//****************************************************************************************
//                 DAC直驱耳机选择配置
//1.此功能只针对type-c耳机应用场合(选择AP8232型号)
//2.此功能针对DAC1做为VCOM输出的应用场合(完善分离度差问题)
//****************************************************************************************
#if CFG_CHIP_ID_AP8232A || CFG_CHIP_ID_AP8232A2 || CFG_CHIP_ID_AP8232C2
#define CFG_DAC_DIRECT_DRV_EP                            (0)
#endif

//****************************************************************************************
//                 MIC差分输入选择配置
//1.此功能只针对AP8264及AP8248系列芯片上有效；
//2.共2组差分输入可选择，分别对应LINEIN1_L+LINEIN2_L和LINEIN1_R+LINEIN2_R，具体选择请参照AudioADC_PGAMode说明
//3.LINEIN伴音输入建议选择B6,B7这路；
//****************************************************************************************
#define  CFG_MICIN_DIFF_EN                               (0)


//****************************************************************************************
//                 DMA FIFO动态分配选择配置
//1.CFG_OVER_FREQ_FOR_PRO_VER若开启，且需要reverb pro,需要打开此功能；
//2.此功能主要是在MIC音效模式切换时，为了保证128samples下唱K效果达到最佳，需要打开此功能；
//3.若需要voicechanger功能实现变声模式，需要打开此功能，并且CFG_MAX_SAMPLES_PER_FRAME一定要设为512!!
//4.打开此功能需要对DMA及ADC,DAC，I2S,SPDIF硬件模块重新初始化，切换模式时会导致声音卡顿;
//****************************************************************************************
#define  CFG_DYNAMIC_DMA_FIFO_EN                         (0)

//****************************************************************************************
//                 单双麦降噪模式配置
//1.此功能主要针对通话类应用场景；
//2.此功能开启后，karaoke相关音效处理会取消；
//3.应用通路说明:1)上行音频:模拟麦克或数字硅麦输入；2.下行音频:USB audio
//4.目前此版本支持44.1K/48K采样率，暂不支持AEC；
//5.相关调试参数(可连调音工具在线调试如下2个参数,暂不支持调音参数更新)：
//   1）降噪等级（CFG_NS_2MIC_NS_LEVEL）；
//   2）单麦/双麦降噪选择（CFG_NS_2MIC_MIC_NUM);
//****************************************************************************************
#define  CFG_NOISE_REDUCTION_MODE_EN					 (0)

//****************************************************************************************
//				   音效功能配置	   
//1.山景音效算法均由软件实现，因此开启相关音效时，需要考虑系统资源消耗情况；
//    具体消耗情况与O26-ACPWorkbench中的资源消耗状态栏对应,或由MCPSStart，MCPSStop函数获取;
//2.默认音效参数在audio_effect.h中；
//3.不建议关闭如下音效宏(关闭后，O26-ACPWorkbench工具上对应的的音效会不显示，且导出的xxxx.c中数组的大小会改变；
//4.调音参数更新方法:
//    1)在线调音后，可由O26-ACPWorkbench工具直接下载到flash中?
//    2)或导出并替换sdk中effect_parameter的xxxx.c;
//
//****************************************************************************************
#if CFG_NOISE_REDUCTION_MODE_EN
#define  CFG_AUDIO_EFFECT_NS_2MIC_EN					 (1)
#define  CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN		 (0)
#else
#define  CFG_AUDIO_EFFECT_MUSIC_NOISE_SUPPRESSOR_EN		 (1)
#endif
#define  CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_FINE_EN       (0)
#define  CFG_AUDIO_EFFECT_MUSIC_SILENCE_DECTOR_EN        (0)
#define  CFG_AUDIO_EFFECT_MUSIC_3D_EN                    (1)
#define  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_EN          (1)
#define  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_EN      (0)
#define  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_SURROUND_CH      (8)
#define  CFG_AUDIO_EFFECT_MUSIC_VIRTUAL_BASS_CLASSIC_EN  (1)
#define  CFG_AUDIO_EFFECT_MUSIC_DELAY_EN	             (1)
#define  CFG_AUDIO_EFFECT_MUSIC_PITCH_SHIFTER_PRO_EN	 (1)
#define  CFG_AUDIO_EFFECT_MUSIC_EXCITER_EN	             (1)
#define  CFG_AUDIO_EFFECT_STEREO_WIDEN_EN                (1)
#define  CFG_AUDIO_EFFECT_MIC_AEC_EN	                 (0)//目前只支持8K,16K采样率
#define  CFG_AUDIO_EFFECT_MIC_NOISE_SUPPRESSOR_EN	     (1)
#define  CFG_AUDIO_EFFECT_MIC_FREQ_SHIFTER_EN            (1)
#define  CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_EN          (1)
#define  CFG_AUDIO_EFFECT_MIC_HOWLING_DECTOR_FINE_EN     (0)
#define  CFG_AUDIO_EFFECT_MIC_SILENCE_DECTOR_EN          (1)
#define  CFG_AUDIO_EFFECT_MIC_PITCH_SHIFTER_EN			 (1)
#define  CFG_AUDIO_EFFECT_MIC_AUTO_TUNE_EN				 (1)
#define  CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_EN			 (1)
#define  CFG_AUDIO_EFFECT_MIC_VOICE_CHANGER_PRO_EN		 (1)
#define  CFG_AUDIO_EFFECT_AUTOWAH_EN                     (1)
#define  CFG_AUDIO_EFFECT_PINGPONG_EN                    (1)
#define  CFG_AUDIO_EFFECT_FLANGER_EN                     (0)
#define  CFG_AUDIO_EFFECT_OVERDRIVER_EN                  (0)
#define  CFG_AUDIO_EFFECT_DISTORTION_EN                  (0)
#define  CFG_AUDIO_EFFECT_MIC_ECHO_EN					 (1)
#define  CFG_AUDIO_EFFECT_MIC_REVERB_EN					 (1)
#define  CFG_AUDIO_EFFECT_MIC_PLATE_REVERB_EN            (1)
#define  CFG_AUDIO_EFFECT_MIC_REVERB_PRO_EN              (1)
#define  CFG_AUDIO_EFFECT_MUSIC_DRC_EN				 	 (1)
#define  CFG_AUDIO_EFFECT_MIC_DRC_EN				 	 (1)
#define  CFG_AUDIO_EFFECT_REC_DRC_EN					 (1)
#define  CFG_AUDIO_EFFECT_MUSIC_EQ_EN					 (1)
#define  CFG_AUDIO_EFFECT_MIC_PRE_EQ_EN				     (1)
#define  CFG_AUDIO_EFFECT_MIC_BYPASS_EQ_EN				 (1)
#define  CFG_AUDIO_EFFECT_MIC_ECHO_EQ_EN				 (1)
#define  CFG_AUDIO_EFFECT_MIC_REVERB_EQ_EN			     (1)
#define  CFG_AUDIO_EFFECT_MIC_OUT_EQ_EN					 (1)
#define  CFG_AUDIO_EFFECT_REC_EQ_EN						 (1)
#define  CFG_AUDIO_EFFECT_AUX_GAIN_CONTROL_EN			 (1)
#define  CFG_AUDIO_EFFECT_MIC_BYPASS_GAIN_CONTROL_EN     (1)
#define  CFG_AUDIO_EFFECT_MIC_ECHO_GAIN_CONTROL_EN	 	 (1)
#define  CFG_AUDIO_EFFECT_MIC_REVERB_GAIN_CONTROL_EN 	 (1)
#define  CFG_AUDIO_EFFECT_MIC_OUT_GAIN_CONTROL_EN	 	 (1)
#define  CFG_AUDIO_EFFECT_REC_BYPASS_GAIN_CONTROL_EN	 (1)
#define  CFG_AUDIO_EFFECT_REC_EFFECT_GAIN_CONTROL_EN	 (1)
#define  CFG_AUDIO_EFFECT_REC_AUX_GAIN_CONTROL_EN		 (1)
#define  CFG_AUDIO_EFFECT_REC_REMIND_GAIN_CONTROL_EN	 (1)
#define  CFG_AUDIO_EFFECT_REC_OUT_GAIN_CONTROL_EN		 (1)
#define  CFG_AUDIO_EFFECT_REMIND_KEY_GAIN_CONTROL_EN	 (1)
#define  CFG_AUDIO_EFFECT_REMIND_EFFECT_GAIN_CONTROL_EN	 (1)
#define  CFG_AUDIO_EFFECT_I2S0_IN_GAIN_CONTROL_EN	     (1)
#define  CFG_AUDIO_EFFECT_I2S1_IN_GAIN_CONTROL_EN	     (1)
#define  CFG_AUDIO_EFFECT_USB_IN_GAIN_CONTROL_EN	     (1)
#define  CFG_AUDIO_EFFECT_SPDIF_IN_GAIN_CONTROL_EN	     (1)
#define  CFG_AUDIO_EFFECT_VOCAL_CUT_EN                   (1)
#define  CFG_AUDIO_EFFECT_VOCAL_REMOVE_EN                (1)
#define  CFG_AUDIO_EFFECT_CHORUS_EN                      (1)
#define  CFG_AUDIO_EFFECT_PHASE_EN                       (1)

#define CFG_FUNC_ECHO_DENOISE          //消除快速调节delay时的杂音，

#define CFG_AUDIO_EFFECT_EQ_DRC_STRUCT_EN                (0)
#define CFG_AUDIO_EFFECT_BEAT_TRACKER_EN                 (0)
#define  CFG_AUDIO_EFFECT_FADER_EN                       (0)
#define  CFG_AUDIO_EFFECT_PITCH_DECTOR_EN                (0)//freq detect,only mono
#define CFG_PARA_PITCH_DECT_SAMPLES_PER_FRAME 2048

#define CFG_AUDIO_EFFECT_LOW_LEVEL_COMPRESSOR_EN         (0)
#define CFG_AUDIO_EFFECT_COMPANDER_EN                    (0)
#define CFG_AUDIO_EFFECT_MIC_BLUENS_SUPPRESSOR_EN         (1)
//------- for guitar,audio effect-,only mono--------------------------------//
//#define  CFG_AUDIO_EFFECT_AUTOWAH_EN
//#define  CFG_AUDIO_EFFECT_PINGPONG_EN
//#define  CFG_AUDIO_EFFECT_FLANGER_EN
//#define  CFG_AUDIO_EFFECT_OVERDRIVER_EN
//#define  CFG_AUDIO_EFFECT_DISTORTION_EN
#define CFG_AUDIO_EFFECT_DISTORTION_DS1_EN               (0)
#define CFG_AUDIO_EFFECT_OVERDRIVER_POLY_EN              (0)
//------------------------------------------------//
//****************************************************************************************
//                 EQ模式功能配置
//说明:
//    1.此功能是基于MUSIC EQ进行手动设置的，需要在调音参数中使能此EQ；
//    2.可在flat/classic/pop/jazz/pop/vocal boost之间通过KEY来切换
//****************************************************************************************
#define  CFG_EQ_MODE_SET_EN                              (1)//EQ模式功能选择


#define  CFG_AUDIO_EFFECT_PROCESS_HANDLE      			AudioEffectProcessDemo
#define  CFG_AUDIO_EFFECT_START_ADDR		  			CFG_AUDIO_FIF0_END_ADDR  //请勿修改！！！
#define  CFG_AUDIO_EFFECT_END_ADDR			  			0x20038000               //请勿修改！！！


//****************************************************************************************
//                 UART DEBUG功能配置
//注意：DEBUG打开后，会增大mic通路的delay，不需要DEBUG调试代码时，建议关闭掉！
//****************************************************************************************
#define  CFG_DEBUG_EN                                    (0)

	#define  UART0_N0	1//  uart 0  number 0:  GPIOA13-TX?? GPIOA14-RX, GPIOA15-RTS, GPIOA16-CTS
	#define  UART1_N0	2//  uart 1  number 0:  GPIOB0-TX,   GPIOB1-RX,	 GPIOA31-RTS, GPIOA30-CTS  
	#define  UART1_N1	3//  uart 1  number 1:  GPIOB2-TX,   GPIOB3-RX	  
	#define  UART1_N2	4//  uart 1  number 2:  GPIOB7-TX,   GPIOB6-RX	  
	#define  UART_SW_N0	5  ////GPIOA8,可定义为任意IO
        #define  UART_SW_PORT       GPIO_A_START
        #define  UART_SW_PORT_PIN   28
      
    #define  DBG_UART_IO   UART1_N0
	#define  DBG_UART_BANDRATE   921600//460800//DEBUG UART波特率设置


//****************************************************************************************
//				   在线调音通信口功能配置
//1.在线调音通信口可支持USB或UART方式
//2.选择UART通信口时，注意不要和DEBUG UART选择相同
//3.调音接口:       0=不支持调音 1= 串口1调音,      2= 串口2调音, 3=USB调音, 4=串口2+USB 调音,
//4.调音串口1指的是 (B2,B3),调音串口2指的是 (B6,B7),
//5.USB调音 CFG_USB_MODE=HID
//6.采用USB调音时，如果USB模式不断的换的话注意要在设备管理器中删除设备重新自动安装一下驱动
//不然的话有可能不能被调音软件所识别
//****************************************************************************************
#define  CFG_COMMUNICATION_METHID                        (3)//effect interface  //调音接口
#define  CFG_COMMUNICATION_CRYPTO                        (0)////调音通讯加密=1 调音通讯不加密=0
#define  CFG_COMMUNICATION_PASSWORD                      0x11223344//////四字节的长度密码

//****************************************************************************************
//                 SLAVE UART功能配置
//****************************************************************************************
#define  CFG_SLAVE_UART_EN                               (1)
        #define  CFG_UART_MCU_MODE_EN                         (1)
		#define  CFG_UART_DMA_MODE_EN                         (0)

		#define  SLAVE_UART0_N0	1//  uart 0  number 0:  GPIOA13-TX?? GPIOA14-RX, GPIOA15-RTS, GPIOA16-CTS
		#define  SLAVE_UART1_N0	2//  uart 1  number 0:  GPIOB0-TX,   GPIOB1-RX,	 GPIOA31-RTS, GPIOA30-CTS  
		#define  SLAVE_UART1_N1	3//  uart 1  number 1:  GPIOB2-TX,   GPIOB3-RX	  
		#define  SLAVE_UART1_N2	4//  uart 1  number 2:  GPIOB7-TX,   GPIOB6-RX	 

		#define  SLAVE_UART_IO   SLAVE_UART1_N0
		
//****************************************************************************************
//                 SLAVE I2C功能配置
//****************************************************************************************
#define  CFG_SLAVE_I2C_EN                                (0)
        #define SLAVE_I2C_IO          I2C_PORT_B7_B6
        #define I2C_SLAVE_ADDR	      0x14


//****************************************************************************************
//				   WATCH DOG功能配置
//****************************************************************************************
#define  CFG_WATCH_DOG_EN                   			 (1)


//****************************************************************************************
//				   时钟来源类型选择功能配置
//见clk.h中如下说明：
//typedef enum __MCLK_CLK_SEL{
//	PLL_CLOCK1 = 0,	/**PLL分频1时钟，硬件Gen生成时钟频率11.2896M，或者软件自定义*/
//	PLL_CLOCK2,		/**PLL分频2时钟，硬件Gen生成时钟频率12.288M，或者软件自定义*/
//	OSC_IN,			/**晶体时钟直接作为音频主时钟输入/
//	GPIO_IN0,		/**GPIO0输入*/
//	GPIO_IN1		/**GPIO1输入*/
//}MCLK_CLK_SEL;
//****************************************************************************************
#define  CFG_MCLK_MODE_SEL								(PLL_CLOCK1)	

//****************************************************************************************
//                 音频采样帧大小，采样率参数配置
//****************************************************************************************
#if CFG_NOISE_REDUCTION_MODE_EN
#define  CFG_MIN_SAMPLES_PER_FRAME          			 (512)  //谨慎修改!!!
#else
#define  CFG_MIN_SAMPLES_PER_FRAME          			 (128)  //谨慎修改!!!
#endif
#define  CFG_MAX_SAMPLES_PER_FRAME          			 (512)  //谨慎修改!!!
#define  CFG_SAMPLE_RATE_16K                             (16000)
#define  CFG_SAMPLE_RATE_22K                             (22050)
#define  CFG_SAMPLE_RATE_32K                             (32000)
#define  CFG_SAMPLE_RATE_44K                             (44100)
#define  CFG_SAMPLE_RATE_48K                             (48000)
#define  CFG_SAMPLE_RATE                    			 CFG_SAMPLE_RATE_44K

//****************************************************************************************
//					Music通道切换(多选1)功能配置
//说明:
//    1.直播声卡类产品不需要此功能；
//    2.Soundbar，桌面音箱等产品需要多路音源切换时需要开启此功能；
//****************************************************************************************
#define  CFG_MULTI_MUSIC_CHANNEL_SWITCH_EN               (0)

//****************************************************************************************
//					Line In功能配置
//LINE 检测脚设置
//****************************************************************************************
#define  CFG_LINE_IN_EN                                  (1)//打开此宏定义，支持Line in音源输入功能
    #define CFG_LINE_IN_INSERT_DETECT_EN	                 (0)//打开此宏定义，支持Line in插入状态检测功能

	#define LINEIN_DETECT_PORT_IN		GPIO_B_IN
	#define LINEIN_DETECT_PORT_OUT	    GPIO_B_OUT
	#define LINEIN_DETECT_BIT_MASK		GPIOB8

	#define LINEIN_DETECT_PORT_IE		(LINEIN_DETECT_PORT_OUT + 4)
	#define LINEIN_DETECT_PORT_OE		(LINEIN_DETECT_PORT_OUT + 5)
	#define LINEIN_DETECT_PORT_PU		(LINEIN_DETECT_PORT_OUT + 7)
	#define LINEIN_DETECT_PORT_PD		(LINEIN_DETECT_PORT_OUT + 8)

//****************************************************************************************
//					Mic In功能配置
//****************************************************************************************
#define CFG_MIC_IN_EN                                    (1)//打开此宏定义，支持MIC IN输入功能
	#if CFG_MIC_IN_EN
	#define  CFG_AUDIO_EFFECT_SWITCH_FADEOUT_FADEIN_EN       (0)//音效模式切换淡入淡出选择设置,主要解决切换时产生的‘POP’声
	#define  FADEOUT_FADEIN_STEP                             128  //淡入淡出时间调节，值越小时间越长
	#define  CFG_DMIC0_IN_EN                                 (0)//dmic0输入选择
	#define  CFG_DMIC1_IN_EN                                 (0)//dmic1输入选择
    #endif

//****************************************************************************************
//                 音频输入输出通路选择
//1.音频输入，输出可同时多路选择
//2.模拟输入选择说明：
// 1)MIC1和LINE3_R脚位复用，MIC2和LINE3_L脚位复用；内部只能选择连接到ADC1；
// 2)MIC3和LINE1_R脚位复用，MIC4和LINE1_L脚位复用；内部只能选择连接到ADC0;
// 3)若选择LINE2_L,LINE2_R做LINEIN输入，内部可选择连接到ADC0或ADC1；
//****************************************************************************************

//模拟输入通道选择
#if CFG_CHIP_ID_AP8264A || CFG_CHIP_ID_AP8264A2 || CFG_CHIP_ID_AP8264P2
#if CFG_MICIN_DIFF_EN
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC3) //AP8264系列可选择MIC1，MIC2，或者MIC3，MIC4;
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT)//对应B6，B7脚，连接到ADC1
#else
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC1) | BIT(INPUT_MIC2)//AP8264系列可选择MIC1，MIC2，或者MIC3，MIC4;
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_LINEIN1_LEFT) | BIT(INPUT_LINEIN1_RIGHT)//若MIC选择MIC1,MIC2，则LINEIN只能选择连ADC0
#endif
#endif

#if CFG_CHIP_ID_AP8248A2  || CFG_CHIP_ID_AP8248P2
#if CFG_MICIN_DIFF_EN
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC3) //AP8264系列可选择MIC1，MIC2，或者MIC3，MIC4;
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT)//对应B6，B7脚，连接到ADC1
#else
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC3) | BIT(INPUT_MIC4)//AP8248系列只能选择MIC3，MIC4，连接到ADC0
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_LINEIN2_LEFT) | BIT(INPUT_LINEIN2_RIGHT)//AP8248系列只能选择LINE2，连接到ADC1
#endif
#endif

#if CFG_CHIP_ID_AP8224B2 || CFG_CHIP_ID_AP8224C2 || CFG_CHIP_ID_AP8224P2 || CFG_CHIP_ID_AP8220A1
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC4)//AP822X系列只能选择MIC4，连接到ADC0
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT)//AP822X系列对应B6，B7脚，连接到ADC1
#endif

#if CFG_CHIP_ID_AP8232A || CFG_CHIP_ID_AP8232A2
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC3)//AP8232A系列只能选择MIC3，连接到ADC0
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_LINEIN2_LEFT) | BIT(INPUT_LINEIN2_RIGHT)//AP8232A系列,连接到ADC1
#endif

#if CFG_CHIP_ID_AP8232C2
#define  AUDIO_CH_MIC				                    BIT(INPUT_MIC3) | BIT(INPUT_MIC4)//AP8232C系列只能选择MIC3，MIC4，连接到ADC0
#define  AUDIO_CH_LINEIN 			                    BIT(INPUT_FMIN_LEFT) | BIT(INPUT_FMIN_RIGHT)//AP8232C系列,连接到ADC1
#endif

//2路ADC 单声道/立体声模式选择配置
#define  CFG_ADC_LINE_CHANNEL_NUM						 (2)//1: MONO,  2: STEREO, other illegal!!!
#define  CFG_ADC_MIC_CHANNEL_NUM						 (2)//1: MONO,  2: STEREO, other illegal!!!

//DAC输出通路选择配置
#define  CFG_DAC0_EN                        			 (1)//1:打开DAC0立体声输出；0:关闭DAC0立体声输出
#if CFG_DAC_DIRECT_DRV_EP
#define  CFG_DAC1_EN									 (0)//1:打开DAC1单声道输出；0:关闭DAC1单声道输出
#else
#define  CFG_DAC1_EN									 (1)//1:打开DAC1单声道输出；0:关闭DAC1单声道输出
#endif

//I2S0输入输出使能选择
#define  CFG_I2S0_IN_EN                    				 (0)
#define  CFG_I2S0_OUT_EN                    			 (0)
#define  I2S0_GROUP                                      (0)//0 = (GPIOA0~A4)  1= (GPIOA24~A28)
#define  CFG_I2S0_SLAVE_MODE                             (0)//master = 0   slave = 1
#define  CFG_I2S0_RESAMPLE_EN                         	 (0)//打开此宏定义，支持I2S0_IN输入音源的重采样功能(master模式下不需要打开)
#define  CFG_I2S0_OUT_SOFT_MICRO_ADJUST_EN               (0)//采样率软件微调功能选择，其他音源需要的话，可参照此做法
#define  CFG_I2S0_SRA_EN                                 (0)//仅作为I2S0从机的采样率微调不和转采样关联
//I2S1输入输出使能选择
#define  CFG_I2S1_IN_EN                     			 (0)
#define  CFG_I2S1_OUT_EN                    			 (0)
#define  CFG_I2S1_SLAVE_MODE                             (0)//master = 0   slave = 1 (GPIOA8~A12)
#define  CFG_I2S1_RESAMPLE_EN                         	 (0) //打开此宏定义，支持I2S1_IN输入音源的重采样功能(master模式下不需要打开)

//I2S0和I2S1的lrclk和bclk采样内部link，减少2个GPIO的复用
//注意:此种应用需要有1路I2S配置为master,其余必须配置为slave
#define CFG_I2S0_I2S1_BINDING_CLK_EN                     (0)

//光纤，同轴，HDMI功能相关配置参数
#define CFG_OPTICAL_EN                                   (0)//光纤功能选择 
#define CFG_COAXIAL_EN                                   (0)//同轴功能选择
#define CFG_HDMI_IN_EN                                   (0)//HDMI功能选择                                     

    #define  CFG_SPDIF_IO_DEFAULT						     (SPDIF_ANA_INPUT_A28)
	
    #if CFG_OPTICAL_EN
	//SPDIF输入输出使能选择
    //注意：1.SPDIF IN或SPDIF OUT只能2选1，硬件上不支持同时打开！！
    //      2.若选择SPDIF_OUT,音源输入默认支持模拟输入或I2S_IN;
    //      3.若同时选择SPDIF_OUT和USB AUDIO，则系统采样率只支持48K!!
    //      4.AudioMusic_ChannelSet要调用；
	#define  CFG_SPDIF_IN_EN								 (1)
	#define  CFG_SPDIF_OUT_EN								 (0)
	#if CFG_SPDIF_IN_EN&&CFG_SPDIF_OUT_EN
	#error "only TX,or Rx!!!!!!!"
	#endif
	
	#define  CFG_SPDIF_IO_OPTICAL						     (SPDIF_ANA_INPUT_A28)////0=A25(in),1=A28(in),2=A26(in),3=A27(in/out),
	#endif

	#if CFG_COAXIAL_EN
	//SPDIF输入输出使能选择
    //注意：1.SPDIF IN或SPDIF OUT只能2选1，硬件上不支持同时打开！！
    //      2.若选择SPDIF_OUT,音源输入默认支持模拟输入或I2S_IN;
    //      3.若同时选择SPDIF_OUT和USB AUDIO，则系统采样率只支持48K!!
    //      4.AudioMusic_ChannelSet要调用；
	#define  CFG_SPDIF_IN_EN								 (1)
	#define  CFG_SPDIF_OUT_EN								 (0)
	#if CFG_SPDIF_IN_EN&&CFG_SPDIF_OUT_EN
	#error "only TX,or Rx!!!!!!!"
	#endif
	
    //同轴对应的SPDIF接口定义
	#define  CFG_SPDIF_IO_COAXIAL						     (SPDIF_ANA_INPUT_A25)////0=A25(in),1=A28(in),2=A26(in),3=A27(in/out),
	#endif
    
    #if CFG_HDMI_IN_EN
    #include "cec.h"
	//SPDIF输入输出使能选择
    //注意：1.SPDIF IN或SPDIF OUT只能2选1，硬件上不支持同时打开！！
    //      2.若选择SPDIF_OUT,音源输入默认支持模拟输入或I2S_IN;
    //      3.若同时选择SPDIF_OUT和USB AUDIO，则系统采样率只支持48K!!
    //      4.AudioMusic_ChannelSet要调用；
	#define  CFG_SPDIF_IN_EN								 (1)
	#define  CFG_SPDIF_OUT_EN								 (0)
	#if CFG_SPDIF_IN_EN&&CFG_SPDIF_OUT_EN
	#error "only TX,or Rx!!!!!!!"
	#endif

    //SPDIF接口定义
	#define  CFG_SPDIF_IO_HDMI                               (SPDIF_ANA_INPUT_A26)////0=A25(in),1=A28(in),2=A26(in),3=A27(in/out),

    /**CEC**/  //timer3使用rc时钟
    #define	TIMER3_PWC_DATA_ADDR			(0x4002F034)
    #define TIMER3_PWM_DUTY_ADDR			(0x4002F024)

    #define HDMI_CEC_CLK_MODE				RC_CLK_MODE
    #define HDMI_CEC_IO_TYPE				IO_TYPE_A
    #define HDMI_CEC_IO_INDEX				27
	#define HDMI_CEC_RECV_IO	            TIMER3_PWC_A23_A27_B0_B2
	#define HDMI_CEC_RECV_IO_PIN	    	(1)
	#define HDMI_CEC_SEND_IO	            TIMER3_PWM_A23_A27_B0_B2
	#define HDMI_CEC_SEND_IO_PIN			(1)
    #define HDMI_CEC_RECV_DATA_ADDR	    	TIMER3_PWC_DATA_ADDR
    #define HDMI_CEC_SEND_DATA_ADDR         TIMER3_PWM_DUTY_ADDR


    #define HDMI_CEC_WAKEUP_SOURCE			WAKEUP_GPIOA27



    #define HDMI_CEC_RECV_TIMER_ID	        TIMER3
    #define HDMI_CEC_RECV_DMA_ID	        PERIPHERAL_ID_TIMER3
    #define HDMI_CEC_RECV_DMA_ADDR	        TIMER3_PWC_DATA_ADDR

    #define HDMI_CEC_SEND_TIMER_ID	        TIMER3
    #define HDMI_CEC_SEND_DMA_ID	        PERIPHERAL_ID_TIMER3
    #define HDMI_CEC_SEND_DMA_ADDR	        TIMER3_PWM_DUTY_ADDR

    #define HDMI_CEC_ARBITRATION_TIMER_ID   TIMER5
    #define HDMI_CEC_ARBITRATION_TIMER_IRQ  Timer5_IRQn
    #define HDMI_CEC_ARBITRATION_TIMER_FUNC Timer5Interrupt

   /**HPD**/
   #define HDMI_HPD_CHECK_STATUS_IO	   	GPIO_A_IN
   #define HDMI_HPD_CHECK_INI_IO		   	GPIO_A_INT
   #define HDMI_HPD_CHECK_STATUS_IO_PIN   	GPIOA8
   #define HDMI_HPD_CHECK_IO_INIT()	   	GPIO_RegOneBitClear(GPIO_A_PU, GPIOA8),\
									   	GPIO_RegOneBitSet(GPIO_A_PD, GPIOA8),\
									   	GPIO_RegOneBitClear(GPIO_A_OE, GPIOA8),\
									   	GPIO_RegOneBitSet(GPIO_A_IE, GPIOA8),\
									   	GPIO_INTEnable(GPIO_A_INT, GPIOA8, GPIO_EDGE_TRIGGER),\
									   	GPIO_INTFlagClear(GPIO_A_INT, GPIOA8)

/**DDC**/
#define DDC_USE_SW_I2C
#ifdef DDC_USE_SW_I2C
	#define DDCSdaPortSel               PORT_A
	#define DDCSclPortSel               PORT_A
	#define SdaInde                     (2)
    #define SclInde                     (3)
	#else
	#define HDMI_DDC_DATA_IO_INIT()		   GPIO_RegOneBitSet(GPIO_B_PU, GPIOB3),\
							   			   GPIO_RegOneBitClear(GPIO_B_PD, GPIOB3)
	#define HDMI_DDC_CLK_IO_INIT()		   GPIO_RegOneBitSet(GPIO_B_PU, GPIOB2),\
							               GPIO_RegOneBitClear(GPIO_B_PD, GPIOB2)
	#define HDMI_DDC_IO_PIN				   I2C_PORT_B2_B3
    #endif

    #endif
	
    #if !CFG_OPTICAL_EN && !CFG_COAXIAL_EN && !CFG_HDMI_IN_EN
	#define  CFG_SPDIF_IN_EN								 (0)
	#define  CFG_SPDIF_OUT_EN								 (0)
	#endif

//USB OTG功能选择
#define  CFG_USB_EN                      			     (1)
#define  CFG_USB_MODE                			         AUDIO_HID
#define  CFG_USB_OUT_STEREO_EN                           (1)//是否支持USB立体声数据上传    1=支持  0=不支持
#define  CFG_USB_RESAMPLE_EN                             (1)//是否要求支持USB上传/下传音频转采样    1=支持  0=不支持
#define  CFG_SUPPORT_USB_VOLUME_SET        			     (1)//是否接受上位机音量控制    1=支持  0=不支持
#define  CFG_USB_HW_MICRO_ADJUST                         (1)//硬件采样率微调功能选择（目前只针对USB AUDIO/MIC音频流做处理）
	#define  DEVICE_PRDUCT_STRING   		             "MV-AP82x Audio Effect Debug";   //USB设备名称(max length: 32bytes)
	#define  DEVICE_STRING_MANU                          "MV-SILICON"                     //USB制造商名称(max length: 32bytes)
		    

//提示音音源功能选择
#define  CFG_REMINDSOUND_EN               				(1)//目前支持MP3格式
    #if CFG_REMINDSOUND_EN
	#define  CFG_REMINDSOUND_VOLUME                      (25)//提示音音量级别，最大值是32 定义为0时，表明由调音参数决定
	#define  CFG_REMIND_MIX_AUDIO_EN                     (1)//1:提示音解码数据和音频数据mix后再输出;0:单独提示音阻塞式输出
	#define  CFG_FLASH_PLAY_ONESONG_FLOW_EN			     (0) //flash单曲连续无缝播放 
    #endif

#define CFG_BEEP_EN                                      (0)
	
//****************************************************************************************
//				   spi flash参数存储地址设置
//注意：设置存贮信息地址，同样的在init_default.c void stub(void) 中及\Karaoke_DSP_SDK\tools\script\gener_remind_bin
//要同样更新相关的地址
//****************************************************************************************
#define  CFG_REMINDSOUND_ADDR                            0xD0000   //0xB0 constant data @ 0x8C
#define  CFG_REMINDSOUND_FIXED_ADDR                      0x1A0000   //0xB0 constant data @ 0x8C
#define  CFG_BACKUP_CFG_2_FLASH_ADDR                     0x1d0000  //0xB4 user data
#define  CFG_EFFECT_PARAME_FLASH_ADDR   			     0x1E0000  //0xD8 audio effect data

//****************************************************************************************
//                 断点记忆功能配置        
//****************************************************************************************
#define CFG_FUNC_BREAKPOINT_EN                          (0)                 
#if CFG_FUNC_BREAKPOINT_EN
	#define BP_PART_SAVE_TO_NVM			    // 断点信息保存到NVM
	#define BP_SAVE_TO_FLASH			    // 断电信息保存到Flash
#endif	

//****************************************************************************************
//					升级功能配置
//****************************************************************************************
#define  CFG_UPGRADE_PC_EN                              (1)//pc端升级功能 (配合AP82XX_PC_Tool工具)
#define  CFG_UPGRADE_UDISK_EN                           (0)//U盘升级功能 

//****************************************************************************************
//                 按键功能配置        
//****************************************************************************************
#define  CFG_ADC_KEY_EN                     			(0)//ADC KEY宏开关

	#define  ADCKEY_1_MAP                                    (ADC2_GPIOA23 )
	#define  ADCKEY_2_MAP                                    (ADC8_GPIOA29)
	#define  ADCKEY_CHANNEL_MAP                              (ADCKEY_1_MAP | ADCKEY_2_MAP)
	
#define  CFG_GPIO_KEY_EN                    			(0)//GPIO KEY宏开关
    #if CFG_GPIO_KEY_EN
    #define  CFG_SOFT_POWER_KEY_EN                          (1)//外围硬件自锁式软开关宏开关,开机后，做普通GPIO KEY0使用；    
    #define  CFG_GPIO_KEY1_EN                               (0)//GPIO KEY1使能
    #define  CFG_GPIO_KEY2_EN                               (0)//GPIO KEY2使能                                 
    #else
    #define  CFG_SOFT_POWER_KEY_EN                       (0)//外围硬件自锁式软开关宏开关
    #endif
		
#define  CFG_IR_KEY_EN                    			     (0)//遥控器 KEY宏开关
// 注意	
//选择TIMER3_PWC_A23_A27_B0_B2(IR_A23,IR_A27,IR_B0,IR_B2)需要在DmaChannelMap中使能打开TIMER3的DMA；
//选择TIMER4_PWC_A24_A28_B1_B3(IR_A24,IR_A28,IR_B1,IR_B3)同样要打开TIMER4的DMA	   
    #if CFG_IR_KEY_EN
	#define  IR_A23 0
	#define  IR_A27 1
	#define  IR_B0  2
	#define  IR_B2  3
		
	#define  IR_A24 4
	#define  IR_A28 5
	#define  IR_B1  6
	#define  IR_B3  7

	#define  IR_PIN                                          (IR_A24)//IR 输入口选择(默认GPIO_A23做IR输入口)
    #endif

#define  CFG_CODE_KEY_EN                    			(0)//编码器 KEY宏开关
    #define CFG_INT_MODE_EN                                  (0)//1:中断方式处理；0:扫描方式处理
	#define  CFG_CODE_KEY1P_BANK                			 'A'
	#define  CFG_CODE_KEY1P_PIN								 (19)
	#define  CFG_CODE_KEY1N_BANK							 'B'
	#define  CFG_CODE_KEY1N_PIN                 			 (20)

#define  CFG_UART_KEY_EN                                (0)//上位机串口按键功能开关

#define  CFG_ADC_LEVEL_KEY_EN     		      			(1)//电位器 KEY宏开关
	#define  ADCLEVL_CHANNEL_MAP                            (ADC5_GPIOA26|ADC6_GPIOA27)//选择GPIOA24，GPIOA27口做2路ADC电位器
    #define  MAX_ADCLEVL_STEP                               32
	
#define  CFG_POWER_KEY_EN                   			(0)//PowerKey功能，NVM存储，低功耗RTC等
	#define  CFG_POWER_KEY_MODE                 			 (POWERKEY_MODE_PUSH_BUTTON)     
	#define  CFG_POWER_KEY_SWITCH_TIME          			 (2000)  //软开关建议CFG_POWER_KEY_SWITCH_TIME: 2000；硬开关建议CFG_POWER_KEY_SWITCH_TIME < 100,可以配置为8

//****************************************************************************************
//                 深度休眠功能配置   
//注意事项:
//1.至少一个唤醒源,Source(通道) 不可重复,唤醒IO和功能IO配置需一致。 参见:deepsleep.c
//****************************************************************************************
#define  CFG_DEEPSLEEP_EN                                (0)

	/*红外按键唤醒,注意CFG_PARA_WAKEUP_GPIO_IR和 唤醒键IR_KEY_POWER设置*/
    //	#define CFG_PARA_WAKEUP_SOURCE_IR 		WAKEUP_SOURCE0_GPIO 

	/*ADCKey唤醒 配合CFG_PARA_WAKEUP_GPIO_ADCKEY 唤醒键ADCKEYWAKEUP设置及其电平*/
	//#define CFG_PARA_WAKEUP_SOURCE_ADCKEY	    WAKEUP_SOURCE1_GPIO//
	#if CFG_HDMI_IN_EN
    #define CFG_PARA_WAKEUP_SOURCE_CEC		WAKEUP_SOURCE2_GPIO//HDMI专用，CFG_PARA_WAKEUP_GPIO_CEC
    #endif
	
	//#define CFG_PARA_WAKEUP_SOURCE_RTC		    WAKEUP_SOURCE6_RTC//
	
	/*注意:RTC唤醒默认是延时唤醒，影响rtc模式已设置的闹钟；如需指定时刻唤醒功能，请屏蔽下一行，在rtcmode设置闹钟。*/
    //		#define CFG_PARA_WAKEUP_TIME_RTC	60//睡眠时长 秒	-

    #if defined(CFG_PARA_WAKEUP_SOURCE_IR)
    #define CFG_PARA_WAKEUP_GPIO_IR				WAKEUP_GPIOA24 
    #endif
    #if defined( CFG_PARA_WAKEUP_SOURCE_ADCKEY) && (ADCKEY_1_MAP == ADC2_GPIOA23)
	#define CFG_PARA_WAKEUP_GPIO_ADCKEY         WAKEUP_GPIOA23 
    #endif
    #if defined(CFG_PARA_WAKEUP_SOURCE_CEC) && (HDMI_CEC_RECV_IO == TIMER3_PWC_A23_A27_B0_B2)
	#define CFG_PARA_WAKEUP_GPIO_CEC		    HDMI_CEC_PIN
    #endif

//****************************************************************************************
//                 POWER MONITOR功能配置
//
// 定义电能监视(适用于带电池系统)的功能宏和选项宏
// 电能监视包括，电池电压检测及低电压后的系统行为以及充电指示等
// 电池电压检测，是指LDOIN输入端的电压检测功能(电池系统一般都是电池直接给LDOIN管脚供电)
// 该功能宏打开后，默认包含电池电压检测功能，有关电池电压检测的其它可定义参数，请详见power_management.c文件
//****************************************************************************************
#define  CFG_POWER_MONITOR_EN                           (0)
	#define  CFG_CHARGER_DETECT_EN                          (0)//打开该宏定义，支持GPIO检测充电设备插入功能
	#define  CFG_EXTERN_BATTERY_EN                          (0)//ADC口的方式检测电量
	#define  CFG_BATTERY_PORT                               ADC10_GPIOA31//选择GPIOA31做ADC电量检测

	
//****************************************************************************************
//				   LED显示功能配置
//此功能演示了普通GPIO直驱LED相关显示的例程
//****************************************************************************************
#define  CFG_LED_EN                                     (0)


//****************************************************************************************
//				   DAC音量调节淡入淡出选择设置
//****************************************************************************************
#define  CFG_DAC_VOL_FADE_EN                            (0)

//****************************************************************************************
//				   耳机插拔检测功能选择设置
//****************************************************************************************
#define  CFG_DETECT_PHONE_EN                            (0)


//****************************************************************************************
//				   MIC插拔检测功能选择设置
//****************************************************************************************
#define  CFG_DETECT_MIC_EN                              (1)


//****************************************************************************************
//				   3线，4线耳机类型检测功能选择设置
//****************************************************************************************
#define  CFG_DETECT_MIC_SEG_EN                          (0)


//****************************************************************************************
//				   在线调音参数下载功能选择设置
//注意:CFG_OVER_FREQ_FOR_PRO_VER若功能开启后，适用超频版芯片，可运行PRO算法版本；受限于RAM资源，
//在线调音参数下载功能不支持，需要关闭!!!!
//****************************************************************************************
#define  CFG_DEBUG_EFFECT_EN                            (0)//1：调试参数保存到SPI FLASH中去;0:调音工具需要导出data.c文件，并替换实现参数更新
	#if CFG_OVER_FREQ_FOR_PRO_VER && CFG_DEBUG_EFFECT_EN
	#define  CFG_DEBUG_EFFECT_EN                            (0)
	#endif
	
//****************************************************************************************
//				   闪避功能选择设置
//注:若需要完善移频开启后的啾啾干扰声问题，需要开启此功能(利用MIC信号检测接口处理)
//****************************************************************************************
#define  CFG_SHUNNING_EN                                (0)

	#define SHNNIN_VALID_DATA                            500  ////MIC音量阈值
	#define SHNNIN_STEP                                     256  /////单次调节的步数
    #define SHNNIN_THRESHOLD                             SHNNIN_STEP*2  ////threshold
    #define SHNNIN_VOL_RECOVER_TIME                      50////伴奏音量恢复时长：100*20ms = 2s
    #define SHNNIN_UP_DLY                                3/////音量上升时间
    #define SHNNIN_DOWN_DLY                              1/////音量下降时间

//****************************************************************************************
//				   DMA直推GPIO方式模拟PWM配置例程
//注:
//  1.提供的例程中，一个脉冲周期是2US，一个GPIO波形周期是20US;
//  2.此种方式模拟PWM，只能选择A口或B口中的GPIO;
//****************************************************************************************
#define CFG_DMA_GPIO_SIMULATE_PWM_EN                    (0)

//****************************************************************************************
//				   硬件PWM配置例程
//****************************************************************************************
#define CFG_HW_PWM_EN                                   (0)

	#define GPIO_R_PWM     GPIO_INDEX26  //GPIOA26
	#define GPIO_G_PWM     GPIO_INDEX28  //GPIOA28
	#define GPIO_B_PWM     GPIO_INDEX30  //GPIOA30

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__USER_CONFIG_H__
