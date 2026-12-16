/**
 **************************************************************************************
 * @file    sound_remind.c
 * @brief   sound_remind example
 *
 * @author  chf
 * @version V1.0.0
 *
 * $Created: 2016-11-30 19:17:00$
 *
 * @Copyright (C) 2016, Shanghai Mountain View Silicon Co.,Ltd. All rights reserved.
 **************************************************************************************
 */
#include <stdlib.h>
#include <nds32_intrinsic.h>
#include <string.h>
#include "debug.h"
//#include "uarts.h"
//#include "uarts_interface.h"
#include "type.h"
#include "debug.h"
#include "dac.h"
#include "audio_decoder_api.h"
#include "typedefine.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "dac_interface.h"
#include "Audio_decoder_api.h"
#include "clk.h"
#include "mcu_circular_buf.h"
#include "sound_remind.h"
#include "audio_utility.h"
#include "mvstdio.h"
#include "sound_remind_item.h"
#include "spi_flash.h"

#if CFG_REMINDSOUND_EN

//#define REMIND_FLASH_READ_TIMEOUT 			10 		//ms
#define FILE_SECT_SIZE						1024
static uint8_t File_buf[FILE_SECT_SIZE];//文件缓冲区，大小取决于扇区读取优化
static uint8_t ItemTotal = 0xff;//初始值，表示没初始化。
uint32_t ConstDataAddr,ConstDataSize;
uint32_t ConstDataOffset;
bool IsRemaindInitOk = 0;

MemHandle dumy_file;

void AudioEffectsDeInit(void);
void AudioEffectsInit(void);

//static uint32_t play_samples;
//static uint32_t SampleRateCC = 44100;

//static uint8_t dac0_dma_buffer[2304 * 4];//目前MP3解码帧sample：576，此buf 576*2*4即可。
//static uint8_t dac1_dma_buffer[2304 * 2];


#define	REMIND_SOUND_ID_LEN			sizeof(((SongClipsEntry *)0)->id)

#define REMIND_FLASH_MAX_NUM		255 //flash提示音区配置决定
//#define REMIND_FLASH_STORE_BASE		0x100000 //系统flash空间分配决定 //app_config.h配置
#define REMIND_FLASH_HDR_SIZE		0x1000 //提示音条目信息区大小
#define REMIND_FLASH_STORE_OVERFLOW  CFG_BACKUP_CFG_2_FLASH_ADDR

#define REMIND_FLASH_READ_TIMEOUT 	100
#define REMIND_FLASH_ADDR(n) 		(SOUND_CLIPS_BASE_ADDR + sizeof(SongClipsEntry) * n + sizeof(SongClipsHdr))//flash提示音区配置决定

#define REMIND_FLASH_FLAG_STR		("MVUB")
#define REMIND_ID_NONE				0xff

uint8_t *decoder_buf = (CFG_AUDIO_EFFECT_END_ADDR - DECODER_BUF_SIZE);

static const unsigned short CrcCCITTTable[256] =
{
	0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
	0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
	0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
	0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
	0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
	0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
	0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
	0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
	0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
	0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
	0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
	0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
	0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
	0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
	0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
	0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
	0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
	0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
	0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
	0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
	0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
	0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
	0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
	0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
	0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
	0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
	0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
	0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
	0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
	0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
	0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
	0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};



#if CFG_REMIND_MIX_AUDIO_EN
uint8_t DecoderTaskState = DECODER_STATE_STOP;
remind_sound_unit* remind_sound_get_ct;

