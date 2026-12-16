/******************************************************************************
 * @file    slave_iic.c 
 * @author  chf
 * @version V1.2.0
 * @date    22-Nov-2016
 * @brief   iicslave function implement 
 */ 
#include <stdio.h>
#include <string.h>
#include <nds32_intrinsic.h>
#include "user_config.h"
#include "gpio.h"
#include "uarts.h"
#include "uarts_interface.h"
#include "type.h"
#include "debug.h"
#include "spi_flash.h"
#include "timeout.h"
#include "clk.h"
#include "pwm.h"
#include "delay.h"
#include "rtc.h"
#include "spis.h"
#include "watchdog.h"
#include "irqn.h"
#include "spi_flash.h"
#include "remap.h"
#include "i2c.h"
#include "i2c_interface.h"
#include "chip_info.h"
#include "slave_iic.h"

#if CFG_SLAVE_I2C_EN
#if 1
#define SLAVE_INT		1//0:no int  1：int


#define DATA_LEN		16
#define DataLen			16

uint8_t SendBuf[DATA_LEN];
uint8_t RecvBuf[DATA_LEN];
uint8_t RX_OVER = 0;

void send_buf(uint8_t *SendBuf, uint32_t BufLen, uint32_t timeout)
{
	uint32_t i;
	TIMER I2CTimer;
	TimeOutSet(&I2CTimer, timeout);
	I2C_IntClr();
	I2C_SendStart();
	for(i = 0;i < BufLen; i++)
	{
		I2C_SendByte(SendBuf[i]);
		while((!I2C_GetIntFlag())&&(!IsTimeOut(&I2CTimer)));
		I2C_IntClr();
		if(I2C_ReceiveAcknowledge())
		{

			break;
		}
	}
	I2C_SlaveReleaseI2C();
	I2C_ReceiveByte();
	I2C_IntEn(1);
}



__attribute__((section(".driver.isr")))
void I2C_Interrupt(void)
{
	static uint8_t RW_FLAG  = 0;
	static uint8_t RX_count = 0;
	static uint8_t TX_count = 0;
	uint8_t tmp;

	if(I2C_IsAddressMatched())//判断该中断是否为地址匹配中断
	{
		 if(I2C_SlaveReadWriteGet())//判断读写标志
		 {
			I2C_IntEn(1);//写一下寄存器（这里定为写中断使能位）清除地址匹配标识，以防出现与地址一样的数据误触发地址匹配中断
			I2C_IntClr();//清除中断标志位
			RW_FLAG=1;
			I2C_SendStart();//配置为发送模式
			TX_count=0;
			I2C_SendByte(SendBuf[TX_count]);//发送第一个数据
		 }
		 else
		 {
			I2C_IntEn(1);//写一下寄存器（这里定为写中断使能位）清除地址匹配标识，以防出现与地址一样的数据误触发地址匹配中断
			I2C_IntClr();//清除中断标志位
			I2C_ReceiveByte();//清空FIFO
			I2C_ReceiveStart();//配置为接收模式
			RX_count =0 ;
			RW_FLAG = 0;
		 }
	}
	else
	{//根据之前的读写标志来做出相应的处理
		if(RW_FLAG)
		{
			if(I2C_ReceiveAcknowledge())//判断是否收到ACK
			{
				TX_count++;
				I2C_SlaveReleaseI2C();//释放I2C总线
				I2C_ReceiveByte();//清空FIFO
			}
			else
			{
				TX_count++;
				I2C_SendByte(SendBuf[TX_count]);
			}
			I2C_IntClr();//清除中断标志位
		}
		else
		{
			tmp = I2C_ReceiveByte();
			RecvBuf[RX_count++] = tmp;
			DBG("%02X\n",tmp);
			if(RX_count == DATA_LEN)
			{
				RX_count = 0;
				RX_OVER=1;
			}
			I2C_IntClr();//清除中断标志位
			//DBG("*");
		}
	}
}


/**
 * @brief  iic slave device init
 * @param  NONE
 * @return NONE
 */
