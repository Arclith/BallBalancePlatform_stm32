# EdgeSense：基于动态平衡反馈的智能环境监测终端（RT-Thread）

> 目标：做一个可写入简历、可演示、工程化程度高的嵌入式项目。  
> 核心亮点：**RT-Thread 多线程**、**动态平衡感知（小球平台反馈）**、**OV7670 视觉辅助感知**、**本地异常检测（轻量 Edge AI）**、**W25Q64 离线日志**、**MQTT 上云**。  
> 约束：STM32F103C8T6 资源有限，算法与架构强调“可解释、可调参、可靠性”。

---

## 1. 项目概述

本项目构建一个“基于动态平衡反馈的环境监测终端”。不同于传统的静态传感器堆叠，本项目引入**小球平衡平台作为核心感知手段**，通过闭环控制系统的状态反馈来深度感知环境变化：

- **STM32F103**（核心控制单元）负责：
  - **高实时性控制**：运行 PID 闭环算法，通过 **PWM** 驱动舵机（X 轴）与电机（Y 轴平台移动）。
  - **基础环境感知**：采集温度（热敏）、光照（光敏）、姿态（MPU6050）。
  - **反馈感知**：结合传感器数据与 PID 控制反馈量，进行本地异常检测。
  - **本地交互与存储**：驱动 OLED 显示 UI，管理 W25Q64 环形日志。
  - **可靠通信**：通过 UART 与 ESP32 交换控制指令与监测数据。

- **ESP32**（视觉处理与网关单元）负责：
  - **视觉感知（核心）**：驱动 **OV7670** 摄像头，利用其丰富的 RAM 与算力进行图像识别，提取小球坐标并实时传输给 STM32。
  - **网络连接**：Wi-Fi 连接、MQTT/HTTP 数据上报。
  - **远程配置**：接收云端指令并下发给 STM32。
  - **断网补传**：作为数据网关，管理离线数据的批量补传。

---

## 2. 预期交付物（可演示/可写简历）

1. 设备上电后 OLED 显示：
   - 当前温度/光照/加速度统计
   - 网络状态（离线/在线）、缓存条数、告警状态
2. 异常触发：
   - 蜂鸣器告警 + OLED 红色/反白提示（若支持）
   - 写入 Flash 日志一条 `EVENT(ALARM/WARN)`
3. 断网测试：
   - ESP32 断网（或关闭路由器），STM32 仍持续记录
   - 网络恢复后自动补传（按序号去重）
4. 远程配置：
   - 云端/PC 下发阈值，设备即时生效并持久化

---

## 3. 硬件清单（已有 / 需购入）

### 3.1 已有器件（来自你的清单，按本项目实际使用归类）

**主控与调试**
- STM32 最小系统板 / STM32F103C8T6（x2）
- STM32 仿真下载器（ST-Link 类）
- USB 转 TTL（CH340）

**显示与交互**
- 0.96 寸 OLED（I2C，4 引脚，未焊接）
- 旋转编码器模块（已焊接排针）
- 按键开关（若干）
- （可选）4 位数码管、矩阵键盘（本项目不强制）

**传感器**
- 热敏电阻传感器模块（模拟/数字输出） -> **连接 STM32**
- 光敏电阻传感器模块（模拟/数字输出） -> **连接 STM32**
- MPU6050 陀螺仪/加速度计模块（I2C） -> **连接 STM32**
- **OV7670 摄像头模块** -> **连接 ESP32**（利用 ESP32 的 I2S/DMA 处理图像）

**存储**
- W25Q64 SPI Flash 模块 -> **连接 STM32**

**告警与执行**
- 有源蜂鸣器模块 -> **连接 STM32**
- TB6612 电机驱动模块 -> **连接 STM32**
- 130 直流电机 + 平台移动机械结构
- **舵机 9g** -> **连接 STM32**

**基础搭建**
- 面包板、电源模块（MB102 5V/3.3V）、跳线、杜邦线、电阻、LED 等

---

### 3.2 需购入器件（建议采购清单）

**必须项（建议优先买齐）**
1. ESP32 开发板（ESP32-WROOM-32 或同等，1 块）
2. 稳定供电（建议至少其一）：
   - 5V/2A 电源适配器 + USB 线  
   - 或可调稳压/电源模块（保证电机启动不掉压）
3. OLED 排针/焊接耗材（若没有）：2.54mm 排针、锡丝等

