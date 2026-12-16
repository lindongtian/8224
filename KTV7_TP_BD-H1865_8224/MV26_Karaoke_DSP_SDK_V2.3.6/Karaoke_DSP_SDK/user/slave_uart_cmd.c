#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "type.h"
#include <nds32_intrinsic.h>
#include "gpio.h"
#include "uarts.h"
#include "irqn.h"
#include "dma.h"
#include "uarts_interface.h"
#include "timeout.h"
#include "debug.h"
#include "config.h"
#include "ctrlvars.h"
#include "user_config.h"
#include "slave_uart_cmd.h"


#if	CFG_SLAVE_UART_EN

#if CFG_UART_DMA_MODE_EN
uint8_t  slave_buf[1024];
uint32_t slave_buf_w = 0;
#endif

#if CFG_UART_MCU_MODE_EN
#define AP80XX_MAX_CMD_DATA_LEN	32					            	//命令数据域最大长度
#define AP80XX_RX_QUEUE_LENGTH 	(AP80XX_MAX_CMD_DATA_LEN + 10)		//串口中断接收缓冲区长度

static uint8_t RxQueue[AP80XX_RX_QUEUE_LENGTH];
static uint8_t RxQueueHead;
static uint8_t RxQueueTail;

uint8_t AP80XX_gSlaveCmd[AP80XX_MAX_CMD_DATA_LEN + 3];					//长度域、命令码域、数据域
static int8_t AP80XX_SlaveRxIndex;
#endif

#if CFG_UART_DMA_MODE_EN
void UART0_DMA_Communication_Init(uint8_t *s_tx_buf, uint32_t s_tx_len, uint8_t *s_rx_buf, uint32_t s_rx_len)
{
	if(DMA_CircularConfig(PERIPHERAL_ID_UART0_RX, 0, s_tx_buf, s_tx_len) != DMA_OK)
	{
		return;
	}
	DMA_ChannelEnable(PERIPHERAL_ID_UART0_RX);
	UART0_IOCtl(UART_IOCTL_DMA_RX_EN, 1);


	if(DMA_CircularConfig(PERIPHERAL_ID_UART0_TX, 0, s_rx_buf, s_rx_len) != DMA_OK)
	{
		return;
	}
	DMA_ChannelEnable(PERIPHERAL_ID_UART0_TX);
    UART0_IOCtl(UART_IOCTL_DMA_TX_EN, 1);
	
}

void UART0_Slave_Receive_Process(void)
{
	uint32_t len;
	len = DMA_CircularDataLenGet(PERIPHERAL_ID_UART0_RX);
	if(len > 0)
	{
		len = (len + slave_buf_w) > 1024? (1024 - slave_buf_w) : len;
		DMA_CircularDataGet(PERIPHERAL_ID_UART0_RX, &slave_buf[slave_buf_w], len);

//		DBG("Message: ");
//		for(i = 0; i < len; i++)
//		{
//			DBG("0x%02x, ", slave_buf[slave_buf_w+i]);
//		}
//		DBG("\n");
		//////Communication_Effect_Process(slave_buf_w + len);
	}
}

#endif

// Initialize 8051 ex UART
void SlaveUartInit(void)
{	
    #if (SLAVE_UART_IO == SLAVE_UART0_N0)
	GPIO_PortAModeSet(CFG_UART_SLAVE_TX_PIN, CFG_UART_SLAVE_TX_PIN_MUX_SEL); //A13 UART TX
    GPIO_PortAModeSet(CFG_UART_SLAVE_RX_PIN, CFG_UART_SLAVE_RX_PIN_MUX_SEL); //A14 UART RX
    UARTS_Init(0, 115200, 8, 0, 1);
    #else
	GPIO_PortBModeSet(CFG_UART_SLAVE_TX_PIN, CFG_UART_SLAVE_TX_PIN_MUX_SEL); 
    GPIO_PortBModeSet(CFG_UART_SLAVE_RX_PIN, CFG_UART_SLAVE_RX_PIN_MUX_SEL); 
	UARTS_Init(1, 115200, 8, 0, 1);
	#endif	
	
	#if CFG_UART_DMA_MODE_EN
	slave_buf_w = 0;
	memset(slave_buf, 0, sizeof(slave_buf));
	UART0_DMA_Communication_Init((void *)CFG_UART_SLAVE_RX_FIFO_ADDR, CFG_UART_SLAVE_RX_FIFO_SIZE, (void *)CFG_UART_SLAVE_TX_FIFO_ADDR, CFG_UART_SLAVE_TX_FIFO_SIZE);
    #endif

	#if CFG_UART_MCU_MODE_EN
	RxQueueHead = 0;
	RxQueueTail = 0;
	AP80XX_SlaveRxIndex = 0;
	#if (SLAVE_UART_IO == SLAVE_UART0_N0)
	NVIC_EnableIRQ(UART0_IRQn);
    UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXINT_SET, 1);
    UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXINT_CLR, 1);
    UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXFIFO_CLR, 1);
	UARTS_Send(UART_PORT0,(uint8_t *)"START...",8,100);
	#else
	NVIC_EnableIRQ(UART1_IRQn);
    UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXINT_SET, 1);
    UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXINT_CLR, 1);
    UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXFIFO_CLR, 1);
	UARTS_Send(UART_PORT1,(uint8_t *)"START...",8,100);
	#endif
	#endif
}

