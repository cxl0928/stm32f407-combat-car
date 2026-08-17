# STM32F407 格斗小车

## 硬件配置

- 主控：STM32F407VET6，168 MHz。
- 工程：Keil uVision，STM32F4 标准外设库。
- 功能：差速底盘、SBUS 遥控、MPU6050 姿态/航向、攻击机构与失联停车。

## 目录

- `User/`、`Hard/`：项目应用与板级驱动。
- `MPU6050/`：姿态传感器与 DMP 相关代码。
- `Library/`、`Startup/`、`System/`：MCU 库、启动和系统配置。
- `project.uvprojx`：Keil 工程入口。

## 构建与安全

用 Keil 打开 `project.uvprojx` 构建。上板前先架空车轮验证左右电机极性、SBUS 中点/范围、失联停车和攻击机构零输出；历史编译产物不代表当前版本已经通过。