**推荐项（工程化加分）**
1. DS3231 RTC 模块（准确时间戳；如不买可用 ESP32 下发时间同步）
2. 逻辑分析仪（可选，调 UART/I2C/SPI 很省时间）
3. 简易外壳/固定件（可选，提升展示效果）

---

## 4. 系统总体架构

### 4.1 数据流（从感知到上云）
1. **分布式感知采样**：
   - **ESP32**：驱动 OV7670 识别小球坐标，通过 UART 实时发送给 STM32。
   - **STM32**：采集温度、光照、姿态（MPU6050），并接收来自 ESP32 的视觉坐标。
2. **闭环控制与反馈提取**：
   - **STM32**：运行 PID 算法，输出 PWM 控制舵机与电机。
   - **STM32**：提取 PID 控制器的输出量（PWM 占空比）作为环境扰动的量化指标。
3. **特征提取与检测**：
   - **STM32**：对所有感知数据（含控制反馈）进行滑窗特征提取与异常检测。
4. **存储与上报**：
   - **STM32**：将事件/采样写入 W25Q64。
   - **STM32**：通过 UART 可靠协议将待上报数据发送给 ESP32。
   - **ESP32**：MQTT/HTTP 上云。

### 4.2 模块划分
- **采集层**：
  - STM32：ADC（热敏/光敏）、I2C（MPU6050）
  - ESP32：**DCMI/I2S（OV7670）**
- **算法层**：
  - STM32：特征提取、异常检测、**PID 平衡控制算法**
  - ESP32：**图像识别与坐标提取**
- **存储层**：STM32（W25Q64）
- **UI 层**：STM32（OLED + 编码器/按键菜单）
- **执行层**：STM32（PWM 舵机/电机）
- **通信层**：
  - STM32↔ESP32：UART 可靠协议（双向：视觉坐标下行 / 监测数据上行）
  - ESP32↔云：MQTT（QoS1）或 HTTP

---

## 5. 软件架构（RT-Thread / ESP-IDF）

### 5.1 STM32（RT-Thread）线程与职责

建议线程（可按资源裁剪）：

1. `sensor_task`（周期 100ms~1s）
   - 读取 ADC（温度/光照）与 MPU6050
   - **接收来自 ESP32 的小球坐标数据**
   - 统一生成 `sample_t{ts, temp, light, ax, ay, az, gx, gy, gz, ball_x, ball_y}`

2. `control_task`（周期 20ms）
   - **PID 闭环计算**：根据小球位置与平台姿态计算控制量
   - **输出 PWM**：驱动舵机（X 轴）与电机（Y 轴平台移动）

3. `feature_task`
   - 对滑窗（例如 2s）计算特征：mean/std/min/max/峰峰值/RMS/能量等
   - 输出 `feature_t` 到消息队列

3. `detect_task`
   - 基线跟踪（EWMA）+ z-score 或阈值检测（带滞回）
   - 生成 `event_t{level, reason, score, ts}`

4. `storage_task`
   - W25Q64 环形日志：写入 sample/event
   - 维护“待上报索引”，收到 ACK 后推进

5. `ui_task`
   - OLED 展示：实时数据、网络状态、缓存条数、告警
   - 编码器/按键：菜单配置（阈值/上报周期/采样率）

6. `link_task`
   - UART 帧收发：CRC16、SEQ、ACK、重传、心跳
   - 将 storage_task 输出的记录发送给 ESP32

线程间通信：
- 采样：环形缓冲（ringbuffer）或消息队列
- 事件：消息队列
- 配置：互斥锁保护的 `config_t` + 事件通知

---

### 5.2 ESP32（建议 ESP-IDF）模块

- `vision_processor`：驱动 **OV7670**，进行颜色识别或边缘检测，计算小球 (x, y) 坐标。
- `uart_bridge`：
  - **下行**：将视觉坐标封装成协议帧发送给 STM32。
  - **上行**：解析 STM32 发来的监测数据、ACK、队列化上传请求。
- `wifi_manager`：Wi-Fi 配网、掉线重连
- `mqtt_client`：
  - 主题建议：
    - `device/{id}/telemetry`（周期数据）
    - `device/{id}/event`（告警事件）
    - `device/{id}/status`（在线/缓存/电压等）
    - `device/{id}/cmd`（下发配置）
- `config_sync`：接收云端配置 → 发给 STM32 → 写入 NVS（ESP32）

---

## 6. 关键设计（必须落实的工程点）

