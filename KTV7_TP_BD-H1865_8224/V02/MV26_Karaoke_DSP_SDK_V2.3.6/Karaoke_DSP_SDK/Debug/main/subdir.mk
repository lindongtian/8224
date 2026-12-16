################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../main/adc_sample.c \
../main/audio_effect.c \
../main/audio_effect_process.c \
../main/breakpoint.c \
../main/communication.c \
../main/ctrlvars.c \
../main/deepsleep.c \
../main/flash_boot.c \
../main/karaoke_dsp.c \
../main/power_management.c \
../main/sound_remind.c \
../main/upgrade.c 

OBJS += \
./main/adc_sample.o \
./main/audio_effect.o \
./main/audio_effect_process.o \
./main/breakpoint.o \
./main/communication.o \
./main/ctrlvars.o \
./main/deepsleep.o \
./main/flash_boot.o \
./main/karaoke_dsp.o \
./main/power_management.o \
./main/sound_remind.o \
./main/upgrade.o 

C_DEPS += \
./main/adc_sample.d \
./main/audio_effect.d \
./main/audio_effect_process.d \
./main/breakpoint.d \
./main/communication.d \
./main/ctrlvars.d \
./main/deepsleep.d \
./main/flash_boot.d \
./main/karaoke_dsp.d \
./main/power_management.d \
./main/sound_remind.d \
./main/upgrade.d 


# Each subdirectory must supply rules for building sources it contributes
main/%.o: ../main/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Andes C Compiler'
	$(CROSS_COMPILE)gcc -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/main" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/user" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/key" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/audio/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/mv_utils/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc/otg" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/cec/inc" -Og -mcmodel=medium -g3 -Wall -mcpu=d1088-spu -c -fmessage-length=0 -std=gnu99 -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


