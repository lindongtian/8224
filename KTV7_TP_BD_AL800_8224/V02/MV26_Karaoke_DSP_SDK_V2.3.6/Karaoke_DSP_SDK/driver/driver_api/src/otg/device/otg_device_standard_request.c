/**
 *****************************************************************************
 * @file     device_stor_audio_request.c
 * @author   owen
 * @version  V1.0.0
 * @date     7-September-2015
 * @brief    device audio and mass-storage module driver interface
 *****************************************************************************
 * @attention
 *
 * <h2><center>&copy; COPYRIGHT 2013 MVSilicon </center></h2>
 */

#include <string.h>
#include "type.h"
#include "debug.h"
#include "user_config.h"
#include "otg_device_hcd.h"
#include "otg_device_standard_request.h"
#include "otg_device_descriptor.h"
#include "otg_device_audio.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "sys_gpio.h"
#include "timeout.h"
#if CFG_USB_EN
void HIDUsb_Tx(uint8_t *buf,uint16_t len);
void HIDUsb_Rx(uint8_t *buf,uint16_t len);
void AudioDAC_ClearBuff(void);
uint8_t *hid_buf;
uint8_t *hid_send;
extern uint16_t usb_mic_sample_rate;
extern uint8_t hid_rx_buf[256];
extern uint8_t hid_tx_buf[256];
void hid_recive_data(void);
void hid_send_data(void);
void hid_key_send_data(char chr);
void hid_remote_send_data(uint8_t chr);////for usb ir
void GetInputReport_for_hid_ctl_interface(void);
const uint8_t RemoteReportDescriptor[100];
uint8_t const DeviceQualifier[10] = {10,6,0x10,0x01,0,0,0,64,1,0};
extern void OnDeviceAudioRcvIsoPacket(void);
extern void OnDeviceAudioSendIsoPacket(void);

extern void OTG_DeviceAudioRequest(void);

uint8_t DeviceString_LangID[] = {0x04, 0x03, 0x09, 0x04};

uint8_t Setup[8];
uint8_t Request[256];
extern uint32_t usb_device_run;

uint8_t *ConfigDescriptor;
uint8_t *InterfaceNum;
char *gDeviceProductString ="mvsiicon 026 usb audio";		//max length: 32bytes
char *gDeviceString_Manu ="MVSILICON";		//max length: 32bytes
char *gDeviceString_SerialNumber ="20151012";//max length: 32bytes
uint8_t *gDeviceString_Index;
uint8_t  OTG_DeviceAddressValid(void);
void OTG_DeviceAddressSetEp(uint8_t Address);

void OTG_DeviceModeSel(uint8_t Mode,uint16_t UsbVid,uint16_t UsbPid)
{
    hid_buf             = &hid_rx_buf[0];
	hid_send            = &hid_tx_buf[0];
	
	DeviceDescriptor[8] = UsbVid;
	DeviceDescriptor[9] = UsbVid>>8;
	DeviceDescriptor[10] = UsbPid;
	DeviceDescriptor[11] = UsbPid>>8;
	ConfigDescriptor = (uint8_t *)ConfigDescriptorTab[Mode];
	InterfaceNum = (uint8_t *)InterFaceNumTab[Mode];
	
}

/**
 * @brief  发送控制传输命令的应答数据
 * @param  Resp 应答数据
 * @param  n 应答数据长度，1 or 2
 * @return NONE
 */
void OTG_DeviceSendResp(uint16_t Resp, uint8_t n)
{
	Resp = CpuToLe16(Resp);
	OTG_DeviceControlSend((uint8_t*)&Resp, n,3);
}

/**
 * @brief  处理获取描述符命令
 * @param  NONE
 * @return NONE
 */
