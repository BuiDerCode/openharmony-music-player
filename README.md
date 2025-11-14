# 基于 OpenHarmony 的嵌入式音乐播放器

*Embedded Music Player Based on OpenHarmony (Hi3861)*

本项目基于 **OpenHarmony（Hi3861V100）轻量系统** 实现一个小型多媒体音乐播放器，支持歌曲播放、OLED 显示界面、按键交互、LED 灯效以及蜂鸣器音频输出。整个系统采用 C 语言开发，运行在 LiteOS-A 内核上，适用于智能家居、学习实验等嵌入式场景。

![产品外观图](images/appearance.png)

------

## 📌 功能特性（Features）

### 🎵 音频播放

- PWM 驱动蜂鸣器发声
- 支持 6 首预置歌曲
- 音高由频率分频值控制
- 低延迟音频输出（目标 < 100ms）

### 🖥️ OLED 显示界面

- 0.96寸 SSD1306 OLED 模块（I2C）
- 显示歌曲名称、播放状态
- 图形化进度条显示
- 字符绘制、动态刷新（周期 50ms）

### 🔘 用户交互

- 物理按键（ADC 检测）：
  - S1：播放 / 暂停
  - S2：切换下一曲
- 按键防抖处理（20ms）

### 💡 LED 灯效

- GPIO 控制 RGB 灯
- 随歌曲音高变化的律动动画

### 🧩 多线程设计

- **BeeperMusicTask**：音频播放线程
- **OledTask**：显示/UI 线程
- CMSIS-RTOS2 API 管理

------

## 📡 硬件平台（Hardware）

| 模块   | 说明                       |
| ------ | -------------------------- |
| 主控   | Hi3861V100 RISC-V SoC      |
| 存储   | 1MB RAM + 2MB Flash        |
| 显示屏 | SSD1306 128×64 OLED（I2C） |
| 音频   | PWM 蜂鸣器                 |
| 按键   | ADC 按键                   |
| LED    | GPIO RGB 灯                |
| 接口   | I2C / ADC / PWM / GPIO     |

 ![系统架构图](images/system framework.png)

 ![数据流向图](images/data flow direction.png))

------

## 🧱 软件架构（Software Architecture）

```
Player
 ├── src
 │    ├── Player-BD.C        
 │    └── oled_ssd1306.c       
 ├── include
 │    ├── oled_ssd1306.h
 │    └── oled fonts.h
 └── README.md
```

------

## 🔧 编译与烧录（Build & Flash）

### 1. 环境准备

- OpenHarmony SDK（Hi3861）
- VS Code（可选）
- HiBurn 烧录工具

### 2.配置 OpenHarmony 

``` bash 
~/openharmony/[SKD version]$hb set
选择 > wifiiot_hispark_pegaus
```

### 3. 编译工程

```bash
~/openharmony/[SKD version]$hb build -f
```

得到`*.allinone`，存放于：`~/openharmony/[SKD version]/out/hispark_pegaus/wifiiot_hispark_peagus/*.allinone`

### 4. 烧录固件

使用 **HiBurn** 选择 UART 端口 → 烧录 `*.allinone` 文件。