### 6.1 STM32↔ESP32 UART 可靠协议（应用层）
目的：防止丢包/重复/乱序，对断网补传友好。

建议帧格式：

- `SOF(2B)=0xAA55`
- `VER(1B)`
- `TYPE(1B)`：DATA/EVENT/ACK/NACK/HEARTBEAT/CFG_SET/CFG_GET/TIME_SYNC
- `SEQ(2B)`：单调递增（支持去重）
- `LEN(2B)`
- `PAYLOAD(N)`
- `CRC16(2B)`（对除 SOF 外全覆盖，或对 header+payload）

机制：
- 发送端保存未确认帧，超时重传（例如 200ms~1s）
- 接收端基于 `SEQ` 去重
- 心跳：检测对端在线，触发“网络状态”显示

### 6.2 W25Q64 环形日志
- 记录结构建议：
  - `record_header{magic, type, ts, seq, len, crc}`
  - `payload`
- 采用“环形队列 + 指针持久化”：
  - `write_ptr`、`read_ptr`、`acked_ptr`
- 擦除策略：按扇区擦除，避免频繁擦写；用“预擦除”或“lazy erase”

### 6.3 异常检测（轻量、可解释）
最小可行实现（MVP）：
- 温度/光照：滑窗均值 + 偏移阈值（带滞回）
- MPU6050：加速度模长 `|a|` 或能量特征超阈值
- 基线：EWMA（指数滑动平均）自适应环境变化
- 告警分级：
  - `WARN`：连续 N 次触发
  - `ALARM`：瞬时峰值或持续越界

---

## 7. 引脚与硬件连接计划（待你确认后冻结）
> 注意：不同 STM32 最小板引脚映射不完全一致，正式开工前需要你确认实际可用引脚。

推荐连接（示例）：
- I2C1：PB6(SCL)、PB7(SDA) → OLED + MPU6050（同一总线）
- SPI1：PA5(SCK) PA6(MISO) PA7(MOSI) + CS(PA4/自选) → W25Q64
- UART1：PA9(TX) PA10(RX) → ESP32 UART（3.3V，需共地）
- ADC：PA0/PA1 → 光敏/热敏模拟输出
- GPIO：蜂鸣器、按键、编码器 A/B、TB6612 控制脚

冻结前检查：
- OLED 是否为 I2C 地址 0x3C/0x3D
- MPU6050 地址 0x68/0x69
- W25Q64 供电 3.3V，SPI 模式 0

---

## 8. 开发任务拆解（详细任务书）

### 8.1 阶段 0：环境与规范（0.5~1 天）
- [ ] 确认 RT-Thread 工程能编译下载（ST-Link）
- [ ] 统一日志等级与模块 TAG
- [ ] 制定编码规范与模块边界（drivers/app/protocol/storage）

**验收**：串口日志稳定输出，系统 tick 正常。

---

### 8.2 阶段 1：基础外设驱动（2~4 天）
- [ ] OLED(I2C) 驱动 + 基础 UI（显示 3 行数据）
- [ ] MPU6050(I2C) 驱动（读 WHO_AM_I、读取加速度/角速度）
- [ ] ADC 读取热敏/光敏（校准与简单滤波）
- [ ] 蜂鸣器 GPIO 控制（短响/长响）

**验收**：OLED 实时显示采样值；手动触发蜂鸣器可响；MPU6050 数据稳定变化。

---

### 8.3 阶段 2：RT-Thread 多线程架构（1~2 天）
- [ ] 建立 `sensor_task`（周期采样）
- [ ] 建立 `ui_task`（周期刷新 + 简单输入）
- [ ] 建立消息队列/环形缓冲传递采样

**验收**：多线程并行稳定运行 30 分钟无死机；采样与 UI 不卡顿。

---

### 8.4 阶段 3：W25Q64 存储与环形日志（3~5 天）
- [ ] SPI 驱动接入 W25Q64（读写/擦除/ID 校验）
- [ ] 定义 record 格式（header+payload+crc）
- [ ] 实现环形写入、读取、指针持久化
- [ ] 实现“待上报队列”查询接口（按 seq 取下一条）

**验收**：
- 断电重启后指针恢复正确；
- 写入 1k~10k 条记录后仍可读取一致；
- CRC 校验失败可以跳过并继续。

---

