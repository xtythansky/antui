@echo off
chcp 65001 >nul
echo ==========================================
echo AntUI Visual Studio 2022 Build Script
echo ==========================================
echo.

setlocal EnableDelayedExpansion

REM 获取脚本所在目录
cd /d "%~dp0"
set "ANTUI_ROOT=%CD%"

REM 检查是否安装了 Visual Studio 2022
set "VS2022_PATH="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do (
    set "VS2022_PATH=%%i"
)

if not defined VS2022_PATH (
    echo [错误] 未找到 Visual Studio 2022
    echo 请确保已安装 Visual Studio 2022 和 C++ 工作负载
    pause
    exit /b 1
)

echo [信息] 找到 Visual Studio 2022
echo   路径: %VS2022_PATH%
echo.

REM 创建构建目录
if not exist "build" (
    echo [信息] 创建构建目录...
    mkdir "build"
)
cd "build"

REM 清理旧的 CMake 缓存（可选）
if exist "CMakeCache.txt" (
    echo [信息] 检测到旧的 CMake 缓存
    set /p CLEAN_CACHE="是否清理缓存重新生成? (Y/N): "
    if /i "!CLEAN_CACHE!"=="Y" (
        echo [信息] 清理缓存...
        del /f /q CMakeCache.txt 2>nul
        rmdir /s /q CMakeFiles 2>nul
    )
    echo.
)

REM 配置选项
echo [信息] 配置选项:
echo   1. Debug (调试模式)
echo   2. Release (发布模式)
echo   3. RelWithDebInfo (带调试信息的发布模式)
echo   4. MinSizeRel (最小体积发布模式)
echo.

set /p BUILD_TYPE="请选择构建类型 (1-4, 默认: 2): "
if "!BUILD_TYPE!"=="" set BUILD_TYPE=2

if "!BUILD_TYPE!"=="1" (
    set "CMAKE_BUILD_TYPE=Debug"
) else if "!BUILD_TYPE!"=="2" (
    set "CMAKE_BUILD_TYPE=Release"
) else if "!BUILD_TYPE!"=="3" (
    set "CMAKE_BUILD_TYPE=RelWithDebInfo"
) else if "!BUILD_TYPE!"=="4" (
    set "CMAKE_BUILD_TYPE=MinSizeRel"
) else (
    set "CMAKE_BUILD_TYPE=Release"
)

echo.
echo [信息] 选择的构建类型: !CMAKE_BUILD_TYPE!
echo.

REM 平台选择
echo [信息] 平台选项:
echo   1. x64 (64位, 推荐)
echo   2. Win32 (32位)
echo   3. ARM64
echo.

set /p PLATFORM="请选择平台 (1-3, 默认: 1): "
if "!PLATFORM!"=="" set PLATFORM=1

if "!PLATFORM!"=="1" (
    set "CMAKE_PLATFORM=x64"
) else if "!PLATFORM!"=="2" (
    set "CMAKE_PLATFORM=Win32"
) else if "!PLATFORM!"=="3" (
    set "CMAKE_PLATFORM=ARM64"
) else (
    set "CMAKE_PLATFORM=x64"
)

echo.
echo [信息] 选择的平台: !CMAKE_PLATFORM!
echo.

REM 其他选项
echo [信息] 其他选项:
set /p BUILD_EXAMPLES="构建示例程序? (Y/N, 默认: Y): "
if "!BUILD_EXAMPLES!"=="" set BUILD_EXAMPLES=Y

set /p BUILD_TESTS="构建测试程序? (Y/N, 默认: Y): "
if "!BUILD_TESTS!"=="" set BUILD_TESTS=Y

echo.

REM 转换选项为 CMake 参数
if /i "!BUILD_EXAMPLES!"=="Y" (
    set "CMAKE_EXAMPLES=ON"
) else (
    set "CMAKE_EXAMPLES=OFF"
)

if /i "!BUILD_TESTS!"=="Y" (
    set "CMAKE_TESTS=ON"
) else (
    set "CMAKE_TESTS=OFF"
)

REM 运行 CMake
echo ==========================================
echo [信息] 运行 CMake 配置...
echo ==========================================
echo.
echo 生成器: Visual Studio 17 2022
echo 平台: !CMAKE_PLATFORM!
echo 构建类型: !CMAKE_BUILD_TYPE!
echo 构建示例: !CMAKE_EXAMPLES!
echo 构建测试: !CMAKE_TESTS!
echo.

cmake -G "Visual Studio 17 2022" -A !CMAKE_PLATFORM! ^
    -DCMAKE_BUILD_TYPE=!CMAKE_BUILD_TYPE! ^
    -DANTUI_BUILD_EXAMPLES=!CMAKE_EXAMPLES! ^
    -DANTUI_BUILD_TESTS=!CMAKE_TESTS! ^
    -DCMAKE_CONFIGURATION_TYPES="Debug;Release;RelWithDebInfo;MinSizeRel" ^
    "!ANTUI_ROOT!"

if %errorlevel% neq 0 (
    echo.
    echo [错误] CMake 配置失败!
    pause
    exit /b 1
)

echo.
echo ==========================================
echo [成功] Visual Studio 2022 项目生成完成!
echo ==========================================
echo.
echo 项目文件: !ANTUI_ROOT!\build\AntUI.sln
echo.
echo 下一步操作:
echo   1. 双击打开 build\AntUI.sln
echo   2. 在 Visual Studio 中选择配置和平台
echo   3. 按 F7 构建或 F5 运行
echo.
echo 或使用命令行构建:
echo   cd build
echo   cmake --build . --config !CMAKE_BUILD_TYPE! --parallel
echo.

REM 询问是否打开 VS
echo.
set /p OPEN_VS="是否立即在 Visual Studio 中打开项目? (Y/N): "
if /i "!OPEN_VS!"=="Y" (
    echo [信息] 正在启动 Visual Studio 2022...
    start "" "!ANTUI_ROOT!\build\AntUI.sln"
)

echo.
pause
endlocal