/*
****************************************************************
*  提示音初始化函数
*
*
****************************************************************
*/
void RemindSound_Get_Init(remind_sound_unit *remind_audio_get)
{
	remind_sound_get_ct	=	NULL;

	if(remind_audio_get)
	{
		if(remind_audio_get->fifo_addr)
		{
			MCUCircular_Config(&(remind_audio_get->ct), remind_audio_get->fifo_addr, remind_audio_get->fifo_size);
			remind_sound_get_ct = remind_audio_get;
		}
	}
}
/*
****************************************************************
*  获取提示音有效数据长度函数
*
*
****************************************************************
*/
uint16_t RemindSound_GetDataLen(void)
{
	uint16_t len = 0;
	
    if(DecoderTaskState != DECODER_STATE_PLAY)
	{
		return gCtrlVars.SamplesPerFrame * 8;
	}
	if(remind_sound_get_ct)
	{
		len = MCUCircular_GetDataLen(&(remind_sound_get_ct->ct));
	}

	if(len < gCtrlVars.SamplesPerFrame*4)
	{
		len = gCtrlVars.SamplesPerFrame*8;
	}

	return len/4;
}
/*
****************************************************************
*  获取提示音有效数据函数
*
*
****************************************************************
*/
uint16_t RemindSound_GetData(void* Buf, uint16_t MaxLen)
{
	uint16_t len = 0;

	//len = MaxLen * 4;
		
	if(DecoderTaskState != DECODER_STATE_PLAY)
	{
		return 0;
	}
	
	if(remind_sound_get_ct)
	{
		len = MCUCircular_GetDataLen(&(remind_sound_get_ct->ct));
	}
	
	if(len > MaxLen * 4)
	{
		len = MaxLen * 4;
	}

	if(len < MaxLen*4)
	{
		if(gCtrlVars.RemaindTimerout)////return ,not clear data
		{
			return 0;
		}
		else///return ,clear data,'pop'
		{
			if(len == 0) return 0;

			if(remind_sound_get_ct)
			{
				len = MCUCircular_GetData(&(remind_sound_get_ct->ct), Buf, len);
			}		 
			return 0;
		}
	}

	gCtrlVars.RemaindTimerout = 2;/////4ms

	if(remind_sound_get_ct)
	{
		len = MCUCircular_GetData(&(remind_sound_get_ct->ct), Buf, len);
	}
    
	return len/4;
}

/*
****************************************************************
*  提示音解码停止
*
*
****************************************************************
*/
void SoundRemindStop(void)
{
	DBG("SoundRemindStop\n");
	gCtrlVars.play_sound_f = 0;
	DecoderTaskState = DECODER_STATE_STOP;
}

/*
****************************************************************
*  提示音解码处理主函数
*
*
****************************************************************
*/
void SoundReminding(void)
{
    static uint32_t State = 1;// 1为解码状态，2：为送数据状态
        
    if(DecoderTaskState != DECODER_STATE_PLAY)
	{
    	gCtrlVars.play_sound_f = 0;
    	gCtrlVars.remind_type = REMIND_TYPE_KEY;///REMIND_TYPE_BACKGROUND;
		return;
	}
	if( DynamicStartAddr > (CFG_AUDIO_EFFECT_END_ADDR - DECODER_BUF_SIZE))
	{
		DBG("Ram  Error\n");
    	gCtrlVars.play_sound_f = 0;
		DecoderTaskState = DECODER_STATE_STOP;
		return;
	}
    if(RT_YES == audio_decoder_can_continue())
	{
		//char c;
		if(State == 2)
		{
			if(MCUCircular_GetSpaceLen(&(remind_sound_get_ct->ct)) > (audio_decoder->song_info->pcm_data_length * 4))
			{
			    if(audio_decoder->song_info->num_channels == 1)
		    	{
		    		uint16_t i, *one_sample = (uint16_t*)audio_decoder->song_info->pcm_addr;
					for(i = 0; i < audio_decoder->song_info->pcm_data_length; i++)
					{
						uint16_t osm[2];
						osm[0] = *one_sample; osm[1] = *one_sample;
						MCUCircular_PutData(&(remind_sound_get_ct->ct), osm, 4);
						one_sample ++;
					}
		    	}
				else
				{
					MCUCircular_PutData(&(remind_sound_get_ct->ct), (void*)audio_decoder->song_info->pcm_addr, (audio_decoder->song_info->pcm_data_length * 4));
				}
            	State = 1;
				//DBG("Send data state!\n");
			}
		}
		else
		{
			if(RT_SUCCESS == audio_decoder_decode())
			{
				State = 2;
				//DBG("Decoder state!\n");
			}
			else
			{
				DBG("[INFO]: ERROR%ld\n", audio_decoder_get_error_code());
				if(audio_decoder_get_error_code() == -127)
				{					
				    #if CFG_FLASH_PLAY_ONESONG_FLOW_EN
					ConstDataOffset = 192*12;
					#else
					DecoderTaskState = DECODER_STATE_STOP;
					DBG("Finished sound clips...\n");
                    if(gCtrlVars.reverb_pro_unit.enable_bak)
					{
						gCtrlVars.reverb_pro_unit.enable = 1;
						gCtrlVars.reverb_unit.enable = 0;
						AudioEffectsDeInit();
						AudioEffectsInit();
					}
					if(gCtrlVars.voice_changer_pro_unit.enable_bak)
					{
						gCtrlVars.voice_changer_pro_unit.enable = 1;
						gCtrlVars.voice_changer_unit.enable = 0;
						AudioEffectsDeInit();
						AudioEffectsInit();		
					}
					gCtrlVars.play_sound_f = 0;                    
					#endif
				}
			}
		}
	}
	else
	{
		DBG("Finished sound clips...\n");
	}
}
#endif
////----------------------------------------------------------/////
MemHandle sound_clip_mh;
int32_t error_cnt = 0; 	//连续解码出错次数,
#define ERROR_MAX			3 //容错率设定