### 8.5 阶段 4：UART 可靠协议（3~6 天）
- [ ] 定义协议文档（帧结构/状态机/超时策略）
- [ ] 实现编码/解码（含 CRC16）
- [ ] 实现 ACK/重传/去重
- [ ] 心跳与链路状态机（ONLINE/OFFLINE）

**验收**：
- 人为拔插串口或制造干扰，仍能最终一致送达；
- 可统计丢包率、重传次数等指标。

---

### 8.6 阶段 5：ESP32 联网与上云（3~6 天）
- [ ] ESP-IDF UART 接收 STM32 数据并回 ACK
- [ ] Wi-Fi 连接、掉线重连
- [ ] MQTT 连接与发布（QoS1）
- [ ] 云端/本地 MQTT Broker（如 EMQX/ Mosquitto）部署与订阅验证

**验收**：PC 端订阅主题可看到实时数据与事件；断网恢复后补传。

---

### 8.7 阶段 6：异常检测与联动（2~5 天）
- [ ] 实现滑窗特征提取（基础指标）
- [ ] 实现 EWMA 基线 + z-score/阈值判别（含滞回/去抖）
- [ ] 事件分级（WARN/ALARM）
- [ ] 联动：蜂鸣器、（可选）风扇/电机控制策略

**验收**：可重复制造异常（摇晃/遮光/升温）触发告警；告警事件落盘并上云。

---

### 8.8 阶段 7：远程配置与完善（2~4 天）
- [ ] OLED 菜单：阈值、采样率、上报周期、设备 ID
- [ ] 配置持久化（Flash cfg 区）
- [ ] 远程配置：云端下发 → ESP32 → STM32 → 生效并回执

**验收**：修改阈值后告警行为立即改变；重启后仍保留。

---

### 8.9 阶段 8：测试与文档（贯穿全程，最后 1~2 天收尾）
- [ ] 测试用例清单：断网、断电、串口丢包、Flash 满、参数异常
- [ ] 性能指标：采样频率、上报延迟、补传速度、Flash 使用率
- [ ] Demo 演示脚本：从上电到告警到补传，全流程 3 分钟讲清楚

---

## 9. 风险与对策

- **电机/风扇启动电流导致掉电复位**  
  对策：独立 5V 供电或加大电容；电机电源与 MCU 分开并共地。
- **I2C 总线不稳定（杜邦线长、上拉不足）**  
  对策：缩短线长；检查上拉电阻；降低 I2C 速率。
- **Flash 擦写寿命与性能**  
  对策：环形日志、批量写、减少擦除频率；顺序追加。
- **协议调试困难**  
  对策：先实现最小帧 + CRC + ACK；再加重传与窗口；必要时用逻辑分析仪。

---

## 10. 里程碑计划（建议 4~6 周）

- 第 1 周：外设驱动 + OLED + 采样线程
- 第 2 周：W25Q64 环形日志
- 第 3 周：UART 可靠协议
- 第 4 周：ESP32 上云 + 断网补传闭环
- 第 5 周：异常检测 + UI 菜单
- 第 6 周（可选）：执行器联动 + 文档/测试/包装展示

---

## 11. 简历描述参考（可直接改写）

- 基于 RT-Thread 设计多线程架构，实现集静态环境参数（温湿度、光照）与**动态平衡反馈（小球平台系统）**于一体的综合感知终端。
- 引入 **OV7670 视觉识别**与 **MPU6050 姿态融合**，通过 PID 闭环控制系统的状态量（控制输出、位置偏差）反向推算环境扰动，提升异常检测的灵敏度。
- 设计并实现 STM32↔ESP32 UART 可靠传输协议（CRC16、ACK/重传、序号去重、心跳），支持断网缓存与恢复后补传。
- 实现 W25Q64 环形日志存储与断点续传队列，支持断电恢复与数据一致性校验。
- 在 MCU 端实现轻量异常检测算法（滑窗特征 + EWMA/z-score），实现告警分级与执行器联动。

---

## 12. 开工前需要你确认的信息（冻结后进入编码）
1. STM32 最小系统板型号/引脚占用（I2C/SPI/UART 实际可用脚）
2. OLED 是否 I2C（常见 0x3C）且屏控芯片（SSD1306 常见）
3. MPU6050 模块供电与地址（0x68/0x69）
4. W25Q64 模块接线（CS 使用哪个 GPIO）
5. 是否要启用电机/风扇联动（如启用需确认供电方案）

> 你确认以上信息后，我可以按当前工程（`applications/main.c`）开始给出：线程创建、驱动接入、协议框架、Flash 日志的数据结构与接口骨架。