void OTG_DeviceGetDescriptor(void)
{
	uint8_t 	StringBuf[32 * 2 + 2];
	uint8_t*	UsbSendPtr = 0;
	uint16_t	Len = 0;
	switch(Setup[3])
	{
		case USB_DT_DEVICE:
			UsbSendPtr = (uint8_t*)DeviceDescriptor;
			Len = sizeof(DeviceDescriptor);
			break;

		case USB_DT_CONFIG:
			UsbSendPtr = (uint8_t*)ConfigDescriptor;
            Len = UsbSendPtr[3];
            Len = Len<<8;
            Len = Len + UsbSendPtr[2];
			break;

		case USB_DT_STRING:
			if(Setup[2] == 0)			//lang ids
			{
				UsbSendPtr = DeviceString_LangID;
				Len = UsbSendPtr[0];
				break;
			}
			else if(Setup[2] == 1)		//manu
			{
				UsbSendPtr = (uint8_t*)gDeviceString_Manu;
			}
			else if(Setup[2] == 2)		//product
			{
				UsbSendPtr = (uint8_t*)gDeviceProductString;
			}
			else if(Setup[2] == 4)		//debug effect
			{
				UsbSendPtr = gDeviceString_Index;
			}			
			else 						//serial number
			{
				UsbSendPtr = (uint8_t*)gDeviceString_SerialNumber;
			}

			for(Len = 0; Len < 32; Len++)
			{
				if(UsbSendPtr[Len] == '\0')
				{
					break;
				}
				StringBuf[2 + Len * 2 + 0] = UsbSendPtr[Len];
				StringBuf[2 + Len * 2 + 1] = 0x00;
			}

			Len = Len * 2 + 2;
			StringBuf[0] = Len;
			StringBuf[1] = 0x03;
			UsbSendPtr = StringBuf;
			break;

		case USB_DT_INTERFACE:
			//PC默认不会发送该命令
			OTG_DBG("USB_DT_INTERFACE\n");
			break;

		case USB_DT_ENDPOINT:
			//PC默认不会发送该命令
			OTG_DBG("USB_DT_ENDPOINT\n");
			break;
			
		case USB_DT_DEVICE_QUALIFIER:
			UsbSendPtr = (uint8_t*)DeviceQualifier;
			Len = 10;
			break;

		case USB_HID_REPORT:
			if(Setup[4] == InterfaceNum[HID_DATA_INTERFACE_NUM])
			{
				OTG_DBG("HID_DATA_INTERFACE_NUM REPORTR\n");
				UsbSendPtr = (uint8_t*)&HidDataReportDescriptor[0];
				Len = sizeof(HidDataReportDescriptor);
			}
			else if(Setup[4] == InterfaceNum[HID_CTL_INTERFACE_NUM])
			{
				OTG_DBG("HID_CTL_INTERFACE_NUM REPORTR\n");
				UsbSendPtr = (uint8_t*)&AudioCtrlReportDescriptor[0];
				Len = sizeof(AudioCtrlReportDescriptor);
                #if (CFG_USB_MODE == AUDIO_HID_KEY)
				UsbSendPtr = (uint8_t*)&keybordreport[0];
				Len = sizeof(keybordreport);
                #endif

                #if (CFG_USB_MODE == AUDIO_HID_REMOTE)
				UsbSendPtr = (uint8_t*)&RemoteReportDescriptor[0];
				Len = sizeof(RemoteReportDescriptor);
                #endif
			}
			else
			{
				OTG_DBG("NOT FOUND INTERFACE %d\n",Setup[4]);
			}
			break;

		default:
			OTG_DBG("UsbDeviceSendStall:100\n");
			OTG_DeviceStallSend(DEVICE_CONTROL_EP);
			return;
	}

	if(Len > (Setup[7] * 256 + Setup[6]))
	{

		Len = Setup[7] * 256 + Setup[6];
	}
	OTG_DeviceControlSend((uint8_t*)UsbSendPtr, Len,3);
}
void OTG_DeviceAudioInit();
//extern uint32_t SpeakerRun;
void OTG_DeviceStandardRequest()
{
	uint8_t Resp[8];
	switch(Setup[1])
	{
		case USB_REQ_GET_STATUS:
			OTG_DBG("GetStatus\n");
			//用于获取USB设备接口端点的状态
			Resp[0] = 0x00;
			Resp[1] = 0x00;
			OTG_DeviceControlSend((uint8_t*)&Resp,2,10);
			break;

		case USB_REQ_CLEAR_FEATURE:
			OTG_DBG("ClearFeature\n");
			//用于清除或者禁止USB设备00,接口01,端点02,的某些特性，无数据传输
			break;

		case USB_REQ_SET_FEATURE:
			OTG_DBG("SetFeature\n");
			//用于设置或者使USB设备00,接口01,端点02,的某些特性，无数据传输
			OTG_DeviceStallSend(Setup[4]);
			break;

		case USB_REQ_SET_ADDRESS:
			OTG_DBG("SetAddress\n");
			OTG_DeviceAddressSet(Setup[2] & 0x7F);
			//OTG_DeviceAddressSetEp(Setup[2] & 0x7F);
			break;

		case USB_REQ_GET_DESCRIPTOR:
			OTG_DBG("GetDescriptor\n");
			OTG_DeviceGetDescriptor();
			break;
		
		case USB_REQ_SET_DESCRIPTOR:
			OTG_DBG("GetDescriptor\n");
			//DeviceGetDescriptor();
			break;

		case USB_REQ_GET_CONFIGURATION:
			OTG_DBG("GetConfiguration\n");
			Resp[0] = 0x01;
			//OtgDeviceControlSend(Resp, 1,3);
			OTG_DeviceControlSend((uint8_t*)&Resp, 1,3);
			break;

		case USB_REQ_SET_CONFIGURATION:
			OTG_DeviceEndpointReset(DEVICE_INT_IN_EP,TYPE_INT_IN);
			//OTG_DeviceEndpointReset(DEVICE_BULK_IN_EP,TYPE_BULK_IN);
			//OTG_DeviceEndpointReset(DEVICE_BULK_OUT_EP,TYPE_BULK_OUT);

			OTG_DeviceEndpointReset(DEVICE_INT_IN_EP1,TYPE_INT_IN);
			OTG_DeviceEndpointReset(DEVICE_INT_OUT_EP1,TYPE_INT_OUT);

			OTG_DeviceEndpointReset(DEVICE_ISO_IN_EP,TYPE_ISO_IN);
			OTG_DeviceEndpointReset(DEVICE_ISO_OUT_EP,TYPE_ISO_OUT);
			OTG_EndpointInterruptEnable(DEVICE_ISO_OUT_EP,OnDeviceAudioRcvIsoPacket);
			OTG_EndpointInterruptEnable(DEVICE_ISO_IN_EP,OnDeviceAudioSendIsoPacket);
			memset(&hid_tx_buf[0],0,200);
			if(gCtrlVars.UsbMicSampleRate == 48000)
			{
				OTG_DeviceISOSend(DEVICE_ISO_IN_EP,hid_tx_buf,192);
			}
			else
			{
				OTG_DeviceISOSend(DEVICE_ISO_IN_EP,hid_tx_buf,180);
			}

			OTG_DeviceAudioInit();
			UsbAudioMic.InitOk = 1;
			UsbAudioSpeaker.InitOk = 1;
			break;

		case USB_REQ_GET_INTERFACE:
			OTG_DBG("GetInterface\n");
			OTG_DeviceControlSend((uint8_t*)&Resp, 1,3);
			break;

		case USB_REQ_SET_INTERFACE:
			OTG_DBG("SetInterface %d\n",Setup[3]);
			if(Setup[4] == InterfaceNum[AUDIO_SRM_IN_INTERFACE_NUM])
			{
				OTG_DBG("mic %d",Setup[2]);
				UsbAudioMic.AltSet = Setup[2];
			}
			else if(Setup[4] == InterfaceNum[AUDIO_SRM_OUT_INTERFACE_NUM])
			{
				UsbAudioSpeaker.AltSet = Setup[2];
				OTG_DBG("speaker %d",Setup[2]);
			}
			else
			{
				OTG_DBG("aaaaa %d",Setup[2]);
			}
			break;

		case USB_REQ_SYNCH_FRAME:
			OTG_DBG("SYNC FRAME\n");
			break;

		default:
			OTG_DBG("UsbDeviceSendStall 006\n");
			OTG_DeviceStallSend(DEVICE_CONTROL_EP);
			break;
	}
}

