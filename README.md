# STM32 五轴机械臂控制 (research1)

STM32F103C8 + FreeRTOS (CMSIS-RTOS2) 的六路舵机机械臂控制工程，以及配套的自定义控制器桥接工程 `workmain/`。

## 目录结构

| 路径 | 说明 |
| --- | --- |
| `Core/` | research1 应用代码（main / freertos / Control / usart / gpio 等） |
| `MDK-ARM/research1.uvprojx` | research1 的 Keil 工程（ARMCC V5.06, C99） |
| `workmain/` | 自定义控制器桥接板工程（USART2 ASCII 输入 → 16 字节二进制帧输出） |
| `workmain/MDK-ARM/workmain.uvprojx` | workmain 的 Keil 工程 |
| `建模/`、`MG996R舵机/` | SolidWorks 机械臂模型与舵机模型（参考） |
| `research1.ioc` / `workmain/workmain.ioc` | CubeMX 配置文件 |

## 硬件接线（research1）

| 功能 | 引脚 |
| --- | --- |
| PCA9685 I2C1 SCL / SDA | PB6 / PB7（400 kHz，地址 0x40，A0~A5 接地） |
| PCA9685 I2C DMA TX | DMA1 Channel6 |
| USART3 TX / RX（与 workmain 通信） | PB10 / PB11（115200 8N1，DMA1 Ch3 循环接收） |
| USART1 TX / RX（ELRS 接收机 CRSF） | PA9 / PA10（420000 8N1，DMA1 Ch5 循环接收） |
| LED（心跳） | PA8 |
| KEY（夹爪手动切换） | PC13 上拉输入，低有效，20 ms 消抖 |

## 舵机通道分配（PCA9685，50 Hz）

| 通道 | 关节 | 控制源 |
| --- | --- | --- |
| CH0 | 夹爪 | ELRS 接收机 CH5（SA 开关，>1600 µs 开 / <1400 µs 关）；失联时 PC13 按键切换（开 90° / 关 37°） |
| CH1 | 底座 yaw（360° 连续旋转舵机） | ELRS 接收机 CH4（左摇杆左右）：1000 µs→45°(1.0 ms 全速)，1500 µs→90°(1.5 ms 停)，2000 µs→135°(2.0 ms 反向全速)，±30 µs 死区；失联回 1.5 ms 停转 |
| CH2 | 大臂 | workmain 帧 servo0（500~2500 µs → 0~180°） |
| CH3 | 小臂 | workmain 帧 servo1 |
| CH4 | 腕俯仰 | workmain 帧 servo2 |
| CH5 | 腕旋转 | workmain 帧 servo3 |

一次 I2C DMA 写入 24 字节（LED0_ON_L ~ LED5_OFF_H，需要 PCA9685 MODE1 的 AI=1 自增）。

## FreeRTOS 任务

| 任务 | 优先级 | 栈 | 说明 |
| --- | --- | --- | --- |
| `ARMTask` | High5 | 128×4 | 每 20 ms 刷新 CH0~CH5，处理 RC 映射 / 按键消抖 / 队列帧，平滑滤波后 DMA 写 PCA9685 |
| `RcTask` | Normal | 128×4 | USART1 IDLE 唤醒，解析 CRSF 0x16 帧（CRC8-DVB-S2），写入 `RcChannels[]` 和时间戳 |
| `BlueTask` | Low | 128×4 | USART3 IDLE 唤醒，环形 DMA 缓冲中搜索 `#`…`!` 帧，校验后推入 `BlueQueue` |
| `LightTask` | Low | 64×4 | PA8 LED 每 1 s 翻转 |
| `defaultTask` | Normal | 128×4 | 空转 |

堆 `configTOTAL_HEAP_SIZE = 8192`。

## 协议

### USART3 帧（workmain → research1，16 字节，小端）

```
[0]      '#'          包头
[1..2]   servo0       uint16  → 大臂 (CH2)
[3..4]   servo1       uint16  → 小臂 (CH3)
[5..6]   servo2       uint16  → 腕俯仰 (CH4)
[7..8]   servo3       uint16  → 腕旋转 (CH5)
[9..12]  mastertime   uint32
[13]     cmd          uint8   (1 = 夹爪切换，保留)
[14]     checksum     uint8   = sum(bytes 0..13) & 0xFF
[15]     '!'          包尾
```

### USART1（ELRS 接收机，CRSF 420000 8N1）

标准 CRSF 帧：`0xC8 | len | type(0x16) | 22 字节负载(16×11bit 通道) | CRC8-DVB-S2`。
通道 raw 172…1811 线性换算为 988…2012 µs（992 → 1500 µs）。

### workmain 输入（USART2，115200 8N1，ASCII）

`#00<id>P<xxxx>!`，`id` 0/1/2/3 → Servo0…Servo3，`xxxx` 4 位数字（µs，带 ±1 死区）。PB1 按键产生 `cmd=1`。

## 构建

- 用 Keil MDK 打开 `MDK-ARM/research1.uvprojx`（ARMCC V5.06 / C99）；workmain 同理。
- 注意 `research1.ioc` 中的关键配置：USART1 420000 + RX DMA 循环、USART3 RX DMA 循环、PC13 上拉输入、FreeRTOS 堆 8192、任务 `RcTask`；CubeMX 重新生成前确认这些未丢失。
- 本机若使用 MDK-Lite（32 KB 限制），完整固件链接会报 L6050U，需正式授权。