void IICDeviceInit(void)
{
    uint32_t i;
	DBG("**** I2C_SLAVE test(int)...\n");
	DelayMs(1);
	I2C_Init(0x2f, SLAVE_I2C_IO, (I2C_SLAVE_ADDR>>1));//时钟分频/GPIO设置
	NVIC_EnableIRQ(I2C_InIRQn);
	I2C_IntEn(1);
	I2C_SlaveConfig();
	DelayMs(1000);
	memset(RecvBuf, 0x00, DataLen);
	for(i=0;i<DATA_LEN;i++)
	{
		SendBuf[i] = i;
	}

}

#else
#define TABLE_LENGTH            128
#define IIC_MSG_QUEUE_LENGTH    128

typedef struct _IICMsg
{
    uint8_t index;
    uint8_t value;
}IICMsg;

IICMsg   gIICMsgQueue[IIC_MSG_QUEUE_LENGTH];
uint16_t gIICMsgQueueTail = 0;
uint16_t gIICMsgQueueHead = 0;
uint8_t  gIICMsgQueueFull = 0;

/**
 ******************************************************************************************
 *                           IIC  pin operation definition                                *
 *                                                                                        *
 ******************************************************************************************
 */
uint32_t GPIO_PORT;//0:'A' 1:'B' 2:'C'
uint32_t IIC_SCL;
uint32_t IIC_SDA;

//#define IIC_SCL					(1<<22)
//#define IIC_SDA					(1<<21)
#define GLB_INT						(1)

#define		GPIO_GLB_INTE						0x1E
#define		GPIO_A_SEP_INTE						0x1F
#define		GPIO_A_SEP_PTRIG					0x20
#define		GPIO_A_SEP_INTC						0x21
#define		GPIO_A_SEP_INTS						0x22
#define		GPIO_B_SEP_INTE						0x23
#define		GPIO_B_SEP_PTRIG					0x24
#define		GPIO_B_SEP_INTC						0x25
#define		GPIO_B_SEP_INTS						0x26
#define		GPIO_C_SEP_INTE						0x27
#define		GPIO_C_SEP_PTRIG					0x28
#define		GPIO_C_SEP_INTC						0x29
#define		GPIO_C_SEP_INTS						0x2A

#define IIC_BUS_PORT_IN				(GPIO_PORT*10+GPIO_A_IN)
#define IIC_BUS_PORT_OUT			(GPIO_PORT*10+GPIO_A_OUT)
#define IIC_BUS_PORT_IE				(GPIO_PORT*10+GPIO_A_IE)
#define IIC_BUS_PORT_OE				(GPIO_PORT*10+GPIO_A_OE)
#define IIC_BUS_PORT_DS				(GPIO_PORT*10+GPIO_A_DS)
#define IIC_BUS_PORT_OUTDS		    (GPIO_PORT*10+GPIO_A_OUTDS)
#define IIC_BUS_PORT_PU				(GPIO_PORT*10+GPIO_A_PU)
#define IIC_BUS_PORT_PD				(GPIO_PORT*10+GPIO_A_PD)

#define IIC_BUS_PORT_INTE			(GPIO_PORT*4+GPIO_A_SEP_INTE)
#define IIC_BUS_PORT_PTRIG		    (GPIO_PORT*4+GPIO_A_SEP_PTRIG)
#define IIC_BUS_PORT_INTS			(GPIO_PORT*4+GPIO_A_SEP_INTS)
#define IIC_BUS_PORT_INTC			(GPIO_PORT*4+GPIO_A_SEP_INTC)



#define SetSdaOutput()				GpioClrRegBits(IIC_BUS_PORT_IE, IIC_SDA),\
									GpioSetRegBits(IIC_BUS_PORT_OE, IIC_SDA)
                                                 
#define SetSdaInput()				GpioSetRegBits(IIC_BUS_PORT_IE, IIC_SDA),\
									GpioClrRegBits(IIC_BUS_PORT_OE, IIC_SDA)

