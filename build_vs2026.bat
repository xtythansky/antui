@echo off
chcp 65001 >nul
echo ==========================================
echo AntUI Visual Studio 2026 Build Script
echo ==========================================
echo.

setlocal EnableDelayedExpansion

REM 获取脚本所在目录
cd /d "%~dp0"
set "ANTUI_ROOT=%CD%"

REM 检查是否安装了 Visual Studio 2026
set "VS2026_PATH="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -version "[18.0,19.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2^>nul`) do (
    set "VS2026_PATH=%%i"
)

if not defined VS2026_PATH (
    echo [错误] 未找到 Visual Studio 2026
    echo 请确保已安装 Visual Studio 2026 和 C++ 工作负载
    echo.
    echo 提示: 如果尚未安装, 可前往以下地址下载:
    echo   https://visualstudio.microsoft.com/
    pause
    exit /b 1
)

echo [信息] 找到 Visual Studio 2026
echo   路径: %VS2026_PATH%
echo.

REM 创建构建目录
if not exist "build_vs2026" (
    echo [信息] 创建构建目录...
    mkdir "build_vs2026"
)
cd "build_vs2026"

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

REM C++ 标准选择
echo [信息] C++ 标准选项:
echo   1. C++23 (默认, 推荐)
echo   2. C++26 (最新标准)
echo.

set /p CPP_STANDARD="请选择 C++ 标准 (1-2, 默认: 1): "
if "!CPP_STANDARD!"=="" set CPP_STANDARD=1

if "!CPP_STANDARD!"=="1" (
    set "CMAKE_CXX_STANDARD=23"
) else if "!CPP_STANDARD!"=="2" (
    set "CMAKE_CXX_STANDARD=26"
) else (
    set "CMAKE_CXX_STANDARD=23"
)

echo.
echo [信息] 选择的 C++ 标准: C++!CMAKE_CXX_STANDARD!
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
echo 生成器: Visual Studio 18 2026
echo 平台: !CMAKE_PLATFORM!
echo 构建类型: !CMAKE_BUILD_TYPE!
echo C++ 标准: C++!CMAKE_CXX_STANDARD!
echo 构建示例: !CMAKE_EXAMPLES!
echo 构建测试: !CMAKE_TESTS!
echo.

cmake -G "Visual Studio 18 2026" -A !CMAKE_PLATFORM! ^
    -DCMAKE_BUILD_TYPE=!CMAKE_BUILD_TYPE! ^
    -DCMAKE_CXX_STANDARD=!CMAKE_CXX_STANDARD! ^
    -DANTUI_BUILD_EXAMPLES=!CMAKE_EXAMPLES! ^
    -DANTUI_BUILD_TESTS=!CMAKE_TESTS! ^
    -DCMAKE_CONFIGURATION_TYPES="Debug;Release;RelWithDebInfo;MinSizeRel" ^
    "!ANTUI_ROOT!"

if %errorlevel% neq 0 (
    echo.
    echo [错误] CMake 配置失败!
    echo.
    echo 可能的原因:
    echo   1. 未安装 Visual Studio 2026 的 C++ 工作负载
    echo   2. CMake 版本过低 (需要 3.25+)
    echo   3. 项目配置存在错误
    echo.
    echo 请检查上述错误信息并重试。
    pause
    exit /b 1
)

echo.
echo ==========================================
echo [成功] Visual Studio 2026 项目生成完成!
echo ==========================================
echo.
echo 项目文件: !ANTUI_ROOT!\build_vs2026\AntUI.sln
echo.
echo 下一步操作:
echo   1. 双击打开 build_vs2026\AntUI.sln
echo   2. 在 Visual Studio 中选择配置和平台
echo   3. 按 F7 构建或 F5 运行
echo.
echo 或使用命令行构建:
echo   cd build_vs2026
echo   cmake --build . --config !CMAKE_BUILD_TYPE! --parallel
echo.

REM 询问是否打开 VS
echo.
set /p OPEN_VS="是否立即在 Visual Studio 中打开项目? (Y/N): "
if /i "!OPEN_VS!"=="Y" (
    echo [信息] 正在启动 Visual Studio 2026...
    start "" "!ANTUI_ROOT!\build_vs2026\AntUI.sln"
)

echo.
pause
endlocal