echo y|del /F Karaoke_DSP_Remind.bin

MergeAudio2BinNew.exe -a 0xD0000

echo y|copy /y sound_remind_item.h ..\..\main\

echo y|rename  all.bin Karaoke_DSP_Remind.bin

echo y|copy /y Karaoke_DSP_Remind.bin ..\..\Debug\output

