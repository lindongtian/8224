//otg_device_standard_request.h

#ifndef __OTG_DEVICE_STANDARD_H__
#define	__OTG_DEVICE_STANDARD_H__

#ifdef __cplusplus
extern "C"{
#endif // __cplusplus 

#include "type.h"

#define USB_DT_DEVICE					1
#define USB_DT_CONFIG					2
#define USB_DT_STRING					3
#define USB_DT_INTERFACE				4
#define USB_DT_ENDPOINT					5
#define USB_DT_DEVICE_QUALIFIER			6
#define USB_HID_REPORT					0x22

#define USB_REQ_GET_STATUS				0
#define USB_REQ_CLEAR_FEATURE			1
#define USB_REQ_SET_FEATURE				3
#define USB_REQ_SET_ADDRESS				5
#define USB_REQ_GET_DESCRIPTOR			6
#define USB_REQ_SET_DESCRIPTOR			7
#define USB_REQ_GET_CONFIGURATION		8
#define USB_REQ_SET_CONFIGURATION		9
#define USB_REQ_GET_INTERFACE			10
#define USB_REQ_SET_INTERFACE			11
#define USB_REQ_SYNCH_FRAME				12


// Max packet size. Fixed, user should not modify.
#define	DEVICE_FS_CONTROL_MPS		64
#define	DEVICE_FS_INT_IN_MPS		64
#define	DEVICE_FS_BULK_IN_MPS		64
#define	DEVICE_FS_BULK_OUT_MPS		64
#define	DEVICE_FS_ISO_IN_BPS		256//不超过DEVICE_FS_ISO_IN_MPS
#define	DEVICE_FS_ISO_OUT_BPS		288//192
#define	DEVICE_FS_ISO_OUT_MPS_VB	768//192


// Endpoint number. Fixed, user should not modify.
#define	DEVICE_CONTROL_EP			0x00
#define	DEVICE_INT_IN_EP			0x81
#define	DEVICE_INT_IN_EP1			0x82
#define	DEVICE_INT_OUT_EP1			0x03
#define	DEVICE_BULK_IN_EP			0x82
#define	DEVICE_BULK_OUT_EP			0x03
#define	DEVICE_ISO_IN_EP			0x84
#define	DEVICE_ISO_OUT_EP			0x05

#define MSC_INTERFACE_NUM			0
#define AUDIO_ATL_INTERFACE_NUM		1
#define AUDIO_SRM_OUT_INTERFACE_NUM	2
#define AUDIO_SRM_IN_INTERFACE_NUM	3
#define HID_CTL_INTERFACE_NUM		4
#define HID_DATA_INTERFACE_NUM		5

#define READER						0//读卡器
#define AUDIO						1//声卡
#define HID							2//HID数据传输
#define READER_ADUIO				3//读卡器 & 声卡
#define READER_HID					4//读卡器 & HID数据传输
#define AUDIO_HID					5//声卡 & HID数据传输
#define READER_AUDIO_HID			6//读卡器 & 声卡& HID数据传输
#define AUDIO_HID_KEY				7//USB MIC上传 & USB标准键盘
#define AUDIO_ONLY_MIC				8//USB MIC上传
#define AUDIO_HID_REMOTE			9//声卡 & HID数据传输 & USB菜单遥控
#define AUDIO_GAME_HEADSET			10//USB头戴式耳机
#define AUDIO_SURROUND_7            11//7.1CH
#define AUDIO_ONLY_AUDIO            12//仅下传数据

#define UNKNOW_INTERFACE_NUM		0xFF


void OTG_DeviceModeSel(uint8_t Mode,uint16_t UsbVid,uint16_t UsbPid);
void OTG_DeviceRequestProcess(void);


#ifdef __cplusplus
}
#endif // __cplusplus 

#endif //__OTG_DEVICE_STANDARD_H__

