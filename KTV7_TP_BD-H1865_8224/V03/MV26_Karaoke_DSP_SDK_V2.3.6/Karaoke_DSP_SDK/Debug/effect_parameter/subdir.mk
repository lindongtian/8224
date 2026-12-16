################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../effect_parameter/DianYin.c \
../effect_parameter/HanMai.c \
../effect_parameter/HunXiang.c \
../effect_parameter/HunXiang2.c \
../effect_parameter/MoYin.c \
../effect_parameter/NanBianNv.c \
../effect_parameter/NvBianNan.c \
../effect_parameter/ShiNei.c \
../effect_parameter/ShiWai.c \
../effect_parameter/UsbMicNS.c \
../effect_parameter/WaWaYin.c \
../effect_parameter/beep.c 

OBJS += \
./effect_parameter/DianYin.o \
./effect_parameter/HanMai.o \
./effect_parameter/HunXiang.o \
./effect_parameter/HunXiang2.o \
./effect_parameter/MoYin.o \
./effect_parameter/NanBianNv.o \
./effect_parameter/NvBianNan.o \
./effect_parameter/ShiNei.o \
./effect_parameter/ShiWai.o \
./effect_parameter/UsbMicNS.o \
./effect_parameter/WaWaYin.o \
./effect_parameter/beep.o 

C_DEPS += \
./effect_parameter/DianYin.d \
./effect_parameter/HanMai.d \
./effect_parameter/HunXiang.d \
./effect_parameter/HunXiang2.d \
./effect_parameter/MoYin.d \
./effect_parameter/NanBianNv.d \
./effect_parameter/NvBianNan.d \
./effect_parameter/ShiNei.d \
./effect_parameter/ShiWai.d \
./effect_parameter/UsbMicNS.d \
./effect_parameter/WaWaYin.d \
./effect_parameter/beep.d 


# Each subdirectory must supply rules for building sources it contributes
effect_parameter/%.o: ../effect_parameter/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Andes C Compiler'
	$(CROSS_COMPILE)gcc -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/main" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/user" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/key" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/audio/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/mv_utils/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/driver/driver_api/inc/otg" -I"/cygdrive/E/work/A204 TP/KTV7/KTV7_TP_BD-H1865_8224/MV26_Karaoke_DSP_SDK_V2.3.6/Karaoke_DSP_SDK/middleware/cec/inc" -Og -mcmodel=medium -g3 -Wall -mcpu=d1088-spu -c -fmessage-length=0 -std=gnu99 -ffunction-sections -fdata-sections -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.d) $(@:%.o=%.o)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