## 6. 第一阶段：外设驱动 API 规范（本阶段需要实现）

> 目标：先把“能跑起来、可验证”的底层驱动做出来，让后续线程/存储/协议/算法都只依赖这些稳定 API。  
> 说明：本节只定义接口，不规定具体实现方式（可用 HAL / RT-Thread 设备框架）。

### 6.1 通用约定
- 返回值：`0` 成功，`<0` 失败（错误码自行定义或沿用 RT-Thread 风格）。
- 初始化：所有外设提供 `*_init()`，包含必要自检（如读 ID/WHO_AM_I）。
- 阻塞/超时：涉及总线收发的 API 应带超时参数或在实现中设定合理默认超时。
- 线程安全：默认“线程态可调用”，ISR 调用需单独说明（第一阶段可先不支持 ISR）。

---

### 6.2 串口（UART/USART）驱动 API（第一阶段：基础链路层）

> 用途：  
> 1) 调试日志输出（可选）  
> 2) STM32↔ESP32 通信的“链路层”抽象（后续可靠协议在其上实现）  
>
> 设计原则：**不把“字符串”作为底层接口**；底层只处理**字节流/固定长度**，并支持超时与缓冲。

#### 6.2.1 初始化与配置
- `int uart_init(uint32_t baud);`  
  初始化 UART 外设、GPIO、（可选）DMA/中断接收，默认 8N1。

- `int uart_deinit(void);`（可选）  
  反初始化，释放资源。

- `int uart_set_baud(uint32_t baud);`（可选）  
  运行时修改波特率。

- `int uart_flush_rx(void);`（可选）  
  清空接收缓冲（环形缓冲或驱动 FIFO）。

#### 6.2.2 发送接口（阻塞/可超时）
- `int uart_write(const uint8_t *data, uint16_t len, uint32_t timeout_ms);`  
  发送 `len` 字节；`timeout_ms` 超时返回错误码。

- `int uart_write_all(const uint8_t *data, uint16_t len, uint32_t timeout_ms);`（可选）  
  保证“要么全部发送成功，要么失败”（适合上层协议帧发送）。

#### 6.2.3 接收接口（字节流/指定长度/可超时）
- `int uart_read(uint8_t *buf, uint16_t buf_len, uint16_t *out_len, uint32_t timeout_ms);`  
  从接收缓冲读取“已有数据”（最多 `buf_len`），返回实际读到的 `out_len`。  
  说明：适合协议解析状态机按需取数据。

- `int uart_read_exact(uint8_t *buf, uint16_t len, uint32_t timeout_ms);`（可选）  
  阻塞读取“刚好 len 字节”；超时返回错误码。  
  说明：适合固定头/固定长度段读取。

- `int uart_peek(uint8_t *buf, uint16_t buf_len, uint16_t *out_len);`（可选）  
  查看缓冲数据但不移除（调试/预解析用）。

#### 6.2.4 缓冲与回调（可选，推荐用于后续可靠协议）
- `int uart_set_rx_callback(void (*cb)(const uint8_t *data, uint16_t len));`  
  注册接收回调（中断/DMA 搬运到缓冲后在任务上下文触发更安全；实现细节自定）。

- `int uart_get_rx_available(uint16_t *len);`  
  查询当前 RX 缓冲可读字节数（便于做非阻塞解析）。

#### 6.2.5 诊断与状态（可选）
- `int uart_get_stats(uint32_t *tx_bytes, uint32_t *rx_bytes, uint32_t *rx_overrun, uint32_t *frame_err);`  
  获取统计信息，用于定位丢包/缓冲溢出/线路问题。

- `int uart_selftest(void);`（可选）  
  基本自检（例如回环/发送短帧检查）。

#### 6.2.6 第一阶段验收要求（串口部分）
- 能稳定发送/接收**二进制数据**（非仅字符串）
- 支持超时返回，不因对端断开而永久阻塞整个系统
- 连续接收时不丢数据（至少在预期峰值速率下不溢出；若溢出能计数并可观测）

> 注：后续“可靠协议”（SOF/SEQ/CRC/ACK/重传）将只依赖本节 API，不直接依赖 HAL/寄存器细节。

---

