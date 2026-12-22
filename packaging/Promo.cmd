@echo off
setlocal
pushd "%~dp0.."
if not exist obj mkdir obj
set "motion="
if /i "%~1"=="--motion" (
 where ffmpeg.exe >nul 2>&1 || goto failed
 set "motion=--motion"
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
 for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
)
cl.exe /nologo /std:c++20 /utf-8 /Od /EHsc /W4 /MT /Fo:obj\LaunchFrames.obj /Fe:obj\LaunchFrames.exe packaging\LaunchFrames.cpp /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib d2d1.lib shell32.lib dwmapi.lib iphlpapi.lib pdh.lib shcore.lib dxcore.lib || goto failed
obj\LaunchFrames.exe || goto failed
"%windir%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /optimize+ /out:obj\StoreScreens.exe packaging\StoreScreens.cs || goto failed
obj\StoreScreens.exe %motion% || goto failed
if not defined motion goto done
ffmpeg.exe -loglevel error -y -framerate 40/3 -i obj\Launch\hero\%%03d.png -filter_complex "[0:v]split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" -frames:v 96 -loop 0 docs\tiny-coworker.gif || goto failed
ffmpeg.exe -loglevel error -y -framerate 40/3 -i obj\Launch\short\%%03d.png -an -c:v libx264 -pix_fmt yuv420p -r 30 -crf 17 -preset veryfast -t 12 -movflags +faststart dist\Bytecat-Tiny-Coworker.mp4 || goto failed
:done
popd
exit /b 0
:failed
popd
exit /b 1