#if CFG_UART_MCU_MODE_EN
static uint8_t GetRxQueueLen(void)
{
	return ((RxQueueTail + AP80XX_RX_QUEUE_LENGTH - RxQueueHead) % AP80XX_RX_QUEUE_LENGTH);
}

uint8_t GetRxQueueData(void)
{
	uint8_t val;

	val = RxQueue[RxQueueHead];
	RxQueueHead = ((RxQueueHead + 1) % AP80XX_RX_QUEUE_LENGTH);
	return val;
}

//	Uart received event handle function
void OnDataReceived(void)
{
	uint8_t Temp;
	
//#ifdef SELECT_BUART_COM
	//BuartRecv(&Temp, 1, 0);
//#else	
	//FuartRecvByte(&Temp);
//#endif	
#if (SLAVE_UART_IO == SLAVE_UART0_N0)
    UART0_RecvByte(&Temp);
#else
    UART1_RecvByte(&Temp);
#endif
	if(((RxQueueTail + 1) % AP80XX_RX_QUEUE_LENGTH) != RxQueueHead)		//queue is not full
	{		
		RxQueue[RxQueueTail++] = Temp;			                        //save data into queue
		RxQueueTail %= AP80XX_RX_QUEUE_LENGTH;		                    //queue tail++		
	}
	
    //BuartSend(&Temp, 1);
}

__attribute__((section(".driver.isr")))
#if (SLAVE_UART_IO == SLAVE_UART0_N0)
void UART0_Interrupt(void)
{
    if(UARTS_IOCTL(UART_PORT0, UART_IOCTL_DMA_RX_GET_EN, 0) != 1)
    {
        if(UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXSTAT_GET, 1) & 0x01)
        {
        	UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXINT_CLR, 1);
			OnDataReceived();
			//int32_t _result;
			//uint8_t rxdata;
			//UART0_RecvByte(&rxdata);
			//Buf_GetRoomLeft(&g_dma_ring_buf, _result);
			//if(_result >0) {
			//	Buf_Push_Multi(&g_dma_ring_buf,&rxdata,1, 0);
			//}
			//else
			//{
			//	DBG("uart ring buffer overflow\n");
			//}
		}
    }
	if( UARTS_IOCTL(UART_PORT0, UART_IOCTL_RX_ERR_INT_GET, 0)
		&& (UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXSTAT_GET, 0) & 0x1C))//ERROR INT
	{
        UARTS_IOCTL(UART_PORT0, UART_IOCTL_RX_ERR_CLR, 1);
        UARTS_IOCTL(UART_PORT0,UART_IOCTL_TXFIFO_CLR, 1);
        UARTS_IOCTL(UART_PORT0,UART_IOCTL_RXFIFO_CLR, 1);
    }

    if(UARTS_IOCTL(UART_PORT0, UART_IOCTL_TXSTAT_GET, 0)) { //发送中断
        UARTS_IOCTL(UART_PORT0, UART_IOCTL_TXINT_CLR, 1);
    }

    if(UARTS_IOCTL(UART_PORT0, UART_IOCTL_RXSTAT_GET, 0) & 0x02) { //OVERTIME INT
        UARTS_IOCTL(UART_PORT0, UART_IOCTL_OVERTIME_CLR, 1);
    }
}

