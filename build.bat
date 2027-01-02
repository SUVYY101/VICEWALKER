@echo off
rem LeonidaWalker build script (needs Visual Studio 2022 C++ tools + CMake)
setlocal
set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`%VSWHERE% -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSDIR=%%i
if not defined VSDIR ( echo Visual Studio C++ tools not found. & exit /b 1 )
rem NMake can fail on long folder paths, so the build folder is kept on a short path
if not defined BUILD_DIR set BUILD_DIR=%TEMP%\LeonidaWalker_build
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
where cargo >nul 2>nul || ( echo Rust Cargo is required for native animation decoding. & exit /b 1 )
rem Cargo builds the BCPack, native animation and media decoders.
pushd "%~dp0third_party\bcpack_ffi"
set CARGO_TARGET_DIR=%TEMP%\LeonidaWalker_cargo
cargo build --release --locked || ( popd & exit /b 1 )
popd
set BCPACK_LIB=%TEMP%\LeonidaWalker_cargo\release\bcpack_ffi.lib
cmake -S "%~dp0." -B "%BUILD_DIR%" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release "-DBCPACK_LIB=%BCPACK_LIB%" || exit /b 1
cmake --build "%BUILD_DIR%" || exit /b 1
if defined VICEWALKER_NO_COPY exit /b 0
copy /y "%BUILD_DIR%\ViceWalker.exe" "%~dp0ViceWalker.exe" >nul || (
  echo.
  echo ERROR: could not replace ViceWalker.exe - close the running program and build again.
  echo The new build is in %BUILD_DIR%\ViceWalker.exe
  exit /b 1
)
copy /y "%BUILD_DIR%\vicewalker-vehicle-native.exe" "%~dp0vicewalker-vehicle-native.exe" >nul || exit /b 1
if exist "%BUILD_DIR%\unicorn.dll" copy /y "%BUILD_DIR%\unicorn.dll" "%~dp0unicorn.dll" >nul
echo.
echo Done: %~dp0ViceWalker.exe