uint32_t pc_upgrade = 0;
//设备类请求
void OTG_DeviceClassRequest()
{
	//CLASS 根据接口来区分命令,每个接口下可能有多个命令，也有可能没有命令，根据实际该类的协议而定
	if(Setup[4] == InterfaceNum[MSC_INTERFACE_NUM])
	{
		OTG_DBG("MSC_INTERFACE_NUM\n");
		OTG_DeviceSendResp(0x0000, 1);
	}
	else if(Setup[4] ==  InterfaceNum[AUDIO_ATL_INTERFACE_NUM])
	{
		OTG_DBG("AUDIO_ATL_INTERFACE_NUM\n");
		OTG_DeviceAudioRequest();
	}
	else if(Setup[4] == InterfaceNum[AUDIO_SRM_OUT_INTERFACE_NUM])
	{
		OTG_DBG("AUDIO_SRM_OUT_INTERFACE_NUM\n");
	}
	else if(Setup[4] == InterfaceNum[AUDIO_SRM_IN_INTERFACE_NUM])
	{
		OTG_DBG("AUDIO_SRM_IN_INTERFACE_NUM\n");
	}
	else if(Setup[4] == InterfaceNum[HID_CTL_INTERFACE_NUM])
	{
		OTG_DBG("HID_CTL_INTERFACE_NUM\n");
		GetInputReport_for_hid_ctl_interface();
	}
	else if(Setup[4] == InterfaceNum[HID_DATA_INTERFACE_NUM])
	{
        /////标准命令
		if((Setup[3] == 0x02)&&(Setup[0] == 0x21))//out
		{
			hid_recive_data();
		}
		else if((Setup[3] == 0x01)&&(Setup[0] == 0xA1))//int
		{
			hid_send_data();
		}
		#if FLASH_BOOT_EN
		else if((Setup[3] == 0x03)&&(Setup[0] == 0xA1))//GetReport (Feature Report)
		{
			if(pc_upgrade)
			{
				Setup[0] = 0x55;
				OTG_DeviceControlSend(Setup,Setup[7]*256+Setup[6],1);
				start_up_grate();
			}
			else
			{
				Setup[0] = 0;
				OTG_DeviceControlSend(Setup,Setup[7]*256+Setup[6],1);
			}
		}
		else if((Setup[3] == 0x03)&&(Setup[0] == 0x21))//SetReport (Feature Report)
		{
			pc_upgrade = 0;
			if(Request[0] == 0x55)//有CODE升级
			{
				uint8_t *p = 0x10000+0xB8;
				p = Request+1;
				if(memcmp(0x10000+0xB8,Request+1,4) != 0)//不需要升级了
				{
					pc_upgrade = 1;
				}
			}
			else if(Request[0] == 0xAA)//无code升级，无条件升级
			{
				pc_upgrade = 1;
			}
		}
		#endif
		else
		{
            OTG_DBG("Others Cmd\n");
		}		
	}
	else
	{
		OTG_DeviceAudioRequest();
	}
}