#define GetSclInVal()				((GpioGetReg(IIC_BUS_PORT_IN) & IIC_SCL) ? TRUE : FALSE)
                                          
#define GetSdaInVal()				((GpioGetReg(IIC_BUS_PORT_IN) & IIC_SDA) ? TRUE : FALSE)

#define SdaOutputH()				GpioSetRegBits(IIC_BUS_PORT_OUT, IIC_SDA)
#define SdaOutputL()				GpioClrRegBits(IIC_BUS_PORT_OUT, IIC_SDA)
                                                 
#define SdaIntEn()					GpioSetRegBits(IIC_BUS_PORT_INTE, IIC_SDA)				
#define SclIntEn()					GpioSetRegBits(IIC_BUS_PORT_INTE, IIC_SCL)
#define SdaIntDis()					GpioClrRegBits(IIC_BUS_PORT_INTE, IIC_SDA)
#define SclIntDis()					GpioClrRegBits(IIC_BUS_PORT_INTE, IIC_SCL)
                                                 
#define GetIntStatus()				GpioGetReg(IIC_BUS_PORT_INTS)			
#define SclIntStatusClear()		    GpioSetRegBits(IIC_BUS_PORT_INTC, IIC_SCL);
#define SdaIntStatusClear()		    GpioSetRegBits(IIC_BUS_PORT_INTC, IIC_SDA);		
                                                 
#define	SclPinInit()				GpioSetRegBits(IIC_BUS_PORT_IE, IIC_SCL),\
									GpioClrRegBits(IIC_BUS_PORT_OE, IIC_SCL),\
									GpioClrRegBits(IIC_BUS_PORT_PU, IIC_SCL),\
									GpioClrRegBits(IIC_BUS_PORT_PD, IIC_SCL)
                                                 
#define	SdaPinInit()				GpioSetRegBits(IIC_BUS_PORT_IE, IIC_SDA),\
									GpioClrRegBits(IIC_BUS_PORT_OE, IIC_SDA),\
									GpioSetRegBits(IIC_BUS_PORT_PU, IIC_SDA),\
									GpioClrRegBits(IIC_BUS_PORT_PD, IIC_SDA)

#define NEGEDGE						(0)
#define POSEDGE						(1)

#define SdaSetTrigger(x)            ((x == NEGEDGE) ? GpioClrRegBits(IIC_BUS_PORT_PTRIG, IIC_SDA) : \
                                     GpioSetRegBits(IIC_BUS_PORT_PTRIG, IIC_SDA))

#define SclSetTrigger(x)            ((x == NEGEDGE) ? GpioClrRegBits(IIC_BUS_PORT_PTRIG, IIC_SCL) : \
                                     GpioSetRegBits(IIC_BUS_PORT_PTRIG, IIC_SCL))

#define GpioInterruptInit()         ( NVIC_EnableIRQ(GPIO_IRQn), GpioSetReg(GPIO_GLB_INTE, GLB_INT))




/**
 ******************************************************************************************
 *                           IIC  driver interface definition                             *
 *                                                                                        *
 ******************************************************************************************
 */
#define DEVICE_ADDR                 (0x56)
    #define	WRITE			        (0)                /**<IIC write address*/
    #define	READ			        (1)                /**<IIC read address*/	
#define DEVICE_WRITE_ADDR			(0x02)
#define DEVICE_READ_ADDR			(0x01)

#define	IDLE_STATUS					0       /**<IIC BUS protocal Status definition*/
#define	DEVICE_ID_STATUS			1
#define	REG_ADDR_STATUS 			2
//#define	WRITE_MS_STATUS       		3
#define	WRITE_LS_STATUS       		4
//#define	READ_MS_STATUS       		5
#define	READ_LS_STATUS       		6

#define SCL_INT_FLAG				(1)
#define SDA_INT_FLAG				(2)

uint32_t CheckCunt = 0;
uint8_t BitCount;
uint8_t IicVal;
uint8_t SdaTmp;
uint8_t Status = IDLE_STATUS;
uint8_t MsByte;
uint8_t LsByte;

