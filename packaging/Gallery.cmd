@echo off
setlocal
pushd "%~dp0.."
if not exist obj mkdir obj
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" (
 for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do call "%%i\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo
)
cl.exe /nologo /std:c++20 /utf-8 /Od /EHsc /W4 /MT /Fo:obj\Gallery.obj /Fe:obj\Gallery.exe packaging\Gallery.cpp /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib d2d1.lib shell32.lib dwmapi.lib iphlpapi.lib pdh.lib shcore.lib dxcore.lib || goto failed
obj\Gallery.exe || goto failed
python -B packaging\Gallery.py %* || goto failed
popd
exit /b 0
:failed
popd
exit /b 1
