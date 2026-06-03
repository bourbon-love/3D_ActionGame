@echo off
echo ========================================
echo 编译水波Shader (配套版本)
echo ========================================
echo.

echo [1/2] 编译顶点着色器 waveSimpleVS.hlsl...
fxc /T vs_5_0 /E main /Fo waveSimpleVS.cso waveSimpleVS.hlsl
if %errorlevel% neq 0 (
    echo 错误：顶点着色器编译失败！
    pause
    exit /b 1
)
echo 成功: waveSimpleVS.cso 已生成
echo.

echo [2/2] 编译像素着色器 waveSimplePS.hlsl...
fxc /T ps_5_0 /E main /Fo waveSimplePS.cso waveSimplePS.hlsl
if %errorlevel% neq 0 (
    echo 错误：像素着色器编译失败！
    pause
    exit /b 1
)
echo 成功: waveSimplePS.cso 已生成
echo.

echo ========================================
echo 编译完成！
echo ========================================
echo.
echo 生成的文件：
dir /b *.cso
echo.
echo 请将这两个 .cso 文件复制到你的项目资源目录
echo.
pause