uint8_t IICRegTab[TABLE_LENGTH];/**<IIC REG TABLE*/
uint8_t RegIndex = 0;

/**
 * @brief  iic start to
 * @param  NONE
 * @return NONE
 */
void IICStatusInit(void)
{
	SdaPinInit();
	SclPinInit();
	SclSetTrigger(POSEDGE);     
	SdaSetTrigger(NEGEDGE);
    SdaIntEn();
    SclIntDis();
    GpioInterruptInit();
	CheckCunt = 0;
}


/**
 * @brief  check bit
 * @param  None
 * @return bool:TRUE-ACK, FALSE-NAK
 */
bool IICCheckAck(void)
{
	return GetSdaInVal();
}


/**
 * @brief  send ack to master
 * @param  NONE
 * @return NONE
 */
void IICSendAck(void)
{
	SetSdaOutput();
	SdaOutputL();
}


/**
 * @brief  send nack to master
 * @param  NONE
 * @return NONE
 */
void IICSendNak(void)
{
	SetSdaOutput();
    SdaOutputH();
}


/**
 * @brief  iic slave device check start
 * @param  NONE
 * @return OK return iic start otherwise return FALSE
 */
uint8_t IICCheckStart(void)
{
	if(GetSclInVal())
	{
		return TRUE;
	}
	return FALSE;
}


/**
 * @brief  iic slave device check stop
 * @param  NONE
 * @return TRUE-STOP STATUS otherwise return FALSE
 */
uint8_t IICCheckStop(void)
{
	if(GetSclInVal())
	{
		return TRUE;
	}
	return FALSE;
}

/**
 * @brief  cheack current int flag was generated by (SCL OR SDA)
 * @param  NONE
 * @return 1-IIC_SCL 2- IIC_SDA 0-FALSE
 */
uint8_t IICIntFlagGet(void)
{
	if(GetIntStatus() & IIC_SCL)
	{
		SclIntStatusClear();
		return 1;
	}
	else if(GetIntStatus() & IIC_SDA)
	{
		SdaIntStatusClear();
		return 2;	
	}
	return FALSE;
}


/**
 * @brief  iic slave device init
 * @param  NONE
 * @return NONE
 */
void IICDeviceInit(uint8_t GpioPort, uint32_t Scl, uint32_t Sda)
{
    GPIO_PORT = GpioPort-'A';
    IIC_SCL   = 1<<Scl;
    IIC_SDA   = 1<<Sda;

    memset(IICRegTab, 0, sizeof(IICRegTab));
    IICStatusInit();
	Status = IDLE_STATUS; 
}

/**
 * @brief  iic slave device bus data proess
 * @param  NONE
 * @return NONE
 */
