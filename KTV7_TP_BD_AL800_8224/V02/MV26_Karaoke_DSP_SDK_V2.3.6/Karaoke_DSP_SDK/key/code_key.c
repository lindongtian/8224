#include <stdint.h>
#include "gpio.h"
#include "irqn.h"
#include "config.h"
#include "code_key.h"
#include "key_process.h"
#include "misc.h"
#include "user_config.h"
#include "ctrlvars.h"

#if CFG_CODE_KEY_EN

#define CODE_KEY_GPIO_A_BANK		(CODE_KEY1P_BANK)
#define CODE_KEY_GPIO_A_PIN         (CODE_KEY1P_PIN )
#define CODE_KEY_GPIO_B_BANK		(CODE_KEY1N_BANK)
#define CODE_KEY_GPIO_B_PIN         (CODE_KEY1N_PIN )

#define CODE_KEY_GPIO_A_PIN_MASK    (1 << CODE_KEY_GPIO_A_PIN)
#define CODE_KEY_GPIO_A_IE          ((CODE_KEY_GPIO_A_BANK - 'A') * 14 + GPIO_A_IE)
#define CODE_KEY_GPIO_A_OE          ((CODE_KEY_GPIO_A_BANK - 'A') * 14 + GPIO_A_OE)
#define CODE_KEY_GPIO_A_PU          ((CODE_KEY_GPIO_A_BANK - 'A') * 14 + GPIO_A_PU)
#define CODE_KEY_GPIO_A_PD          ((CODE_KEY_GPIO_A_BANK - 'A') * 14 + GPIO_A_PD)
#define CODE_KEY_GPIO_A_IN          ((CODE_KEY_GPIO_A_BANK - 'A') * 14 + GPIO_A_IN)
#define CODE_KEY_GPIO_A_INT         ((CODE_KEY_GPIO_A_BANK - 'A') *  5 + GPIO_A_INT)
#define CODE_KEY_GPIO_B_PIN_MASK    (1 << CODE_KEY_GPIO_B_PIN)
#define CODE_KEY_GPIO_B_IE          ((CODE_KEY_GPIO_B_BANK - 'A') * 14 + GPIO_A_IE)
#define CODE_KEY_GPIO_B_OE          ((CODE_KEY_GPIO_B_BANK - 'A') * 14 + GPIO_A_OE)
#define CODE_KEY_GPIO_B_PU          ((CODE_KEY_GPIO_B_BANK - 'A') * 14 + GPIO_A_PU)
#define CODE_KEY_GPIO_B_PD          ((CODE_KEY_GPIO_B_BANK - 'A') * 14 + GPIO_A_PD)
#define CODE_KEY_GPIO_B_IN          ((CODE_KEY_GPIO_B_BANK - 'A') * 14 + GPIO_A_IN)
#define CODE_KEY_GPIO_B_INT         ((CODE_KEY_GPIO_B_BANK - 'A') * 5  + GPIO_A_INT)

//clockwise rotation
//    ----|		   |--------|		 |-------------------
//A       |        |        |        |
//        |--------|        |--------|
//     -------|        |--------|		 |---------------
//B           |        |        |		 |
//            |--------|        |--------|
//counterclockwise rotation
//    --------|		   |--------|		 |---------------
//A           |		   |        |		 |
//            |--------|        |--------|
//     ---|        |--------|		 |-------------------
//B       |        |        |		 |
//        |--------|        |--------|

static uint8_t  ClockWiseCnt;
static uint8_t  CounterClockWiseCnt;

