# 开发日志

记录各阶段完成内容与验证结果。状态区分：已实现 / 已编译 / 已运行 / 已测试 / 已验收。

## M1 工程检查与方案

- 完成选题对齐（题库 #8，方向一）。
- 完成实施计划与甘特图。
- 检查 Qt 5.12.11 + MinGW 7.3.0 环境。

## M2 主界面与工程结构

- 目录按分层重组：`network / models / services / database / charts / export / common / ui`。
- 主窗口：顶部标题栏 + 左侧导航 + `QStackedWidget` 8 页 + 状态栏。
- 8 个页面（PageBase 统一标题/说明/内容区）。
- `DeviceModel` + `DeviceFilterProxyModel`。
- 验证：编译通过；8 页切换自测 PASS。

## M3 TCP 通信与独立模拟器

### 已实现

- 协议常量与长度头分帧：`src/common/protocol.h`、`src/network/framecodec.*`。
- TCP 服务端与客户端会话：`src/network/tcpserver.*`、`clientsession.*`。
- 设备服务（注册/遥测/心跳/ACK、在线离线、统计）：`src/services/deviceservice.*`。
- 独立模拟器：12 虚拟设备、周期上报、心跳、命令应答、断线重连、在线离线切换、日志。
- 监控端联动：设备列表实时刷新、总览统计、通信日志、自动监听 9000。

### 测试记录

分帧自测（`tests/framecodec_test`）：

```
PASS  single frame
PASS  split packet (half packet)
PASS  sticky packets
PASS  oversized frame rejected
PASS  invalid json dropped
ALL FRAME TESTS PASSED
```

网络自测（`tests/net_test`）：

```
PASS  server start on ephemeral port
PASS  server listening
PASS  client connected
PASS  server accepted 1 session
PASS  device registered in model
PASS  device online after register
PASS  telemetry applied to model
PASS  telemetry values correct
PASS  heartbeat keeps device online
PASS  invalid frame did not crash
PASS  device offline after disconnect
ALL NETWORK TESTS PASSED
```

端到端自测（`tests/e2e_test`，模拟器 12 设备 + 监控端）：

```
PASS  monitor server started
PASS  simulator client connected
PASS  12 devices registered in model
PASS  12 devices online
PASS  telemetry values received from devices
PASS  all devices offline after disconnect
ALL E2E TESTS PASSED
```

### 状态

- 通信链路：已实现、已编译、已运行、已测试。
- 尚未进入最终验收（数据库/图表/告警/导出/报告的完整流程待后续阶段）。

## M4 数据库与核心业务

### 已实现

- 数据库管理器与 SQLite 五表：`devices / telemetry / alarms / commands / logs`（含主键、索引）。
- 仓储层：`DeviceRepository / TelemetryRepository / AlarmRepository / CommandRepository / LogRepository`。
- `DeviceService` 写入设备与遥测；`AlarmService` 阈值告警（功率 > 1000W、电流 > 5A，冷却 30s）、确认/备注/关闭。
- 告警中心页：列表、等级筛选、确认/备注/关闭（写库并刷新）。
- 历史查询页：按房间与时间范围查询数据库并展示。
- 启动恢复：重新打开程序时加载历史设备、告警、房间列表。
- 数据库错误有提示（QMessageBox + 日志）。

### 测试记录

数据库/告警自测（`tests/db_test`，22 项）：

```
PASS  open database and create schema
PASS  device upsert / loaded
PASS  telemetry insert x3 / query by room / distinct rooms
PASS  alarm raised on over power / cooldown / confirm / note / close
PASS  command insert / ack update / log insert
PASS  reopen database / device persisted / telemetry persisted / alarm persisted
ALL DB TESTS PASSED
```

回归：分帧 5/5、网络 11/11、端到端 6/6 全部 PASS。

### 状态

- 数据库/告警/历史查询：已实现、已编译、已运行、已测试。
- 尚未最终验收（Charts/导出/命令 UI/Release/报告待后续）。

## 待办（M5–M6）

- M5：Qt Charts 趋势、房间排行/分时统计、CSV/JSON 导出、命令下发与 ACK 匹配/超时。
- M6：测试、Release、报告、视频。
