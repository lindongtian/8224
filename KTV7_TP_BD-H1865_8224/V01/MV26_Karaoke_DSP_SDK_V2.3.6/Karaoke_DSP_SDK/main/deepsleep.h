#ifndef __DEEPSLEEP_H__
#define __DEEPSLEEP_H__

#ifdef __cplusplus
extern "C" {
#endif//__cplusplus

void SystermGPIOWakeupConfig(uint32_t source, uint32_t gpio, uint8_t edge);
void SystermIRWakeupConfig(uint32_t source, uint32_t gpio, uint8_t edge);
//void SystermRTCWakeupConfig(uint8_t alarm_clock);

void SystermDeepSleepConfig(void);

void DeepSleeping(void);

void SleepAgainConfig(void);
bool SystermWackupSourceCheck(void);

void SystermWakeupConfig();

#ifdef __cplusplus
}
#endif//__cplusplus

#endif/*__BREAKPOINT_H_*/
