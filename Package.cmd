@echo off
setlocal
pushd "%~dp0"
if not exist obj\package mkdir obj\package
if not exist dist mkdir dist
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set "TOOLS_ROOT=%%i"
call "%TOOLS_ROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 -no_logo || goto fail
"%windir%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /out:obj\package\Icons.exe packaging\Icons.cs || goto fail
obj\package\Icons.exe || goto fail
call Build.cmd Host || goto fail
makecab /f packaging\Payload.ddf >obj\package\makecab.log || goto fail
cl /nologo /EHsc /std:c++20 /O2 /Fo:obj\package\Package.obj /Fe:obj\package\Package.exe packaging\Package.cpp msi.lib ole32.lib || goto fail
obj\package\Package.exe || goto fail
rc /nologo /d SETUP /i packaging /i obj\package /fo obj\package\Setup.res packaging\Bytecat.rc || goto fail
set "SETUP=dist\Bytecat-Setup-0.14.1-x64.exe"
cl /nologo /MT /std:c++20 /utf-8 /O2 /EHsc /Fo:obj\package\Setup.obj /Fe:%SETUP% packaging\Setup.cpp obj\package\Setup.res /link /MANIFEST:EMBED /SUBSYSTEM:WINDOWS user32.lib shell32.lib msi.lib ole32.lib comctl32.lib uuid.lib || goto fail
"%SETUP%" --verify
if errorlevel 1 goto fail
echo Verified %SETUP%
popd
exit /b 0
:fail
popd
exit /b 1
