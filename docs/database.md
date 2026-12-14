# 数据库设计说明

系统使用 SQLite（Qt SQL），单连接入口在主线程中统一读写，避免多线程竞争同一连接。

## 1. 初始化方案

- 数据库文件：`QStandardPaths::AppDataLocation` 下的 `dormpower.db`。
  - `main.cpp` 设置了 `organizationName = DormCourse`、`applicationName = DormPowerMonitor`。
  - Windows 典型路径：`C:\Users\<用户>\AppData\Roaming\DormCourse\DormPowerMonitor\dormpower.db`。
- 首次启动时 `DatabaseManager::open()` 自动建库并执行 `initSchema()`（`CREATE TABLE/INDEX IF NOT EXISTS`），无需手工建表。
- 数据库打开失败：状态栏/日志记录错误，弹出 `QMessageBox::warning`，历史与告警功能降级但程序不崩溃。
- 重置数据：关闭程序后删除上述 `dormpower.db` 文件，下次启动重新建库。

## 2. 表结构

### devices（设备信息）

| 字段 | 类型 | 说明 |
|---|---|---|
| device_id | TEXT PRIMARY KEY | 设备唯一标识，如 A101 |
| room | TEXT NOT NULL | 房间编号 |
| type | TEXT | 设备类型，默认 meter |
| online | INTEGER | 0 离线 / 1 在线 |
| last_seen | INTEGER | 最近通信时间（毫秒时间戳） |
| created_at | INTEGER | 创建时间 |
| updated_at | INTEGER | 更新时间 |

### telemetry（遥测历史）

| 字段 | 类型 | 说明 |
|---|---|---|
| id | INTEGER PRIMARY KEY AUTOINCREMENT | 自增主键 |
| device_id | TEXT NOT NULL | 设备标识 |
| room | TEXT | 房间 |
| ts | INTEGER NOT NULL | 时间戳（毫秒） |
| voltage / current / power / energy | REAL | 电压/电流/功率/电量 |

索引：`idx_telemetry_device_ts(device_id, ts)`、`idx_telemetry_ts(ts)`。

### alarms（告警事件）

| 字段 | 类型 | 说明 |
|---|---|---|
| id | INTEGER PRIMARY KEY AUTOINCREMENT | 告警编号 |
| device_id / room | TEXT | 设备/房间 |
| level | TEXT NOT NULL | 严重/警告/提示 |
| code | TEXT NOT NULL | OVERPOWER / OVERCURRENT 等 |
| message | TEXT | 告警原因 |
| value / threshold | REAL | 触发值 / 阈值 |
| ts | INTEGER NOT NULL | 发生时间 |
| confirmed | INTEGER | 是否确认 |
| note | TEXT | 备注 |
| closed | INTEGER | 是否关闭 |
| confirmed_at / closed_at | INTEGER | 确认/关闭时间 |

索引：`idx_alarms_ts(ts)`、`idx_alarms_device(device_id)`。

### commands（命令与应答）

| 字段 | 类型 | 说明 |
|---|---|---|
| id | INTEGER PRIMARY KEY AUTOINCREMENT | 自增主键 |
| device_id | TEXT NOT NULL | 目标设备 |
| command | TEXT NOT NULL | get_status / set_limit / reset 等 |
| params | TEXT | 参数 JSON |
| seq | INTEGER NOT NULL | 命令序号（与 ACK 配对） |
| status | TEXT | sent / ack / failed / timeout |
| ts | INTEGER NOT NULL | 下发时间 |
| ack_ts | INTEGER | 应答/超时时间 |
| result / error | TEXT | 执行结果与错误信息 |

索引：`idx_commands_device_seq(device_id, seq)`。

### logs（通信与系统日志）

| 字段 | 类型 | 说明 |
|---|---|---|
| id | INTEGER PRIMARY KEY AUTOINCREMENT | 自增主键 |
| ts | INTEGER NOT NULL | 时间 |
| direction | TEXT | sys / rx / tx |
| device_id | TEXT | 相关设备 |
| raw | TEXT | 日志内容 |
| parsed_ok | INTEGER | 解析是否成功 |

索引：`idx_logs_ts(ts)`。

## 3. 仓储层

| 类 | 文件 | 职责 |
|---|---|---|
| DatabaseManager | `src/database/databasemanager.*` | 连接、建表、错误返回 |
| DeviceRepository | `devicerepository.*` | 设备写入/加载 |
| TelemetryRepository | `telemetryrepository.*` | 遥测写入、按房间/时间查询、房间排行 |
| AlarmRepository | `alarmrepository.*` | 告警写入/查询/确认/备注/关闭/未确认数 |
| CommandRepository | `commandrepository.*` | 命令写入、ACK/超时状态更新 |
| LogRepository | `logrepository.*` | 日志写入 |

所有操作均检查返回值/错误信息，失败时通过 `QString *error` 返回并记录日志。
