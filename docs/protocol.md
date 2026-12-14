# 通信协议说明（TCP + JSON）

本项目监控端（DormPowerMonitor）与设备模拟器（DormSimulator）通过 TCP 通信，消息体统一为 JSON，并采用长度头分帧。

## 1. 分帧规则

TCP 是字节流，不保证一次 `read` 对应一条消息，必须自行分帧：

```
+----------------+---------------------------+
| 4 字节大端长度 |  JSON 消息体（UTF-8）      |
+----------------+---------------------------+
```

- 长度表示 JSON 体的字节数，**不含** 4 字节头。
- 单帧上限 `1 MB`，超过视为非法帧，丢弃并清空该连接缓冲。
- 接收端维护缓冲：不足一帧时等待（半包）；一次收到多帧时逐帧解析（粘包）。
- JSON 解析失败或非对象：丢弃该帧，不影响后续帧，不崩溃。

实现：`src/network/framecodec.{h,cpp}`（`FrameCodec::encode` / `FrameParser::append`）。
自测：`tests/framecodec_test`（完整帧/半包/粘包/超长/非法 JSON）。

## 2. 消息通用字段

| 字段 | 类型 | 说明 |
|---|---|---|
| device_id | string | 设备唯一标识，如 `A101` |
| room | string | 房间编号，如 `A101` |
| msg_type | string | 消息类型（见下表） |
| timestamp | number | 毫秒时间戳 |
| seq | number | 消息序号（按设备递增；命令/应答用同一序号配对） |
| payload | object | 业务数据 |

## 3. 消息类型

| msg_type | 方向 | 说明 |
|---|---|---|
| register | 设备→监控 | 设备注册 |
| telemetry | 设备→监控 | 用电遥测 |
| heartbeat | 设备→监控 | 心跳 |
| event | 设备→监控 | 事件/告警 |
| command | 监控→设备 | 控制命令 |
| ack | 设备→监控 | 命令应答 |

### 3.1 register

```json
{
  "device_id": "A101",
  "room": "A101",
  "msg_type": "register",
  "timestamp": 1796100000000,
  "seq": 1,
  "payload": { "type": "meter" }
}
```

### 3.2 telemetry

```json
{
  "device_id": "A101",
  "room": "A101",
  "msg_type": "telemetry",
  "timestamp": 1796100002000,
  "seq": 2,
  "payload": { "voltage": 220.5, "current": 1.25, "power": 275.6, "energy": 12.8 }
}
```

字段单位：电压 V、电流 A、功率 W、电量 kWh。

### 3.3 heartbeat

```json
{
  "device_id": "A101",
  "msg_type": "heartbeat",
  "timestamp": 1796100005000,
  "seq": 3,
  "payload": { "status": "online" }
}
```

### 3.4 command（监控→设备）

```json
{
  "device_id": "A101",
  "msg_type": "command",
  "command": "set_limit",
  "params": { "power_limit": 0 },
  "seq": 100,
  "timestamp": 1796100006000
}
```

命令类型：`get_status`、`reset`、`set_limit`、`set_threshold`（后续阶段完善）。

### 3.5 ack（设备→监控）

```json
{
  "device_id": "A101",
  "msg_type": "ack",
  "timestamp": 1796100006000,
  "seq": 100,
  "payload": { "result": "ok", "error": "" }
}
```

`seq` 必须等于对应命令的 `seq`，监控端据此匹配命令与应答。

### 3.6 event

```json
{
  "device_id": "A101",
  "msg_type": "event",
  "timestamp": 1796100007000,
  "seq": 4,
  "payload": { "level": "warn", "code": "OVERPOWER", "message": "功率超限" }
}
```

## 4. 在线状态与异常处理

- 设备心跳周期：5 秒；监控端 15 秒未收到任何消息判定离线（`Protocol::kOfflineTimeoutMs`）。
- 连接断开：该连接上出现过的所有设备置为离线。
- 非法/超长/非 JSON 帧：丢弃并记录，不断开连接、不崩溃。
- 命令超时：在命令阶段实现重试与超时标记。

## 5. 典型流程

```
设备连接 TCP
  → register
  → telemetry / heartbeat（周期）
监控端下发 command
  → 设备返回 ack（相同 seq）
设备断开
  → 监控端将该连接下设备置离线
```