//厂商自定义数据处理。
void OTG_DeviceManufacturerRequest()
{
	//厂商自定义数据处理。
	OTG_DeviceStallSend(DEVICE_CONTROL_EP);
}


//未知命令
void OTG_DeviceOtherRequest()
{
	OTG_DBG("UsbDeviceSendStall\n");
	OTG_DeviceStallSend(DEVICE_CONTROL_EP);
}

#include "flash_boot.h"
/**
 * @brief  处理PC发来的控制命令
 * @param  NONE
 * @return NONE
 */
void OTG_DeviceRequestProcess(void)
{
	uint8_t BusEvent = OTG_DeviceBusEventGet();
	uint32_t DataLeng;
	uint8_t ReqType;

	if(OTG_DeviceAddressValid()) return;

	if(BusEvent & 0x04)
	{
	 // OTG_DeviceAddressSet(0);
	  OTG_DeviceAddressSetEp(0);
	  UsbAudioMic.InitOk = 0;
	  UsbAudioSpeaker.InitOk = 0;
	  gCtrlVars.usb_android = 0;
	}

	if(OTG_DeviceSetupReceive(Setup, 8, &DataLeng) != DEVICE_NONE_ERR)
	{
		return;
	}
	//判断方向
	//如果是out 需要尽快接受数据,然后处理数据
	//如果是in，需要先准备数据，然后发送数据
	if((Setup[0]&0x80) == 0)//out
	{
		uint32_t temp=0;
		temp = Setup[7]*256 + Setup[6];
		if(temp)
		{
			int i;
			for(i=0;i<temp/64;i++)
			{
				OTG_DeviceControlReceive(Request+i*64,64,&DataLeng,10);
			}
			if(temp%64)
			{
				OTG_DeviceControlReceive(Request+i*64,temp%64,&DataLeng,10);
			}
		}
	}
	ReqType = (Setup[0]&0x60)>>5;
	switch(ReqType)
	{
		case 0:
			//标准请求
			OTG_DeviceStandardRequest();
			break;

		case 1:
			//类请求
			OTG_DeviceClassRequest();
			break;

		case 2:
			//厂商请求
			OTG_DeviceManufacturerRequest();
			break;

		case 3:
			//其他请求
			OTG_DeviceOtherRequest();
			break;			
	}
}

void HIDUsb_Tx(uint8_t *buf,uint16_t len)
{
#if CFG_COMMUNICATION_BY_USB

     memset(hid_send,0,256);
	 
     memcpy(hid_send, buf, 256);
	 
#endif	 
}