// Initialize coding key scan (GPIO) operation.
// Config interrupt at negative edge of signal-A
void CodeKeyInit(void)
{
	#if CFG_INT_MODE_EN
	//enable pull up resister.
	//GPIO_RegOneBitSet(CODE_KEY_GPIO_A_IE, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_A_OE, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitSet(CODE_KEY_GPIO_A_PU, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_A_PD, CODE_KEY_GPIO_A_PIN_MASK);

	//enable pull up resister.
    //GPIO_RegOneBitSet(CODE_KEY_GPIO_B_IE, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_B_OE, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitSet(CODE_KEY_GPIO_B_PU, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_B_PD, CODE_KEY_GPIO_B_PIN_MASK);

	//enable int
	//GPIO_INTEnable(CODE_KEY_GPIO_A_INT, CODE_KEY_GPIO_A_PIN_MASK, GPIO_NEG_EDGE_TRIGGER);
    GPIO_INTEnable(GPIO_A_INT, GPIO_INDEX8, GPIO_NEG_EDGE_TRIGGER);
	
	ClockWiseCnt        = 0;
	CounterClockWiseCnt = 0;

	//enable gpio irqc
	NVIC_EnableIRQ(Gpio_IRQn);
	#else
	//enable pull up resister.
	GPIO_RegOneBitSet(CODE_KEY_GPIO_A_IE, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_A_OE, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitSet(CODE_KEY_GPIO_A_PU, CODE_KEY_GPIO_A_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_A_PD, CODE_KEY_GPIO_A_PIN_MASK);

	//enable pull up resister.
    GPIO_RegOneBitSet(CODE_KEY_GPIO_B_IE, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_B_OE, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitSet(CODE_KEY_GPIO_B_PU, CODE_KEY_GPIO_B_PIN_MASK);
	GPIO_RegOneBitClear(CODE_KEY_GPIO_B_PD, CODE_KEY_GPIO_B_PIN_MASK);
	#endif
}

// Key process, image key value to key event.
int32_t CodeKeyScan(void)
{
#if CFG_INT_MODE_EN

	int32_t CodeKey = CODE_KEY_NONE;

	if(ClockWiseCnt)
	{
		CodeKey = CODE_KEY_FORWARD;
	}
	else if(CounterClockWiseCnt)
	{
		CodeKey = CODE_KEY_BACKWARD;
	}

	ClockWiseCnt        = 0;
	CounterClockWiseCnt = 0;

	return CodeKey;
#else
    int32_t CodeKey = CODE_KEY_NONE;
    if(gCtrlVars.CodeKey == CODE_KEY_FORWARD)
	{
		CodeKey = CODE_KEY_FORWARD;
	}
	else if(gCtrlVars.CodeKey == CODE_KEY_BACKWARD)
	{
		CodeKey = CODE_KEY_BACKWARD;
	}
	gCtrlVars.CodeKey = CODE_KEY_NONE;
	return CodeKey;

#endif
}


// Coding key signal-A interrupt.
#if CFG_INT_MODE_EN
__attribute__((section(".driver.isr"), weak)) void GpioInterrupt(void)
{
    #if CFG_CODE_KEY_EN
	if(GPIO_INTFlagGet(CODE_KEY_GPIO_A_INT) & CODE_KEY_GPIO_A_PIN_MASK)
	{
		GPIO_INTFlagClear(CODE_KEY_GPIO_A_INT, CODE_KEY_GPIO_A_PIN_MASK);

		if((GPIO_RegGet(CODE_KEY_GPIO_A_IN) & CODE_KEY_GPIO_A_PIN_MASK) || (ClockWiseCnt != 0) || (CounterClockWiseCnt != 0))
		{			
			return;
		}

		if(GPIO_RegGet(CODE_KEY_GPIO_B_IN) & CODE_KEY_GPIO_B_PIN_MASK)
		{
			//clockwise rotation
			ClockWiseCnt++;
		}
		else
		{
			//counterclockwise rotation
			CounterClockWiseCnt++;
		}
	}
    
    #endif
}
#else
void CodingKeyCheckInTimer(void)
{
	uint32_t   volA,volB;
	static uint32_t flag_reset = 0;
	
	volA = GPIO_RegGet(CODE_KEY_GPIO_B_IN) & CODE_KEY_GPIO_B_PIN_MASK;
	volB = GPIO_RegGet(CODE_KEY_GPIO_A_IN) & CODE_KEY_GPIO_A_PIN_MASK;

	if(volA && volB)
	{	
		flag_reset = 1 ;
	
	}								
	else if(volA == 0 && volB == 0)		
	{
		flag_reset = 2 ;

	}					
	else										
	{		
		if(flag_reset == 1)	
		{			
			if(volA)
			{
				//DBG(("JOG V+\n"));
				gCtrlVars.CodeKey = CODE_KEY_FORWARD; 				
			}
			else 
			{
				//DBG(("JOG V-\n"));
				gCtrlVars.CodeKey = CODE_KEY_BACKWARD; 
			}
			flag_reset = 0 ;
		}
		else if(flag_reset == 2)	
		{	
		    if(volA)
			{
				//DBG(("JOG V1-\n"));
				gCtrlVars.CodeKey = CODE_KEY_BACKWARD; 
				
			}
			else 
			{
				//DBG(("JOG V1+\n"));
				gCtrlVars.CodeKey = CODE_KEY_FORWARD; 
			}
			flag_reset = 0 ;
		}
	}
}

#endif
#endif
