/**
 *****************************************************************************
 * @file     otg_device_audio.h
 * @author   Owen
 * @version  V1.0.0
 * @date     24-June-2015
 * @brief    audio device interface
 *****************************************************************************
 * @attention
 *
 * <h2><center>&copy; COPYRIGHT 2013 MVSilicon </center></h2>
 */

#ifndef __USB_AUDIO_INTERFACE_H__
#define	__USB_AUDIO_INTERFACE_H__

#ifdef __cplusplus
extern "C" {
#endif//__cplusplus
	
#include "type.h"
#include "mcu_circular_buf.h"

enum{
    HID_IR_Menu  = 1,
	HID_IR_Menu_Pick,
	HID_IR_Menu_Up,
	HID_IR_Menu_Down,
	HID_IR_Menu_Left,
	HID_IR_Menu_Right,
	HID_IR_Menu_Escape,//7
	HID_IR_Play,
	HID_IR_Pause,
	HID_IR_Scan_Next_Track,
	HID_IR_Scan_Previous_Track,
	HID_IR_Track_Incing,
	HID_IR_Track_Decing,//13
	HID_IR_Play_Pause,
	HID_IR_Mute,
	HID_IR_Volume_Up,
	HID_IR_Volume_Down,
	HID_IR_Quit,
	HID_IR_Power,
	HID_IR_Sleep_Mode,
	HID_IR_Data_On_Screen,
	HID_IR_Broadcast_Mode,
};

typedef struct __USB_AUDIO_UNIT
{
	MCU_CIRCULAR_CONTEXT  ct;
	uint8_t				 *fifo_addr;
	uint16_t 			  fifo_size;

} usb_audio_unit;
void AudioUSB_GetInit(usb_audio_unit *usb_audio_get);
void AudioUSB_PutInit(usb_audio_unit * usb_audio_put);
uint16_t AudioUSB_GetDataLen(void);
uint16_t AudioUSB_GetData(void* Buf, uint16_t MaxLen);
uint16_t AudioUSB_DataSet(void* Buf, uint16_t MaxLen);

bool OTG_DeviceAudioSendPcCmd(uint8_t Cmd);

void AudioUSB_ModeSet(uint8_t USB_AUDIO_MDOE);

void hid_remote_send_data(uint8_t chr);////for usb ir

void hid_key_send_data(char chr);////for usb keybroad;

void PCAudioStop(void);

void PCAudioPP(void);

void PCAudioNext(void);

void PCAudioPrev(void);

void PCAudioVolUp(void);

void PCAudioVolDn(void);

void UsbInSampleRateAdjust(void);

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif
