@echo off
setlocal
pushd "%~dp0"
if not exist build mkdir build
for %%F in (CPU RAM GPU) do if not exist "build\%%F.pixel" copy /y "assets\%%F.pixel" "build\%%F.pixel" >nul
if not exist obj mkdir obj
if /i "%~1"=="Preview" goto preview
if /i not "%~1"=="Host" goto usage
set "TARGET=x64"
set "HOST_EXE=build\Bytecat-0.23.0.exe"
if /i "%~2"=="arm64" (
 set "TARGET=arm64"
 set "HOST_EXE=build\Bytecat-0.23.0-arm64.exe"
)
if /i "%VSCMD_ARG_TGT_ARCH%"=="%TARGET%" goto compile
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "TOOLS_ROOT=%%i"
if defined TOOLS_ROOT call "%TOOLS_ROOT%\Common7\Tools\VsDevCmd.bat" -arch=%TARGET% -host_arch=x64 -no_logo
:compile
if /i not "%VSCMD_ARG_TGT_ARCH%"=="%TARGET%" goto failure
where cl.exe >nul 2>&1
if errorlevel 1 (
 echo Run in x64 Developer PowerShell with MSVC and Windows 11 SDK installed.
 goto failure
)
if /i "%~2"=="--test" goto testhost
rc.exe /nologo /i packaging /fo obj\Bytecat.res packaging\Bytecat.rc
if errorlevel 1 goto failure
cl.exe /nologo /std:c++20 /utf-8 /O2 /EHsc /W4 /MT /Fo:obj\Main.obj /Fe:%HOST_EXE% host\Main.cpp obj\Bytecat.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib d2d1.lib shell32.lib dwmapi.lib iphlpapi.lib pdh.lib shcore.lib dxcore.lib
if errorlevel 1 goto failure
goto success
:testhost
cl.exe /nologo /std:c++20 /utf-8 /O2 /EHsc /W4 /MT /Fo:obj\Native.obj /Fe:obj\NativeTest.exe tests\Native.cpp /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib d2d1.lib shell32.lib dwmapi.lib iphlpapi.lib pdh.lib shcore.lib dxcore.lib
if errorlevel 1 goto failure
obj\NativeTest.exe %~3
if errorlevel 1 goto failure
goto success
:preview
"%windir%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /out:build\Preview.exe preview\Preview.cs
if errorlevel 1 goto failure
if /i not "%~2"=="--test" goto success
build\Preview.exe --test
if errorlevel 1 goto failure
type build\test.txt
goto success
:usage
echo Build.cmd Host or Build.cmd Preview [--test]
:failure
popd
exit /b 1
:success
popd
exit /b 0
