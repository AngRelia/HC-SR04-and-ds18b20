# HC-SR04-and-ds18b20

基于 **STM32F103C8T6 + FreeRTOS** 的多任务传感器项目，集成：

- HC-SR04 超声波测距  
- DS18B20 温度采集  
- 旋转编码器阈值调节  
- 蜂鸣器告警  
- OLED 实时显示  

---

## 1. 项目功能

- 周期性测量距离（cm）
- 周期性读取温度（℃）
- 通过编码器动态调节蜂鸣器告警阈值（0~60cm）
- 当距离小于阈值时蜂鸣器间歇鸣叫
- OLED 实时显示：
  - 距离 `D`
  - 温度 `T`
  - 编码器计数 `C`
  - 告警阈值 `SET`（cm 与百分比）

---

## 2. 硬件与外设

### 主控
- STM32F103C8T6

### 已配置外设
- TIM1：编码器接口
- TIM2：HC-SR04 ECHO 输入捕获
- TIM3：预留 PWM（工程已初始化）
- TIM4：微秒级延时基准
- USART1：串口通信
- FreeRTOS（CMSIS-RTOS V2）

### 引脚分配（核心）
- `PA12`：HC-SR04 TRIG
- `PA15`：HC-SR04 ECHO（TIM2_CH1）
- `PB0`：DS18B20 OneWire
- `PB12`：Buzzer
- `PB8`：OLED_SCL
- `PB9`：OLED_SDA
- `PA0`：KEY_1
- `PA2`：KEY_2
- `PA8/PA9`：编码器 A/B（TIM1）
- `PB6/PB7`：USART1 TX/RX

---

## 3. 软件架构（FreeRTOS）

系统在 `Core/Src/freertos.c` 中初始化以下任务：

- `HCSR04_Task`：触发测距 + 输入捕获结果处理
- `DS18B20_Task`：温度转换与读取
- `Encoder_Task`：编码器增量累计
- `Buzzer_Task`：阈值管理与告警控制
- `OLED_Task`：界面刷新与数据显示
- `KeyTask`：按键扫描与事件队列

任务配置位于：
- `MDK-ARM/icode/task/app_rtos_config.h`

---

## 4. 目录说明

- `Core/`：CubeMX 生成的 HAL/系统入口代码
- `Drivers/`：STM32 HAL 与 CMSIS 驱动
- `Middlewares/`：FreeRTOS 中间件
- `MDK-ARM/icode/driver/`：外设驱动（DS18B20、OLED、编码器、串口等）
- `MDK-ARM/icode/task/`：应用任务层
- `MDK-ARM/HC-SR04 and ds18b20.uvprojx`：Keil 工程文件
- `HC-SR04 and ds18b20.ioc`：STM32CubeMX 工程文件

---

## 5. 如何打开与编译

### Keil MDK
1. 打开 `MDK-ARM/HC-SR04 and ds18b20.uvprojx`
2. 选择目标并编译下载

### STM32CubeMX
1. 打开根目录 `HC-SR04 and ds18b20.ioc`
2. 检查外设配置并重新生成代码（如需）

---

## 6. 说明

- 本仓库当前未提供通用命令行构建/测试脚本（如 Makefile/CMake/CI workflow）。
- 工程主要通过 **Keil MDK** 与 **STM32CubeMX** 进行配置与构建。
