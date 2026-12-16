################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../key/adc_key.c \
../key/adc_levels.c \
../key/code_key.c \
../key/gpio_key.c \
../key/ir_key.c \
../key/ir_nec_key.c \
../key/key_app.c \
../key/key_comm.c \
../key/key_process.c \
../key/soft_power.c 

OBJS += \
./key/adc_key.o \
./key/adc_levels.o \
./key/code_key.o \
./key/gpio_key.o \
./key/ir_key.o \
./key/ir_nec_key.o \
./key/key_app.o \
./key/key_comm.o \
./key/key_process.o \
./key/soft_power.o 

C_DEPS += \
./key/adc_key.d \
./key/adc_levels.d \
./key/code_key.d \
./key/gpio_key.d \
./key/ir_key.d \
./key/ir_nec_key.d \
./key/key_app.d \
./key/key_comm.d \
./key/key_process.d \
./key/soft_power.d 


# Each subdirectory must supply rules for building sources it contributes
key/%.o: ../key/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Andes C Compiler'
	$(CROSS_COMPILE)gcc -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/main" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/user" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/key" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/audio/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/mv_utils/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc/otg" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/cec/inc" -Og -mcmodel=medium -g3 -Wall -mcpu=d1088-spu -c -fmessage-length=0 -std=gnu99 -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


