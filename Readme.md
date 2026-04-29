# STM32 桌面多功能摆件 (Desktop Multi-function Gadget)

## 📌 概述

基于 STM32F103C8T6 (Blue Pill) 和 SSD1306 OLED 128x64 的桌面多功能摆件。集成了数码时钟、贪吃蛇游戏、打砖块游戏、温湿度模拟显示和系统设置，通过 3 个按键交互，适合作为桌面电子摆件或嵌入式学习项目。

## 🖥️ 功能一览

| 功能 | 描述 |
|------|------|
| ⏰ 数码时钟 | 软件 RTC，冒号闪烁动画，程序运行计时 |
| 🐍 贪吃蛇 | 16×8 像素格，方向控制，分数显示，碰撞检测 |
| 🧱 打砖块 | 挡板控制，弹球物理，3 条命，6×3 砖墙 |
| 🌡️ 温湿度 | 正弦波模拟温度(20~30°C)和湿度(40~80%)变化，舒适度判断 |
| ⚙️ 系统设置 | 设备信息、显示参数、控制说明 3 页 |

## 🔌 硬件接线

### OLED SSD1306 (I2C)

| OLED | STM32F103C8T6 |
|------|--------------|
| GND  | GND |
| VCC  | 3.3V |
| SCL  | PB8 |
| SDA  | PB9 |

### 按键 (低电平有效，内部上拉)

| 按键 | 引脚 | 功能 |
|------|------|------|
| UP   | PA0  | 上移/向上导航/挡板左移 |
| DOWN | PA1  | 下移/向下导航/挡板右移 |
| OK   | PA2  | 确认/发射/暂停 |

### 蜂鸣器 (可选)

| 蜂鸣器 | STM32F103C8T6 |
|--------|--------------|
| +      | PA4 (TIM2_CH1) |
| -      | GND |

## 🏗️ 软件架构

```
main()
  └─ App_Init()
       ├─ OLED_Init()       ← 初始化 SSD1306
       ├─ Button_Init()     ← 初始化按键 GPIO
       ├─ Buzzer_Init()     ← 初始化蜂鸣器 PWM
       └─ SysTick_Init()    ← 1ms 系统时钟基准
  └─ App_Loop()             ← 10ms 循环
       ├─ Button_Update()   ← 按键去抖更新
       └─ g_mode_table[].Loop()  ← 当前模式循环
```

### 模式切换状态机

```
       ┌───────────┐
       │   MENU    │◄──────────────────────────────────┐
       └─────┬─────┘                                   │
             │                                          │
    ┌────────┼────────┬────────┬────────┬───────┐      │
    ▼        ▼        ▼        ▼        ▼       │      │
 ┌─────┐ ┌──────┐ ┌───────┐ ┌────────┐ ┌──────┐ │      │
 │Clock│ │Snake │ │Breakout││TempHumi│ │Settings│ │      │
 └─────┘ └──────┘ └───────┘ └────────┘ └──────┘ │      │
    │        │         │          │        │     │      │
    └────────┴─────────┴──────────┴────────┴─────┘──────┘
                      (按 OK 返回菜单)
```

### 文件结构

```
stm32-desktop-gadget/
├── Readme.md                    ← 项目文档
├── Makefile                     ← 编译脚本
├── stm32f103c8t6.ld             ← 链接脚本
├── Start/                       ← CMSIS + 启动文件
├── Library/                     ← STM32F10x 标准外设库
├── System/
│   ├── Delay.c/h                ← 延时函数
│   └── SysTick.c/h              ← 系统节拍时钟 (1ms)
├── Hardware/
│   ├── OLED.c/h                 ← SSD1306 驱动 + 帧缓冲
│   ├── OLED_Font.h              ← 8×16 ASCII 字库
│   ├── Graphics.c/h             ← 绘图原语 (线/圆/位图)
│   ├── Button.c/h               ← 3按键驱动 (去抖)
│   └── Buzzer.c/h               ← 蜂鸣器 PWM 驱动
├── App/
│   ├── App.c/h                  ← 主状态机
│   ├── Menu.c/h                 ← 菜单系统
│   ├── Clock_Mode.c/h           ← 数码时钟
│   ├── Snake_Game.c/h           ← 贪吃蛇游戏
│   ├── Breakout_Game.c/h        ← 打砖块游戏
│   ├── Temp_Humi.c/h            ← 温湿度模拟
│   └── Settings.c/h             ← 系统设置
├── User/
│   ├── main.c                   ← 程序入口
│   ├── stm32f10x_it.c/h         ← 中断处理
│   └── stm32f10x_conf.h         ← 外设配置
├── Objects/                     ← 编译输出
└── Listings/                    ← 列表文件
```

## ⚙️ 编译与烧录

### 环境要求

- `arm-none-eabi-gcc` (GNU Arm Embedded Toolchain)
- `openocd` (ST-Link 调试器)
- `make`

### 编译

```bash
cd stm32-desktop-gadget
make clean
make
```

### 烧录

```bash
make flash
```

### 资源占用

| 资源 | 使用 | 总容量 | 占比 |
|------|------|--------|------|
| Flash  | 18 KB | 64 KB | 27% |
| RAM    | 2.8 KB | 20 KB | 14% |

## 🎮 使用说明

1. **开机** → 显示启动画面 1.5s → 进入菜单
2. **菜单导航** → UP/DOWN 选择，OK 进入
3. **时钟模式** → 显示 HH:MM:SS + 运行时长，OK 返回
4. **贪吃蛇** → UP/DOWN 控制方向，自动前进，撞墙/撞身结束
5. **打砖块** → UP/DOWN 移动挡板，OK 发射，清空砖块获胜
6. **温湿度** → 自动模拟显示，OK 返回
7. **设置** → 3 页信息，UP/DOWN 翻页，OK 返回

## 📝 License

MIT
