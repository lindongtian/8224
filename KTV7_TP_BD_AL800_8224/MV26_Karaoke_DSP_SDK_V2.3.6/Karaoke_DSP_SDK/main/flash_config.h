#ifndef __FLASH_CONFIG_H__
#define __FLASH_CONFIG_H__
#include "user_config.h"

//用于定义Flash 区域使用情况
//默认flash为2M Byte，如果大小有变化注意调整边界

#define	CODE_ADDR				0x0
#define CONST_DATA_ADDR         CFG_REMINDSOUND_ADDR
//#define FLASHFS_ADDR			0x1A0000//缺省配置不启用
#define BP_DATA_ADDR     		CFG_BACKUP_CFG_2_FLASH_ADDR
//#define BT_DATA_ADDR     		0x1D8000
#define USER_DATA_ADDR          CFG_BACKUP_CFG_2_FLASH_ADDR
#define AUDIO_EFFECT_ADDR       CFG_EFFECT_PARAME_FLASH_ADDR

#endif

