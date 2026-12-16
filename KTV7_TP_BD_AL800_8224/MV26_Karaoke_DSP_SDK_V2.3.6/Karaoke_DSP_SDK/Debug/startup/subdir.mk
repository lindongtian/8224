################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../startup/init-default.c \
../startup/interrupt.c \
../startup/retarget.c 

S_UPPER_SRCS += \
../startup/crt0.S 

OBJS += \
./startup/crt0.o \
./startup/init-default.o \
./startup/interrupt.o \
./startup/retarget.o 

C_DEPS += \
./startup/init-default.d \
./startup/interrupt.d \
./startup/retarget.d 

S_UPPER_DEPS += \
./startup/crt0.d 


# Each subdirectory must supply rules for building sources it contributes
startup/%.o: ../startup/%.S
	@echo 'Building file: $<'
	@echo 'Invoking: Andes C Compiler'
	$(CROSS_COMPILE)gcc -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/main" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/user" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/key" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/audio/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/mv_utils/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc/otg" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/cec/inc" -Og -mcmodel=medium -g3 -Wall -mcpu=d1088-spu -c -fmessage-length=0 -std=gnu99 -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '

startup/%.o: ../startup/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Andes C Compiler'
	$(CROSS_COMPILE)gcc -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/main" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/user" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/key" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/audio/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/mv_utils/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc/otg" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD_AL800_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/cec/inc" -Og -mcmodel=medium -g3 -Wall -mcpu=d1088-spu -c -fmessage-length=0 -std=gnu99 -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