void hid_recive_data(void)
{
	uint32_t len, i;

//	memset(hid_buf, 0, 256);
//	for(i=0;i<256/64;i++)
//	{
//		OTG_DeviceControlReceive(hid_buf+i*64,64,&len,6);
//	}
//	DBG("hid_recive_data:%02X %02X%02X%02X%02X%02X%02X%02X\n",Request[0],Request[1],Request[2],Request[3],Request[4],Request[5],Request[6],Request[7]);
	memcpy(hid_buf,Request,256);
#if CFG_COMMUNICATION_BY_USB
	HIDUsb_Rx(hid_buf,256);
#endif
}


void hid_send_data(void)
{
//	DBG("hid_send_data:%02X %02X%02X%02X%02X%02X%02X%02X\n",hid_send[0],hid_send[1],hid_send[2],hid_send[3],hid_send[4],hid_send[5],hid_send[6],hid_send[7]);
	OTG_DeviceControlSend(hid_send,256,6);
}

uint8_t KeyBoradCmdTab[9]={0,0,0,0,0,0,0,0,0};
void hid_key_send_data(char chr)////for usb keybroad
{
    #if (CFG_USB_MODE == AUDIO_HID_KEY)

    uint16_t i;
    for(i = 0; i < sizeof(KeyBoradCmdTab); i++)
	{
    	KeyBoradCmdTab[i] = 0x00;
	}

    KeyBoradCmdTab[5] = chr;

	OTG_DeviceInterruptSend(0x01,&KeyBoradCmdTab[0],8,4);

    for(i = 0; i < sizeof(KeyBoradCmdTab); i++)
	{
    	KeyBoradCmdTab[i] = 0x00;
	}

	OTG_DeviceInterruptSend(0x01,&KeyBoradCmdTab[0],8,4);

    #endif

}

void hid_remote_send_data(uint8_t chr)////for usb ir
{

    #if (CFG_USB_MODE == AUDIO_HID_REMOTE)

    uint16_t i;
    //KeyBoradCmdTab[0]-numbrie 0~10
	//KeyBoradCmdTab[1]-menu    opt
    for(i = 0; i < 2; i++)
	{
    	KeyBoradCmdTab[i] = 0x00;
	}
    if(chr < 64)
    {
        KeyBoradCmdTab[1] = chr;
    }
    else
    {
    	KeyBoradCmdTab[0] = chr;
    }

	OTG_DeviceInterruptSend(0x01,&KeyBoradCmdTab[0],2,4);

    for(i = 0; i < 2; i++)
	{
    	KeyBoradCmdTab[i] = 0x00;
	}

	OTG_DeviceInterruptSend(0x01,&KeyBoradCmdTab[0],2,4);

    #endif

}

void GetInputReport_for_hid_ctl_interface(void)//HID_CTL_INTERFACE_NUM
{
	//A1 01 00 01 02 00 04 00
	//A1 01 00 01 03 00 01 00    ////如果存在HID，安桌必须回报告//////
    //A1 01 00 01 03 00 01 00	///判断是否Android手机 "

	uint16_t len;
    uint16_t i;

    for(i = 0; i < sizeof(KeyBoradCmdTab); i++)
	{
    	KeyBoradCmdTab[i] = 0x00;
    }

	len = Setup[6];

    if( (Setup[0] == 0xA1) && (Setup[1] == 0x01) )////获取报郜
	{
		if( (Setup[2]==0x00) && (Setup[3]==0x01) )////报表ID，输入报表
		{
			OTG_DeviceControlSend(&KeyBoradCmdTab[0], len,2);
			gCtrlVars.usb_android = 1;
		}
	}
}

uint8_t USB_DeviceAddr=0;
uint8_t USB_DeviceAddr_Ok=0;
TIMER UsbTimer;

void OTG_DeviceAddressSetEp(uint8_t Address)
{
	TimeOutSet(&UsbTimer, 5);
	USB_DeviceAddr = Address;
	USB_DeviceAddr_Ok = 1;

}

uint8_t OTG_DeviceAddressValid(void)
{

	if(USB_DeviceAddr_Ok==0) return 0;

	//等待HOST发来的SET_ADDRESS命令本身执行完毕后，再改变自身的设备地址
    if ( (*(volatile unsigned char*)(0x40000312)) & 0x10 == 0x10)
	{
		(*(volatile unsigned char*)(0x40000300)) = USB_DeviceAddr&0x7F;
		USB_DeviceAddr_Ok = 0;
		return 0;
	}

    if(!IsTimeOut(&UsbTimer))
    {
    	return 1;
    }
    else
    {
    	USB_DeviceAddr_Ok = 0;
        return 0;
    }
}

#endif /////end of if CFG_USB_EN