void IICDeviceRequestProcess(void)
{
	IICIntFlagGet();
	switch(Status)
	{
        //上电后先使能SDA中断，检查START产生的下降沿，且CLK为高
		case IDLE_STATUS:
			if(IICCheckStart())
			{
				SclIntEn(); //enable scl int and dis sda int
				SdaIntDis();
				IicVal = 0; 
				BitCount = 0;
				SetSdaInput();			
				Status = DEVICE_ID_STATUS;
			}
            break;

		//0 - 7 scl为上升沿中断，sda input,第7次set为低电平触发，
		//第八次 发送ACK 检查ID是读还是写，如果是读ID，切换到读状态，set为低电平触发，如果不是读BitCount++；
		//第九次检查ID是否写，如果是写，切换到reg状态，set为低电平触发
		case DEVICE_ID_STATUS:
			if(BitCount < 8)
			{
				if(GetSdaInVal())
				{
					IicVal |= (1 << (7 - BitCount));
				}
				else
				{
					IicVal &= ~(1 << (7 - BitCount));				
				}
				if(BitCount == 7)
				{
					SclSetTrigger(NEGEDGE);						
				}
				BitCount++;
				return;
			}
			if(BitCount == 8)
			{
				if(IicVal == DEVICE_READ_ADDR)
				{
					if(RegIndex < TABLE_LENGTH)
					{
						IICSendAck();
						LsByte = IICRegTab[RegIndex]; 
						//RegIndex++;  
						Status = READ_LS_STATUS;
					}
					else
					{
						IICSendNak();
						IICStatusInit();
						Status = IDLE_STATUS; 						
					}
					IicVal = 0;
					BitCount = 0;
					return;
				}
				else if(IicVal == DEVICE_WRITE_ADDR)
				{
					if(RegIndex < TABLE_LENGTH)
					{
						IICSendAck();
						SclSetTrigger(POSEDGE);
						BitCount++;					
					}
					else
					{
						IICSendNak();
						IicVal = 0;
						BitCount = 0;
						IICStatusInit();
						Status = IDLE_STATUS; 						
					}
					return;
				}
				else
				{
					BitCount = 0;
					IicVal = 0;
					IICStatusInit();
					Status = IDLE_STATUS; 					
					return;
				}
			}
			if(BitCount == 9)
			{
				BitCount = 0;
				IicVal = 0;
				while(GetSclInVal());			
				SetSdaInput();
				Status = REG_ADDR_STATUS;
				return;
			}
            break;
			
        case REG_ADDR_STATUS:
			if(BitCount < 8)
			{
				if(GetSdaInVal())
				{
					IicVal |= (1 << (7 - BitCount));
				}
				else
				{
					IicVal &= ~(1 << (7 - BitCount));				
				}
				if(BitCount == 7)
				{
					SclSetTrigger(NEGEDGE);
					RegIndex = IicVal;		
				}
				BitCount++;
				return;
			}
			if(BitCount == 8)
			{
				if(RegIndex < TABLE_LENGTH)
				{
					IICSendAck();
					BitCount++;
				}
				else
				{
					IICSendNak();
					BitCount = 0;
					IicVal = 0;
					IICStatusInit();
					Status = IDLE_STATUS;
				}
				return;
			}
			if(BitCount == 9)
			{
				SclSetTrigger(POSEDGE);
				BitCount = 0;
				while(GetSclInVal());
				SetSdaInput();
				Status = WRITE_LS_STATUS;
				return;
			}
            break;
			
        case WRITE_LS_STATUS:
			SdaTmp = GetSdaInVal();
			if(BitCount == 0)
			{
				while(GetSclInVal())
				{
					if(SdaTmp != GetSdaInVal())
					{
						BitCount = 0;
						IicVal = 0;
						if(SdaTmp)
						{							
							SetSdaInput(); 
							Status = DEVICE_ID_STATUS;
							return; 
						}
						else
						{
                            IICStatusInit();  							
                            Status = IDLE_STATUS;
                            return; 
						}
					}
					CheckCunt++;
					if(CheckCunt == 0xF4240)//10ms
					{
						IICStatusInit();  							
						Status = IDLE_STATUS; 
						return; 
					}
				}
			}
			if(BitCount < 8)
            {
				if(SdaTmp)
				{
					IicVal |= (1 << (7 - BitCount));
				}
				else
				{
					IicVal &= ~(1 <<(7 - BitCount));	
				}
				if(BitCount == 7)
				{
					SclSetTrigger(NEGEDGE);
					LsByte = IicVal;
					if(RegIndex<TABLE_LENGTH && !gIICMsgQueueFull)//防止地址超出   破坏其他内存空间
					{
						gIICMsgQueue[gIICMsgQueueTail].index = RegIndex;
						gIICMsgQueue[gIICMsgQueueTail].value = LsByte;
                        gIICMsgQueueTail++;
						if (gIICMsgQueueTail==IIC_MSG_QUEUE_LENGTH)
							gIICMsgQueueTail = 0;
						if (gIICMsgQueueTail==gIICMsgQueueHead)
							gIICMsgQueueFull = 1;
																					
					}
				}
				BitCount++;
				return;
			}
			if(BitCount == 8)
			{
				if(RegIndex < TABLE_LENGTH)
				{
					IICSendAck();
					BitCount++;
					RegIndex++;
				}
				else
				{
					IICSendNak();
					BitCount = 0;
					IicVal = 0;
					IICStatusInit();
					Status = IDLE_STATUS;
				}
				return;
			}
			if(BitCount == 9)
			{
				SclSetTrigger(POSEDGE);
				BitCount = 0;
				while(GetSclInVal());
				SetSdaInput();
				Status = WRITE_LS_STATUS;
				return;	
			}
			break;						
				
		case READ_LS_STATUS:
			if(BitCount < 8)
			{
				SetSdaOutput();
				if(LsByte & 0x80)
				{
					SdaOutputH();
				}
				else
				{
					SdaOutputL();	
				}
				LsByte <<= 1;
				BitCount++;
				return;
			}
			if(BitCount == 8)
			{
				SclSetTrigger(POSEDGE);
				BitCount++;
				SetSdaInput();
				return;
			}
			if(BitCount == 9)
			{
				if(GetSdaInVal())//STOP了  
				{
					BitCount = 0;
					IICStatusInit();
					Status = IDLE_STATUS;
				}
				else//继续读取
				{
					SclSetTrigger(NEGEDGE);
					BitCount = 0;
					RegIndex++;//读取的为下一个地址的数据
					if(RegIndex < TABLE_LENGTH)
					{
						LsByte = IICRegTab[RegIndex];
						while(GetSclInVal());
						SetSdaInput();						
						Status = READ_LS_STATUS;
					}
					else
					{
						BitCount = 0;
						IicVal = 0;
						IICStatusInit();
						Status = IDLE_STATUS;
					}					
				}
				return;	
			}
			break;
               
        default:
            break;
	}
}