#else
void UART1_Interrupt(void)
{
    if(UARTS_IOCTL(UART_PORT1, UART_IOCTL_DMA_RX_GET_EN, 0) != 1)
    {
        if(UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXSTAT_GET, 1) & 0x01)
        {
        	UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXINT_CLR, 1);
			OnDataReceived();
			//int32_t _result;
			//uint8_t rxdata;
			//UART0_RecvByte(&rxdata);
			//Buf_GetRoomLeft(&g_dma_ring_buf, _result);
			//if(_result >0) {
			//	Buf_Push_Multi(&g_dma_ring_buf,&rxdata,1, 0);
			//}
			//else
			//{
			//	DBG("uart ring buffer overflow\n");
			//}
		}
    }
	if( UARTS_IOCTL(UART_PORT1, UART_IOCTL_RX_ERR_INT_GET, 0)
		&& (UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXSTAT_GET, 0) & 0x1C))//ERROR INT
	{
        UARTS_IOCTL(UART_PORT1, UART_IOCTL_RX_ERR_CLR, 1);
        UARTS_IOCTL(UART_PORT1,UART_IOCTL_TXFIFO_CLR, 1);
        UARTS_IOCTL(UART_PORT1,UART_IOCTL_RXFIFO_CLR, 1);
    }

    if(UARTS_IOCTL(UART_PORT1, UART_IOCTL_TXSTAT_GET, 0)) { //发送中断
        UARTS_IOCTL(UART_PORT1, UART_IOCTL_TXINT_CLR, 1);
    }

    if(UARTS_IOCTL(UART_PORT1, UART_IOCTL_RXSTAT_GET, 0) & 0x02) { //OVERTIME INT
        UARTS_IOCTL(UART_PORT1, UART_IOCTL_OVERTIME_CLR, 1);
    }
}
#endif

