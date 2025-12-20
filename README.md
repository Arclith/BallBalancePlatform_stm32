# EdgeSense：STM32 + ESP32 断网可用的环境/设备健康监测终端（RT-Thread）

> 目标：做一个可写入简历、可演示、工程化程度高的嵌入式项目。  
> 核心亮点：**RT-Thread 多线程**、**本地异常检测（轻量 Edge AI）**、**W25Q64 离线日志/断点续传**、**STM32↔ESP32 可靠协议**、**MQTT 上云与远程配置**。  
> 约束：STM32F103C8T6 资源有限，算法与架构强调“可解释、可调参、可靠性”。

---

## 1. 项目概述

本项目构建一个“边缘智能监测终端”：

- **STM32F103** 负责：
  - 采集：温度（热敏）、光照（光敏）、振动/姿态（MPU6050）
  - 本地处理：滑窗特征提取 + 自适应阈值异常检测
  - 本地显示：OLED 状态/告警/UI 菜单
  - 本地存储：W25Q64 环形日志（断网也能记录）
  - 与 ESP32 通信：UART 自定义可靠协议（CRC、ACK、重传、去重）

- **ESP32** 负责：
  - Wi-Fi 连接与网络重连
  - MQTT/HTTP 上报
  - 远程下发配置（阈值/采样率/上报周期），转发给 STM32
  - 作为“网关”，保证断网恢复后批量补传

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
- 热敏电阻传感器模块（模拟/数字输出）
- 光敏电阻传感器模块（模拟/数字输出）
- MPU6050 陀螺仪/加速度计模块（I2C）

**存储**
- W25Q64 SPI Flash 模块（已焊接排针）

**告警与执行**
- 有源蜂鸣器模块（低电平触发）
- （可选）无源蜂鸣器
- TB6612 电机驱动模块
- 130 直流电机 + 风扇叶
- 舵机 9g（可选扩展）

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

### 4.1 数据流（从采集到上云）
1. 传感器采样（STM32）→ 2. 滑窗特征提取 → 3. 异常检测生成事件  
4. 事件/采样写入 W25Q64（环形日志）  
5. STM32 通过 UART 可靠协议发送“待上报记录”给 ESP32  
6. ESP32 MQTT/HTTP 上云，云端 ACK → ESP32 回 ACK → STM32 标记已上报/推进队列

### 4.2 模块划分
- **采集层**：ADC（热敏/光敏）、I2C（MPU6050）
- **算法层**：特征提取、异常检测
- **存储层**：W25Q64（日志、配置）
- **UI 层**：OLED + 编码器/按键菜单
- **通信层**：
  - STM32↔ESP32：UART 可靠协议（应用层）
  - ESP32↔云：MQTT（QoS1）或 HTTP

---

## 5. 软件架构（RT-Thread / ESP-IDF）

### 5.1 STM32（RT-Thread）线程与职责

建议线程（可按资源裁剪）：

1. `sensor_task`（周期 100ms~1s）
   - 读取 ADC（温度/光照）与 MPU6050
   - 统一生成 `sample_t{ts, temp, light, ax, ay, az, gx, gy, gz}`

2. `feature_task`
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

- `uart_bridge`：解析 STM32 帧、ACK、队列化上传请求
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

- 基于 RT-Thread 设计多线程数据采集/处理/显示/存储/通信架构，采用消息队列与事件机制解耦模块。
- 设计并实现 STM32↔ESP32 UART 可靠传输协议（CRC16、ACK/重传、序号去重、心跳），支持断网缓存与恢复后补传。
- 实现 W25Q64 环形日志存储与断点续传队列，支持断电恢复与数据一致性校验。
- 在 MCU 端实现轻量异常检测（滑窗特征 + EWMA/z-score + 滞回），实现告警分级与执行器联动。
- 构建 ESP32 Wi-Fi + MQTT 上云链路，实现遥测/事件/状态分主题上报与远程参数下发。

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

### 6.9 执行器：TB6612 电机/风扇 API（加分项）
- `int motor_init(void);`
- `int motor_set_enable(int en);`
- `int motor_set_dir(int dir);`
- `int motor_set_speed(uint8_t duty_0_100);`
- `int motor_brake(void);`（可选）
- `int motor_stop(void);`

---

## 7. 第一阶段验收标准（驱动阶段）
- OLED 能稳定显示多行文本（刷新不闪屏/不花屏）
- MPU6050 能稳定读出原始数据（静止时噪声合理）
- ADC 能稳定读出光敏/热敏变化（遮挡/加热有明显变化）
- 蜂鸣器可控鸣叫
- W25Q64 可读 JEDEC ID、可读写一段数据并校验一致
- 串口可用于基本调试输出（后续再叠加可靠协议）

---