//缓存数据填充（decoder 解帧数据不足时调用），解码器终止判断依据
uint32_t RemindSoundFillStreamCallback(void *buffer, uint32_t length)
{
	int32_t RemainBytes = ConstDataSize - ConstDataOffset;
	int32_t ReadBytes   = length > RemainBytes ? RemainBytes : length;

	if(ReadBytes == 0)
	{
		error_cnt = ERROR_MAX;
		return 0;	//
	}

	//APP_DBG("SoundRemind Fill Stream Callback...\n");
	if(SpiFlashRead(ConstDataAddr + ConstDataOffset,
					buffer,
					ReadBytes,
					REMIND_FLASH_READ_TIMEOUT) != FLASH_NONE_ERR)
	{
		ReadBytes = 0;
		DBG("read const data error!\r\n");
	}
	DBG("%d@%d\n", (int)ReadBytes, (int)RemainBytes);
	#if CFG_FLASH_PLAY_ONESONG_FLOW_EN
	//if(RemainBytes < length)
	if(RemainBytes < 192*12)
	{
		ConstDataOffset = 192*12;
	}
	else
	#endif
	{
	ConstDataOffset += ReadBytes;
	}	
	
	return ReadBytes;
}

unsigned short CRC16(unsigned char *Buf, unsigned int BufLen, unsigned short CRC)
{
	unsigned int i;
	for(i = 0 ; i < BufLen; i++)
	{
		CRC = (CRC << 8) ^ CrcCCITTTable[((CRC >> 8) ^ *Buf++) & 0x00FF];
	}
	return CRC;
}

