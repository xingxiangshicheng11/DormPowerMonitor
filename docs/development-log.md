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

## M5 图表、导出与命令

### 已实现

- Qt Charts 趋势页：电压/电流/功率/电量曲线，按设备与时间窗（10/30/60 分钟）查询，自动刷新。
- 房间用电排行：按平均功率 Top 5，总览页展示，定时刷新。
- CSV/JSON 导出：历史查询结果导出，含 UTF-8 BOM、成功/失败提示。
- 命令下发：`get_status / set_limit / reset`，命令带唯一 seq，写入 commands 表。
- ACK 匹配：按 device_id + seq 匹配，更新状态为 ack/failed。
- 超时处理：5 秒无应答标记 timeout。
- 设备详情页：设备选择、实时参数、命令按钮、应答记录。
- 过程中修复：命令消息缺少 `msg_type: "command"` 字段（由 m5_test 发现）。

### 测试记录

M5 自测（`tests/m5_test`，18 项）：

```
PASS  csv export success / csv content correct / csv row count
PASS  json export success / json content correct
PASS  room ranking by avg power
PASS  server started / simulator client connected / device registered
PASS  send command / simulator received command
PASS  ack matched command / ack status persisted
PASS  send command for timeout / command pending
PASS  command timeout detected / timeout status persisted
ALL M5 TESTS PASSED
```

回归：分帧 5/5、网络 11/11、端到端 6/6、数据库 22/22 全部 PASS。

### 状态

- 图表/排行/导出/命令 ACK：已实现、已编译、已运行、已测试。
- 尚未最终验收（Release 打包、报告、视频待 M6）。

## 待办（M6）

- M6：系统测试、Release 构建、README、报告、演示视频。

## P1 增强：分时用电统计

### 已实现

- `StatisticsService`：时段划分（峰 08-11/18-22，平 07-08/11-18/22-23，谷 23-07），
  统计采样数、平均功率、最大功率、估算电量（按设备相邻样本电量差累计）。
- 趋势页新增分时统计表格（最近 24 小时，峰/平/谷三行）。

### 测试记录

分时统计自测（`tests/stats_test`，17 项）：

```
PASS  hour 6/7/8/10/11/17/18/21/22/23 时段边界
PASS  open database / three periods / period order
PASS  peak / flat / valley statistics correct
PASS  empty range returns zero stats
ALL STATS TESTS PASSED
```

### 状态

- 分时统计：已实现、已编译、已运行、已测试。

## P1 增强：系统设置持久化

### 已实现

- `AppConfig`：`AppDataLocation/config.ini` 读写（INI）；
  字段：listenPort、offlineTimeoutSec、powerLimitW、currentLimitA；非法值回退默认。
- 设置页：监听端口、离线超时、功率/电流阈值；"应用并保存设置"写入配置并立即生效。
- 启动加载配置：监听端口、告警阈值、离线超时；端口变更时重启监听并提示失败。
- `DeviceService::setOfflineTimeoutMs()` 使用配置的离线超时。

### 测试记录

配置自测（`tests/config_test`，13 项）：

```
PASS  default listen port 9000 / offline timeout 15s / power 1000W / current 5A
PASS  save config success / reload 四项配置
PASS  invalid port/timeout/power/current fall back to defaults
ALL CONFIG TESTS PASSED
```

### 状态

- 设置持久化：已实现、已编译、已运行、已测试。

## P2 增强：夜间异常用电规则

### 已实现

- 夜间时段：23:00 – 次日 06:00（按设备最后通信时间判定）。
- `NIGHT_SURGE`：夜间功率较上一次采样增长 ≥ 2 倍且 ≥ 150W。
- `NIGHT_LONG_HIGH`：夜间连续 5 次采样功率 > 300W。
- 共用告警冷却（30s）与入库流程；白天不触发；低功率采样会重置连续计数。

### 测试记录

夜间规则自测（`tests/night_rule_test`，8 项）：

```
PASS  open database
PASS  night power surge raises NIGHT_SURGE
PASS  daytime surge does not raise night alarm
PASS  no long-high alarm before 5 consecutive samples
PASS  night long-high raises after 5 consecutive samples
PASS  daytime long-high does not raise night alarm
PASS  normal low power at night raises no alarm
PASS  low power resets long-high streak
ALL NIGHT RULE TESTS PASSED
```

### 状态

- 夜间异常用电规则：已实现、已编译、已运行、已测试。

## 界面细节优化

- 总览页：系统状态改为动态（在线/总数、累计用电）；最近告警列表显示最近 5 条（时间/设备/等级/原因/状态）。
- 顶部状态文案：连接数改为"连接 N"（与实际 TCP 会话数一致，避免与设备数混淆）。
- 通信日志：移除未启用的方向下拉，新增关键字过滤（实时匹配；清空日志同时清空缓存记录）。
- 状态：已实现、已编译、已运行（界面目视确认待人工）。

## 报告内容草稿

- 新增 `docs/report-draft.md`：按统一模板整理报告内容（任务说明、架构、模块、数据库、协议、界面、测试、Git、AI 使用记录与问题分析）；
- 个人信息、界面截图、Git 截图与"本人对关键代码的理解"标注【待补充】，需本人完成。
