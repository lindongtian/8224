从o26_download_v1.2版本开始，下载代码到0地址会把代码的size和crc加进来，下载代码到非0地址不会添加size和crc
之前的版本，下载代码会自动把代码的size和crc加进来，不判断下载地址。


AP82XX_PC_Tool.exe
是flash_bootPC升级工具界面
设备固件需支持Usbdevice检测，（SDK中CFG_UPGRADE_PC_EN编译开关开启），设备不要使用U盘，用usb线连接PC，等待识别。PC_Tool载入MVA包,点击开始升级。
同版本固件升级会失败，版本控制在user_config.h配置。
注意：升级用的MVA文件存放路径不要有中文；

upgrade_flash.exe
是flash_boot PC升级驱动，作为AP82XX_PC_Tool的底层执行逻辑；旨在方便用户自行开发工具界面或整合。


sbc_encoder.zip
是sbc编码器。

MVAssistant_V1.1.7
MVA升级文件制作工具


script文件夹中为提示音相关配套工具