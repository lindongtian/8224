#ifndef __FLASH_BOOT_H__
#define __FLASH_BOOT_H__


#include "flash_config.h"
/***********************************
flashboot version: V1.2.5
bulid time:Fri Apr 21 16:40:24 2023
***********************************/
#define FLASH_BOOT_EN      1

//flash boot uart tx only
//BOOT_UART_OPEN,open:0x55,close:0xff
#define BOOT_UART_OPEN     0x55

//BOOT_UART_TX_PIN,only use GPIOA13 or GPIOB7
#define BOOT_UART_TX_A13   	0x00
#define BOOT_UART_TX_B7    	0x01
#define BOOT_UART_TX_B0		0x02
#define BOOT_UART_TX_B2		0x03
#define BOOT_UART_TX_PIN    BOOT_UART_TX_B7

#if FLASH_BOOT_EN
extern const unsigned char flash_data[];
#endif


#endif

