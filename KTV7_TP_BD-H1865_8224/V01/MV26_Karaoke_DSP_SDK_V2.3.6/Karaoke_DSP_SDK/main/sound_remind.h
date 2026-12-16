/*******************************************************
 *         MVSilicon Sound Remind 
 *
 *                All Right Reserved
 *******************************************************/

#ifndef __SOUND_REMIND_H__
#define __SOUND_REMIND_H__

#ifdef  __cplusplus
extern "C" {
#endif//__cplusplus
#include "user_config.h"
#include "mcu_circular_buf.h"

//#define FILE_TYPE_SBC //sbc类型 解码器buf占用小，但编码大三倍。

#ifdef FILE_TYPE_SBC
#define DECODER_BUF_SIZE		(6 * 1024)
#define FILE_TYPE				SBC_DECODER
#else
#define DECODER_BUF_SIZE		(19 * 1024)
#define FILE_TYPE				MP3_DECODER
#endif

#define FLASH_DATA_BASE_ADDR (CFG_REMINDSOUND_ADDR)
#define SOUND_CLIPS_BASE_ADDR (FLASH_DATA_BASE_ADDR)
#define SOUND_CLIPS_HDR_SIZE (0x00001000)
#define SOUND_CLIPS_DATA_ADDR (SOUND_CLIPS_BASE_ADDR+SOUND_CLIPS_HDR_SIZE)
#define SOUND_CLIPS_ENTRY_MAX (SOUND_CLIPS_HDR_SIZE/sizeof(SongClipsEntry))

//decoder task鐘舵�?
#define DECODER_STATE_STOP			0
#define DECODER_STATE_PLAY			1
#define DECODER_STATE_PAUSE			2

#pragma pack(1)
typedef struct _SongClipsHdr
{
	char sync[4];
	uint32_t crc;
	uint8_t cnt;
} SongClipsHdr;
#pragma pack()

#pragma pack(1)
typedef struct _SongClipsEntry
{
	uint8_t id[8];
	uint32_t offset;
	uint32_t size;
} SongClipsEntry;
#pragma pack()


typedef enum _SOUNDREMIND_ID
{
    SOUNDREMIND_MODE0 = 1,
	SOUNDREMIND_MODE1,
	SOUNDREMIND_MODE2,
    SOUNDREMIND_ID_POP,
	SOUNDREMIND_ID_PR0FESSION,
	SOUNDREMIND_ID_COMMON,
    SOUNDREMIND_ID_SHOUT_MIC,    
    SOUNDREMIND_ID_AUTO_TUNE,   
    SOUNDREMIND_ID_NORMAL, 
    SOUNDREMIND_ID_FEMALE, 
    SOUNDREMIND_ID_MALE,    
    SOUNDREMIND_ID_CHILD, 
    

	SOUNDREMIND_ID_POWER_ON,
	SOUNDREMIND_ID_POWER_OFF,
    //User can add other effect mode
} SOUNDREMIND_ID;


typedef struct __REMIND_SOUND_UNIT
{
	MCU_CIRCULAR_CONTEXT  ct;
	uint8_t				 *fifo_addr;
	uint16_t 			  fifo_size;

} remind_sound_unit;

extern bool IsRemaindInitOk;

bool sound_clips_all_crc(void);
extern void SoundRemindStop(void);
extern void SoundReminding(void);
extern void RemindSound_Get_Init(remind_sound_unit *remind_audio_get);
extern void SoundRemind(char * NameStr);
extern void SoundRemindByFixedAddr(unsigned char remind_id);

#ifdef  __cplusplus
}
#endif//__cplusplus

#endif//__AUDIO_EFFECT_MIC_H__
