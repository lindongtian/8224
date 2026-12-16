#ifndef _SLAVE_CMD_H_
#define _SLAVE_CMD_H_

#define BYTE0(val)			(((uint8_t*)(&val))[0])
#define BYTE1(val)			(((uint8_t*)(&val))[1])
#define BYTE2(val)			(((uint8_t*)(&val))[2])
#define BYTE3(val)			(((uint8_t*)(&val))[3])

#define WORD0(val)			(((uint16_t*)(&val))[0])
#define WORD1(val)			(((uint16_t*)(&val))[1])


extern uint8_t AP80XX_gSlaveCmd[];
#define gSlaveCmdData		(&AP80XX_gSlaveCmd[3]) 
#define gSlaveCmdCodeH		(AP80XX_gSlaveCmd[1]) 
#define gSlaveCmdCodeL		(AP80XX_gSlaveCmd[2])
extern uint32_t UpdateSoftTotalSize;
extern uint32_t UpdateSoftRecvLen;
extern bool UpdateDataSendEnFlag;
extern bool UpdateDataReadyFlag;

void SlaveUartInit(void);

void OnDataReceived(void);

bool AP80XX_SlaveRcvCmd(void);

void AP80XX_SlaveSendResp(uint16_t Cmd, uint8_t* Buf, uint8_t Len);

void UartSendHandle(char Len, ...);

void UartSendHandle_Version(uint8_t *buf, uint8_t len);

void UART1_Comm_Send_Process(uint8_t *buf, uint8_t len);


#endif