/**
 * @brief  Judge the queue is full or not
 * @param  NONE
 * @return TRUE-empty FALSE-not empty
 */
uint8_t IICMsgQueueIsEmpty(void)
{
	return (gIICMsgQueueHead == gIICMsgQueueTail) ? TRUE : FALSE;
}


/**
 * @brief  Get register index from queue buffer
 * @param  Index  register index
 * @param  Value  register value
 * @return Index and Value
 */
void IICMsgQueueDataGet(uint8_t* Index, uint8_t* Value)
{
    *Index = gIICMsgQueue[gIICMsgQueueHead].index;
    *Value = gIICMsgQueue[gIICMsgQueueHead].value;

    gIICMsgQueueHead++;

	if (gIICMsgQueueHead==IIC_MSG_QUEUE_LENGTH)
		gIICMsgQueueHead = 0;
	if (gIICMsgQueueHead!=gIICMsgQueueTail)
		gIICMsgQueueFull = 0;
}

bool IICMsgQueueDataSet(uint8_t Index, uint8_t Value)
{
    if(Index < TABLE_LENGTH && !gIICMsgQueueFull)//防止地址超出   破坏其他内存空间
    {
        gIICMsgQueue[gIICMsgQueueTail].index = Index;
        gIICMsgQueue[gIICMsgQueueTail].value = Value;
        gIICMsgQueueTail++;
        if (gIICMsgQueueTail == IIC_MSG_QUEUE_LENGTH)
            gIICMsgQueueTail = 0;
        if (gIICMsgQueueTail == gIICMsgQueueHead)
            gIICMsgQueueFull = 1;
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}
//

uint16_t IICRegTabGet(uint16_t Index)
{
    return IICRegTab[Index];
}

void IICRegTabSet(uint16_t Index, uint16_t Value)
{
    IICRegTab[Index] = Value;
}

void IICMsgQueueDataProcess(void)
{
    uint8_t Cmd;
	uint8_t Val;	

	if(IICMsgQueueIsEmpty())
	{
		return;
	}
	IICMsgQueueDataGet(&Cmd,&Val);
	//.......
	//user can add application code here
	//........
}
#endif
#endif