bool sound_clips_all_crc(void)
{
	SongClipsHdr *hdr;
	SongClipsEntry *ptr;
	uint16_t crc=0, i, j, CrcRead;
	uint32_t FlashAddr, all_len = 0;
	uint8_t data_ptr[REMIND_FLASH_HDR_SIZE];
    bool ret = TRUE;
	
	FlashAddr = SOUND_CLIPS_BASE_ADDR;

	if(SpiFlashRead(FlashAddr,
					data_ptr,
					REMIND_FLASH_HDR_SIZE,
					REMIND_FLASH_READ_TIMEOUT) != FLASH_NONE_ERR)
	{
		DBG("read const data error!\r\n");
		ret = FALSE;
	}
	else
	{
		ptr = (SongClipsEntry*)(data_ptr + sizeof(SongClipsHdr));
		hdr = (SongClipsHdr *)(data_ptr);
		for(i = 0; i < hdr->cnt; i++)
		{
			all_len += ptr[i].size;
			for(j = 0; j < REMIND_SOUND_ID_LEN; j++)
			{
				DBG("%c", ((uint8_t *)&ptr[i].id)[j]);
			}
			DBG("/");
		}
		//DBG("\nALL clips size = %d\n", (int)all_len);
		DBG("Total item:%d, ALL clips size = %d\n", (int)hdr->cnt, (int)all_len);
		if(i > SOUND_REMIND_TOTAL)
		{
			DBG("Remind flash const data err.\n");
			ret = FALSE;
		}
		if(SOUND_CLIPS_BASE_ADDR + REMIND_FLASH_HDR_SIZE + all_len > REMIND_FLASH_STORE_OVERFLOW)
		{
			DBG("Remind flash const data overflow.\n");
			ret = FALSE;
		}
		ItemTotal = hdr->cnt;//保存条目数量
		CrcRead = hdr->crc;
		crc = CRC16(data_ptr, 4, crc);
		crc = CRC16(data_ptr + 8, REMIND_FLASH_HDR_SIZE - 8, crc);
		FlashAddr += REMIND_FLASH_HDR_SIZE;
		while(all_len && ret)
		{
			if(all_len > REMIND_FLASH_HDR_SIZE)
			{
				i = REMIND_FLASH_HDR_SIZE;
			}
			else
			{
				i = all_len;
			}
			if(SpiFlashRead(FlashAddr,
							data_ptr,
							i,
							REMIND_FLASH_READ_TIMEOUT) != FLASH_NONE_ERR)
			{
				DBG("read const data error!\r\n");
					ret = FALSE;
			}
			else
			{
				crc = CRC16(data_ptr, i, crc);
				FlashAddr += i;
				all_len -= i;	
			}
		}
		DBG("crc = %04X|%04X\n", crc, CrcRead);
	}
	return ret;
}


/**
 * @func        drag_sound_clips_info
 * @brief
 * @param       uint8_t *         	预定义的文件ID 8字节
                void* StreamHandle  解码器使用的流句柄
 * @Output      None
 * @return      bool
 * @Others
 */
//bool drag_sound_clips_info(uint16_t id, void* StreamHandle, uint16_t *type)
bool drag_sound_clips_info(uint8_t *NameStr, void* StreamHandle)
{
	SongClipsHdr *hdr;
	SongClipsEntry *ptr;
	MemHandle *buf = (MemHandle *)StreamHandle;
	uint8_t data_ptr[REMIND_FLASH_HDR_SIZE];
	int i;
	bool ret = TRUE;
	//DBG("drag_sound_clips_info id=%X\n", id);

	if(SpiFlashRead(SOUND_CLIPS_BASE_ADDR,
					data_ptr,
					sizeof(SongClipsHdr) + ItemTotal * sizeof(SongClipsEntry),
					REMIND_FLASH_READ_TIMEOUT) != FLASH_NONE_ERR)
	{
		DBG("read const data error!\r\n");
		ret = FALSE;
	}	
	i = 0;
	hdr = (SongClipsHdr*)(data_ptr);
	ptr = (SongClipsEntry*)((data_ptr) + sizeof(SongClipsHdr));
	if(strncmp(hdr->sync, "MVUB", 4))
	{
		DBG("sync not found\n");
		ret = FALSE;
	}
	while(i < hdr->cnt && ret)
	{
		if(memcmp(NameStr, ptr[i].id, sizeof(ptr[i].id)) == 0)
		{
			buf->addr = File_buf;
			buf->mem_capacity = FILE_SECT_SIZE;
			buf->mem_len = 0;
			buf->p = 0;
			ConstDataAddr = (ptr[i].offset);
			ConstDataSize = ptr[i].size;
			ConstDataOffset = 0;
			mv_mread_callback_set(RemindSoundFillStreamCallback);//解码器读数据API重载
			DBG("GET clip In flash: id = %c%c%c%c%c%c%c%c, i = %d, addr = 0x%X, Size = %d\n", ((char*)(&ptr[i].id))[0], ((char*)(&ptr[i].id))[1],
				((char*)(&ptr[i].id))[2], ((char*)(&ptr[i].id))[3], ((char*)(&ptr[i].id))[4], ((char*)(&ptr[i].id))[5],
				((char*)(&ptr[i].id))[6], ((char*)(&ptr[i].id))[7], i, (unsigned int)ptr[i].offset, (int)ptr[i].size);

			ret = TRUE;
			break;
		}
		else
		{
			i++;
		}
	}
	return ret;

}

