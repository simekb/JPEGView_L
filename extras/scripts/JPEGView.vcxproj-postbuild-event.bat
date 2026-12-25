@echo off

setlocal

REM The copying of DLLs was formerly the primary function of the Post-Build Event
REM but localization, generating, and copying things around from different places is necessary to avoid duplication

REM NOTE: this batch file does not fail on error, it will continue processing (just like the way the built-in post-build event works)


IF /I "%~4" EQU "" (
	echo ERROR: This batch file is meant to be run from src\JPEGView vcxproj's Post-Build Event
	echo;
	echo    It requires VS Macro parameters to function properly.
	exit /b 1
)

REM ----------- VARIABLES FROM Visual Studio -----------
REM these match the order in the call from post-build event

REM 32 or 64
SET PLATFORM_ARCHITECTURE=%~1

REM base name of the project, to detect if we're building the VS2017 version
SET PROJECT_NAME=%~2

REM absolute path to src\JPEGView, with trailing "\"
SET PROJECT_DIR=%~3

REM absolute path to the output dir (target to copy to) with trailing backslash
SET OUT_DIR_FULL_PATH=%~4


REM print the output
echo ----- Post-Build batch file: %0 -----
echo %% PLATFORM_ARCHITECTURE=%PLATFORM_ARCHITECTURE%
echo %% PROJECT_NAME=%PROJECT_NAME%
echo %% PROJECT_DIR=%PROJECT_DIR%
echo %% OUT_DIR_FULL_PATH=%OUT_DIR_FULL_PATH%



REM ----------- COPY COMMON CONFIG FILES -----------
REM these are common across all builds, regardless of architecture or version
echo + XCopy Config\* ...
xcopy "%PROJECT_DIR%Config\*" "%OUT_DIR_FULL_PATH%" /Y /C /D
echo ~ ErrorLevel: %ErrorLevel%

echo + XCopy LICENSE.txt ...
xcopy "%PROJECT_DIR%..\..\LICENSE.txt" "%OUT_DIR_FULL_PATH%" /Y /D
echo ~ ErrorLevel: %ErrorLevel%

REM the installer packages these too, so a plain solution build needs them
FOR %%F IN (CHANGELOG.txt HowToInstall.txt HowToInstall_ru.txt) DO (
	echo + XCopy %%F ...
	xcopy "%PROJECT_DIR%..\..\%%F" "%OUT_DIR_FULL_PATH%" /Y /D
)


REM ----------- COPY 7-ZIP -----------
REM the other libraries are linked statically
SET VCPKG_INSTALLED=%PROJECT_DIR%..\..\vcpkg_installed\x64-jpegview
echo + Copy 7z.dll ...
copy /Y "%VCPKG_INSTALLED%\bin\7zip.dll" "%OUT_DIR_FULL_PATH%7z.dll"
IF ERRORLEVEL 1 exit /b 1

echo + Collect library licenses ...
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0collect-licenses.ps1" -Installed "%VCPKG_INSTALLED%" -OutFile "%OUT_DIR_FULL_PATH%THIRD-PARTY-LICENSES.txt"
exit /b %ErrorLevel%