### 6.3 OLED（SSD1306 I2C）驱动 API（建议优先完成）
- `int oled_init(void);`
- `int oled_power(int on);`（可选）
- `int oled_clear(void);`
- `int oled_set_cursor(uint8_t x, uint8_t y);`
- `int oled_write_string(uint8_t x, uint8_t y, const char *s);`
- `int oled_update(void);`（若采用 framebuffer）
- `int oled_printf(uint8_t x, uint8_t y, const char *fmt, ...);`（可选）

配置项（需可修改）：
- I2C 地址（0x3C/0x3D）
- 分辨率（常见 128x64）
- 是否 framebuffer

---

### 6.4 MPU6050（I2C）驱动 API
- `int mpu6050_init(void);`
- `int mpu6050_set_rate(uint16_t hz);`
- `int mpu6050_set_accel_range(int range_g);`（2/4/8/16）
- `int mpu6050_set_gyro_range(int range_dps);`（250/500/1000/2000）
- `int mpu6050_read_raw(int16_t *ax, int16_t *ay, int16_t *az, int16_t *gx, int16_t *gy, int16_t *gz, int16_t *temp);`
- `int mpu6050_read_si(float *ax_g, float *ay_g, float *az_g, float *gx_dps, float *gy_dps, float *gz_dps, float *temp_c);`（可选）
- `int mpu6050_calibrate(uint16_t samples);`（可选）

---

### 6.5 ADC 传感器（光敏/热敏）驱动 API
- `int adc_sensors_init(void);`
- `int adc_read_raw(uint8_t channel, uint16_t *out);`
- `int adc_read_mv(uint8_t channel, uint16_t *mv);`（可选，需参考电压/校准）
- `int ldr_read(uint16_t *raw_or_mv);`（可选封装）
- `int ntc_read(uint16_t *raw_or_mv);`
- `int ntc_read_celsius(float *temp_c);`（可选，需要 NTC 参数/分压电阻）

---

### 6.6 W25Q64（SPI Flash）驱动 API
- `int w25qxx_init(void);`
- `int w25qxx_read_id(uint32_t *jedec_id);`
- `int w25qxx_read(uint32_t addr, uint8_t *buf, uint32_t len);`
- `int w25qxx_write(uint32_t addr, const uint8_t *buf, uint32_t len);`
- `int w25qxx_erase_sector(uint32_t addr);`（4KB）
- `int w25qxx_erase_block32k(uint32_t addr);`（可选）
- `int w25qxx_erase_block64k(uint32_t addr);`（可选）
- `int w25qxx_is_busy(int *busy);`
- `int w25qxx_sync(void);`（可选：等待写/擦完成）

---

### 6.7 蜂鸣器驱动 API
- `int buzzer_init(void);`
- `int buzzer_on(void);`
- `int buzzer_off(void);`
- `int buzzer_beep(uint16_t ms);`
- `int buzzer_pattern(uint8_t pattern_id);`（例如 WARN/ALARM 不同节奏）
- `int buzzer_tone(uint16_t freq_hz, uint16_t ms);`（可选：无源蜂鸣器）

---

### 6.8 输入：旋转编码器/按键 API（可后置，但先定接口）
**编码器**
- `int encoder_init(void);`
- `int encoder_read_delta(int *delta);`
- `int encoder_get_count(int32_t *count);`（可选）
- `int encoder_reset(void);`

**按键**
- `int key_init(void);`
- `int key_read(uint32_t *key_mask);`
- `int key_get_event(int *event);`（按下/抬起/长按，推荐事件化）

---

### 6.9 执行器：舵机与电机控制 API
**舵机 (X 轴)**
- `int servo_init(void);`
- `int servo_set_angle(float angle);`

**电机 (Y 轴平台移动)**
- `int motor_init(void);`
- `int motor_set_speed(int speed);`
- `int motor_stop(void);`

### 6.10 视觉感知：ESP32 侧 API
- `int ov7670_init(void);`
- `int vision_track_ball(uint16_t *x, uint16_t *y);`
- `int vision_send_to_stm32(uint16_t x, uint16_t y);`

---

## 7. 第一阶段验收标准（驱动阶段）
- OLED 能稳定显示多行文本（刷新不闪屏/不花屏）
- MPU6050 能稳定读出原始数据（静止时噪声合理）
- ADC 能稳定读出光敏/热敏变化（遮挡/加热有明显变化）
- 蜂鸣器可控鸣叫
- W25Q64 可读 JEDEC ID、可读写一段数据并校验一致
- 串口可用于基本调试输出（后续再叠加可靠协议）

---