/*
****************************************************************
*  提示音用户调用函数
*
*1.CFG_REMIND_MIX_AUDIO_EN关闭时，会在此函数中阻塞播放提示音
****************************************************************
*/
void SoundRemind(char * NameStr)
{
    //uint16_t type;
    //uint16_t SampleRateCC;	
	
	if(IsRemaindInitOk==FALSE)
	{
		DBG("Music File Error\n");
		return;
	}
	if(drag_sound_clips_info(NameStr, &dumy_file))
	{
		if(gCtrlVars.reverb_pro_unit.enable)
		{
			gCtrlVars.reverb_pro_unit.enable_bak = gCtrlVars.reverb_pro_unit.enable;
			gCtrlVars.reverb_pro_unit.enable = 0;
			gCtrlVars.reverb_unit.enable = 1;
			AudioEffectsDeInit();
			AudioEffectsInit();			
		}
		if(gCtrlVars.voice_changer_pro_unit.enable)
		{
			gCtrlVars.voice_changer_pro_unit.enable_bak = gCtrlVars.voice_changer_pro_unit.enable;
			gCtrlVars.voice_changer_pro_unit.enable = 0;
			gCtrlVars.voice_changer_unit.enable = 1;
			AudioEffectsDeInit();
			AudioEffectsInit();		
		}
		if( DynamicStartAddr > (CFG_AUDIO_EFFECT_END_ADDR - DECODER_BUF_SIZE))
		{
			DBG("Ram  Error\n");
			return;
		}
		DBG("Start sound clips...\n");
		
		if(RT_SUCCESS == audio_decoder_initialize(decoder_buf, &dumy_file, IO_TYPE_MEMORY, FILE_TYPE))
		{
			DBG("decoder init OK! size=%lu\n", audio_decoder_get_context_size());
			
			//AudioDAC_Switch_SampleRate(AUDIO_DAC0, audio_decoder->song_info->sampling_rate);
			//SampleRateCC = audio_decoder->song_info->sampling_rate;
			//play_samples = 0;
			if(gCtrlVars.sample_rate != audio_decoder->song_info->sampling_rate)
			 {
			    DBG("Remind SampleRate !=  SDK SampleRate!!!!!!!!!!!!!!!!!!!!!!!\n");
			 }
#if 0
			DBG("[SONG_INFO]: ChannelCnt : %6d\n",		  audio_decoder->song_info->num_channels);
			DBG("[SONG_INFO]: SampleRate : %6d Hz\n",	  audio_decoder->song_info->sampling_rate);
			DBG("[SONG_INFO]: BitRate	 : %6d Kbps\n",   audio_decoder->song_info->bitrate / 1000);
			DBG("[SONG_INFO]: DecoderSize: %6d Bytes \n", audio_decoder->decoder_size);
			DBG("[SONG_INFO]: Duration	 : %02d:%02d:%02d\n",	  (audio_decoder->song_info->duration / 1000) / 3600, ((audio_decoder->song_info->duration / 1000) % 3600) / 60, ((audio_decoder->song_info->duration / 1000) % 3600) % 60);
			DBG("[SONG_INFO]: IsVBR 	 : %s\n",		  audio_decoder->song_info->vbr_flag ? "   YES" : "    NO");

			DBG("[SONG_INFO]: CHARSET	 : %6d\n", audio_decoder->song_info->char_set);
			DBG("[SONG_INFO]: TITLE 	 : %s\n", audio_decoder->song_info->title);
			DBG("[SONG_INFO]: ARTIST	 : %s\n", audio_decoder->song_info->artist);
			DBG("[SONG_INFO]: ALBUM 	 : %s\n", audio_decoder->song_info->album);
			DBG("[SONG_INFO]: COMMT 	 : %s\n", audio_decoder->song_info->comment);
			DBG("[SONG_INFO]: GENRE 	 : %s\n", audio_decoder->song_info->genre_str);
			DBG("[SONG_INFO]: YEAR		 : %s\n", audio_decoder->song_info->year);
			DBG("[SONG_INFO]: TRACK 	 : %6d\n", audio_decoder->song_info->track);
			DBG("\n");
#endif			
			//AudioDAC0_ResetDMA();
#if CFG_REMIND_MIX_AUDIO_EN
           //audio_decoder_decode(); 
            DecoderTaskState = DECODER_STATE_PLAY;
            gCtrlVars.play_sound_f = 1;

#else
			while(RT_YES == audio_decoder_can_continue())
			{
				char c;
				#if CFG_WATCH_DOG_EN
				WDG_Feed();
				#endif
				if(RT_SUCCESS == audio_decoder_decode())
				{
					static uint32_t play_sec, last_play_sec = 0;
					//if(SampleRateCC != audio_decoder->song_info->sampling_rate)
					//{
					//	DBG("[INFO]: Change sample rate from %d to %d Hz\n", SampleRateCC, audio_decoder->song_info->sampling_rate);
					//	SampleRateCC = audio_decoder->song_info->sampling_rate;
					//	AudioDAC_Switch_SampleRate(AUDIO_DAC0, audio_decoder->song_info->sampling_rate);
					//}

					while(AudioDAC_DataSpaceLenGet(DAC0) < audio_decoder->song_info->pcm_data_length);
					if(audio_decoder->song_info->num_channels == 1)
					{
						uint16_t i, *one_sample = (uint16_t*)audio_decoder->song_info->pcm_addr;
						for(i = 0; i < audio_decoder->song_info->pcm_data_length; i++)
						{
							uint16_t osm[2];
							osm[0] = *one_sample; osm[1] = *one_sample;
							AudioDAC_DataSet(DAC0,osm, 1);
							one_sample ++;
						}
					}
					else
					{
						AudioDAC_DataSet(DAC0,audio_decoder->song_info->pcm_addr, audio_decoder->song_info->pcm_data_length);
					}
					//play_samples += audio_decoder->song_info->pcm_data_length;
					//play_sec = play_samples / audio_decoder->song_info->sampling_rate;
					//DBG(".");
					//if((play_sec % 3600) % 60 != last_play_sec)
					//{
					//	DBG("\rplay time: %02d:%02d:%02d", play_sec / 3600, (play_sec % 3600) / 60, (play_sec % 3600) % 60);
					//	last_play_sec = (play_sec % 3600) % 60;
					//}
				}
				else
				{
					DBG("[INFO]: ERROR%ld\n", audio_decoder_get_error_code());
					if(audio_decoder_get_error_code() == -127)
						break;
					DBG("Finished sound clips...\n");
					
				}
			}
#endif
		}
		else
		{
			DBG("decoder init failed!!! %ld\n", audio_decoder_get_error_code());
		}		
	}
	else
	{
		DBG("No sound clips...\n");
	}
	
}
#ifdef TEST_FOR_REMIND_BY_FIXED_ADDR_AND_SIZE
#define CFG_REMIND_FIXED_SIZE     1024*100//100K
void SoundRemindByFixedAddr(unsigned char remind_id)//remind_id为1或2
{
	ConstDataAddr = CFG_REMINDSOUND_FIXED_ADDR+(remind_id-1)*CFG_REMIND_FIXED_SIZE;
	ConstDataSize = CFG_REMIND_FIXED_SIZE;
	ConstDataOffset = 0;
	mv_mread_callback_set(RemindSoundFillStreamCallback);//解码器读数据API重载
	{
		AudioEffectsDeInit();
		AudioEffectsAllDisable();

		DBG("Start sound clips...\n");
		
		if(RT_SUCCESS == audio_decoder_initialize(decoder_buf, &dumy_file, IO_TYPE_MEMORY, FILE_TYPE))
		{
			DBG("decoder init OK! size=%lu\n", audio_decoder_get_context_size());
			
			//AudioDAC_Switch_SampleRate(AUDIO_DAC0, audio_decoder->song_info->sampling_rate);
			//SampleRateCC = audio_decoder->song_info->sampling_rate;
			//play_samples = 0;
			if(gCtrlVars.sample_rate != audio_decoder->song_info->sampling_rate)
			 {
			    DBG("Remind SampleRate !=  SDK SampleRate!!!!!!!!!!!!!!!!!!!!!!!\n");
			 }
			//AudioDAC0_ResetDMA();
#if CFG_REMIND_MIX_AUDIO_EN
           //audio_decoder_decode(); 
            DecoderTaskState = DECODER_STATE_PLAY;
            gCtrlVars.play_sound_f = 1;

#else
			while(RT_YES == audio_decoder_can_continue())
			{
				char c;
				#if CFG_WATCH_DOG_EN
				WDG_Feed();
				#endif
				if(RT_SUCCESS == audio_decoder_decode())
				{
					static uint32_t play_sec, last_play_sec = 0;
					//if(SampleRateCC != audio_decoder->song_info->sampling_rate)
					//{
					//	DBG("[INFO]: Change sample rate from %d to %d Hz\n", SampleRateCC, audio_decoder->song_info->sampling_rate);
					//	SampleRateCC = audio_decoder->song_info->sampling_rate;
					//	AudioDAC_Switch_SampleRate(AUDIO_DAC0, audio_decoder->song_info->sampling_rate);
					//}

					while(AudioDAC_DataSpaceLenGet(DAC0) < audio_decoder->song_info->pcm_data_length);
					if(audio_decoder->song_info->num_channels == 1)
					{
						uint16_t i, *one_sample = (uint16_t*)audio_decoder->song_info->pcm_addr;
						for(i = 0; i < audio_decoder->song_info->pcm_data_length; i++)
						{
							uint16_t osm[2];
							osm[0] = *one_sample; osm[1] = *one_sample;
							AudioDAC_DataSet(DAC0,osm, 1);
							one_sample ++;
						}
					}
					else
					{
						AudioDAC_DataSet(DAC0,audio_decoder->song_info->pcm_addr, audio_decoder->song_info->pcm_data_length);
					}
					//play_samples += audio_decoder->song_info->pcm_data_length;
					//play_sec = play_samples / audio_decoder->song_info->sampling_rate;
					//DBG(".");
					//if((play_sec % 3600) % 60 != last_play_sec)
					//{
					//	DBG("\rplay time: %02d:%02d:%02d", play_sec / 3600, (play_sec % 3600) / 60, (play_sec % 3600) % 60);
					//	last_play_sec = (play_sec % 3600) % 60;
					//}
				}
				else
				{
					DBG("[INFO]: ERROR%ld\n", audio_decoder_get_error_code());
					if(audio_decoder_get_error_code() == -127)
						break;
					DBG("Finished sound clips...\n");
					
				}
			}
#endif
		}
		else
		{
			DBG("decoder init failed!!! %ld\n", audio_decoder_get_error_code());
		}		
	}
}
#endif
//
int16_t* AudioRemind_GetDataX(void* Buf, uint16_t MaxLen)
{
        #if CFG_REMIND_MIX_AUDIO_EN
        uint16_t len = 0;

        if(Buf == NULL) return NULL;

	    len = RemindSound_GetData(Buf,MaxLen);
		
	    if(len < MaxLen)
	     {
		    return NULL;
	     }
		else
	     {
	        return Buf;
		 }
			
      #else
	  return NULL;
      #endif
}

#endif////#if CFG_REMINDSOUND_EN