bool AP80XX_SlaveRcvCmd(void)
{
	uint8_t Temp;
	uint8_t CheckSum;
	uint8_t i,a;
	TIMER Timer;
	static uint8_t  Cnt = 0;
	#if CFG_UART_UPGRADE_EN
    static uint16_t TempRecvDataLen = 0;
    #endif
	
	//TimeOutSet(&Timer, 800);
	while(GetRxQueueLen() > 0)
	{	
        // 从UART0接收队列读取一个字节
        Temp = GetRxQueueData();
        DBG("Uart0GetRxQueueData = 0x%02X\n", Temp);      

        if(AP80XX_SlaveRxIndex == 0)
        {
            if(Temp == 0xAA) // 起始字节1
            {
		AP80XX_gSlaveCmd[0] = Temp;
                AP80XX_SlaveRxIndex = 1;
            }
			else
			{
				AP80XX_SlaveRxIndex = 0;
				return FALSE;
			}
			DBG("Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
        }
        else if(AP80XX_SlaveRxIndex == 1)
        {
            if(Temp == 0xA6 || Temp == 0xA8 || Temp == 0x55) // 起始字节2
            {
				AP80XX_gSlaveCmd[1] = Temp;
                AP80XX_SlaveRxIndex = 2;
            }
			else
			{
				AP80XX_SlaveRxIndex = 0;
				return FALSE;
			}
			DBG("Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
        }
		else if(AP80XX_gSlaveCmd[1] == 0XA6 || AP80XX_gSlaveCmd[1] == 0xA8)
		{
			AP80XX_gSlaveCmd[AP80XX_SlaveRxIndex] = Temp;
			
			//if(Uart0_SlaveRxIndex < Uart0_RCv_Data[3] + 5)
			{
				AP80XX_SlaveRxIndex++;
				DBG("Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
			}

			if(AP80XX_SlaveRxIndex == AP80XX_gSlaveCmd[3] + 5)
			{
				
				if(AP80XX_gSlaveCmd[AP80XX_SlaveRxIndex - 1] == 0xEF) 
				{
					DBG("0xEF_Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
					AP80XX_SlaveRxIndex = 0;
					gCtrlVars.uart_switch_flag = 2;
					return TRUE;
				}
			}
			else if(AP80XX_SlaveRxIndex > AP80XX_gSlaveCmd[3] + 5)
			{
				DBG("MAX_Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
					AP80XX_SlaveRxIndex = 0;
					return FALSE;
			}
		}
		else if(AP80XX_gSlaveCmd[1] == 0x55)
		{
			AP80XX_gSlaveCmd[AP80XX_SlaveRxIndex] = Temp;

			//if(Uart0_SlaveRxIndex < 4)
			{
				AP80XX_SlaveRxIndex++;
					DBG("Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
			}
			
			if(AP80XX_SlaveRxIndex == 4)
			{
				
				if(AP80XX_gSlaveCmd[3] == 0xEF)
				{
					AP80XX_SlaveRxIndex = 0;
					DBG("0xEF_Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
					gCtrlVars.uart_switch_flag = 1;
					return TRUE;
				}
				else
				{
					AP80XX_SlaveRxIndex = 0;
					DBG("MAX_Uart0_SlaveRxIndex = %d \n",AP80XX_SlaveRxIndex);
					return FALSE;
				}
			}
		}
            
	
    }
	return FALSE;
}
#endif

//----------------------------------------------
void AP80XX_SlaveSendResp(uint16_t Cmd, uint8_t* Buf, uint8_t Len)
{

	uint8_t CheckSum;
	uint8_t RespHead[5];
	uint8_t LenTemp;
	CheckSum = Len + (BYTE1(Cmd) | 0x80) + BYTE0(Cmd);
	LenTemp = Len;
	while(LenTemp)
	{
		CheckSum += Buf[LenTemp - 1];
		LenTemp--;
	}
	CheckSum = 0 - CheckSum;
	RespHead[0] = 0x55;
	RespHead[1] = 0xAA;
	RespHead[2] = Len;
	RespHead[3] = (BYTE1(Cmd) | 0x80);
	RespHead[4] = (BYTE0(Cmd));
	//SppSendData(RespHead, 5);
#if CFG_UART_DMA_MODE_EN
	DMA_CircularDataPut(PERIPHERAL_ID_UART0_TX, RespHead, 5);
#endif
#if CFG_UART_MCU_MODE_EN
#if (SLAVE_UART_IO == SLAVE_UART0_N0)
	UARTS_Send(UART_PORT0,RespHead,5,5);
#else
    UARTS_Send(UART_PORT1,RespHead,5,5);
#endif
#endif
	if(Len)
	{
#if CFG_UART_DMA_MODE_EN
		DMA_CircularDataPut(PERIPHERAL_ID_UART0_TX, Buf, Len);
#endif
#if CFG_UART_MCU_MODE_EN
#if (SLAVE_UART_IO == SLAVE_UART0_N0)
		UARTS_Send(UART_PORT0,Buf,Len,5);
#else
		UARTS_Send(UART_PORT1,Buf,Len,5);
#endif
#endif
	}
	//SppSendData(&CheckSum, 1);
#if CFG_UART_DMA_MODE_EN
	DMA_CircularDataPut(PERIPHERAL_ID_UART0_TX, &CheckSum, 1);
#endif
#if CFG_UART_MCU_MODE_EN
#if (SLAVE_UART_IO == SLAVE_UART0_N0)
    UARTS_Send(UART_PORT0,&CheckSum,1,5);
#else
    UARTS_Send(UART_PORT1,&CheckSum,1,5);
#endif
#endif
}
#endif

#define TxHEAD 0xAA
#define TxENDING 0xEF

void UartSendHandle(char Len, ...)
{
    uint8_t i;

    uint8_t VerifyData = 0;
    static uint8_t SendData = 0;
    static uint8_t send_init=0;

   if(send_init==0)
   	{
	send_init=1;
   }
	
    va_list list;					// 声明特殊类型变量

    va_start(list, Len);	// 初始化特殊变量

    UARTS_SendByte(UART_PORT1, TxHEAD);	//发送头数据
//    Delaytimes(5);

    //UARTS_SendByte(UART1, Len + 1); 	//长度
//    Delaytimes(5);

    for(i = 0; i < Len; i++)
    {
        SendData  = va_arg(list, int);		// 每次调用va_arg都会得到下一个形参值
//        VerifyData += SendData;
        UARTS_SendByte(UART_PORT1, SendData);
//        Delaytimes(5);
    }


	
 //   VerifyData += TxHEAD;
  //  VerifyData += (Len + 1);

    UARTS_SendByte(UART_PORT1, TxENDING);	//结尾

    va_end(list);													// 不定长形参函数的最后需要调用这个解除
}


void UartSendHandle_Version(uint8_t *buf, uint8_t len)
{

    UARTS_SendByte(UART_PORT1, 0x3F);	//发送头数据

    UARTS_SendByte(UART_PORT1, 0x13);	//发送头数据

	UART1_Comm_Send_Process(buf,len);

    UARTS_SendByte(UART_PORT1, TxENDING);	//结尾

}



void UART1_Comm_Send_Process(uint8_t *buf, uint8_t len) {
    UARTS_Send(1, buf, len, 100);
}
