@echo off
:: 复制文件到上一层文件夹
copy "Karaoke_DSP_SDK\Debug\output\Karaoke_DSP_SDK.bin" ..\
copy "Karaoke_DSP_SDK\tools\script\Karaoke_DSP_Remind.bin" ..\
:: 找到上一层文件夹�?�?一�? .MVA 文件的名字并存储到变�? name
pushd ..\
for /R %%f in (*.MVA) do (
    set "name=%%~nf"
    goto :break
)
:break
popd
:: 使用找到�? .MVA 文件名压缩文�?
pushd ..\
if defined name (
    tar -a -c -f "%name%.zip" Karaoke_DSP_SDK.bin Karaoke_DSP_Remind.bin "*.MVA"
)