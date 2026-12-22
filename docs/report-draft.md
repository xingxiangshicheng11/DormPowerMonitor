# 《Qt 应用程序开发》课程设计报告（内容草稿）

> 使用说明：本文件为报告**内容草稿**，正式提交时请粘贴到《03_课程设计报告模板_2026秋季.docx》并删除模板提示文字。
> 标注【待补充】【按实际填写】处需本人完成（个人信息、界面截图、Git 截图、AI 对话摘要等）；所有测试数据与报文均来自本项目实际代码与测试输出。

---

## 项目基本信息

| 项目基本信息 | 填写内容 |
|---|---|
| 项目名称 | 智慧宿舍用电监测与安全提醒系统 |
| 选题方向 | 智能家居与环境物联网 |
| 专业班级 | 【待填写】 |
| 学号 | 【待填写】 |
| 姓名 | 【待填写】 |
| 指导教师 | 【待填写】 |
| 硬件与数据条件 | 软件模拟为主（12 个虚拟宿舍节点）；小熊派-Pico 可选，本版本未接入真实硬件 |
| 完成日期 | 2026-12-【待填写】 |

## 开发环境

| 项目项 | 具体配置/说明 |
|---|---|
| 硬件/设备 | 软件模拟（独立 GUI 模拟器 DormSimulator，12 虚拟设备）；真实硬件未接入 |
| 数据来源 | 模拟器按规则生成结构化遥测，经 TCP 发送；数据经接收、解析、入库与展示 |
| Qt 版本与编译器 | Qt 5.12.11；MinGW 7.3.0 64-bit |
| C++ 标准与操作系统 | C++11；Windows 11（构建环境 Qt Creator 4.15.0） |
| 第三方库/工具 | 无第三方库；使用 Qt Widgets / Network / Sql / Charts |

---

# 一、设计任务说明

## 1.1 项目背景、目标与选题说明

本项目面向宿舍楼用电管理场景，目标用户为宿舍管理员/学生。拟解决的问题是：宿舍用电分散、缺乏集中监测与及时告警手段，异常用电（超功率、夜间异常用电）难以及时发现与追溯。

选题来源为课程设计题库第 8 题「智慧宿舍用电监测与安全提醒系统」（方向一：智能家居与环境物联网）。项目目标是基于 Qt Widgets 开发一套桌面监控系统：集中接收各房间用电数据、实时展示设备状态与用电参数、按阈值与规则产生告警并支持确认备注、提供历史查询/趋势/分时统计/导出，并支持向设备下发控制命令与应答处理。

功能边界：仅使用低电压模拟数据与软件模拟器，不接触市电，不接入真实门锁/计量装置；不做视觉识别；不做用户登录权限。Qt 桌面端承担设备管理、数据展示、命令控制、告警管理与信息交互的核心职责，设备模拟器作为独立程序通过 TCP 与监控端通信。

## 1.2 核心功能与需求分析

| 编号 | 功能 | 说明 | 级别 |
|---|---|---|---|
| F1 | 设备接入与在线管理 | TCP 监听、多连接、注册、心跳、离线判定、断线离线 | 必做 |
| F2 | 用电参数实时监测 | 电压/电流/功率/电量；设备列表（Model/View + 搜索/过滤） | 必做 |
| F3 | 阈值告警 | 功率>1000W、电流>5A 触发；30s 冷却；确认/备注/关闭 | 必做 |
| F4 | 用电趋势 | Qt Charts 电压/电流/功率/电量曲线（按设备与时间窗） | 必做 |
| F5 | 异常事件确认 | 告警确认、备注、关闭，状态入库并可筛选 | 必做 |
| F6 | 数据导出 | 按查询结果导出 CSV / JSON，成功/失败提示 | 必做 |
| B | 基础命令链路 | `get_status / set_limit / reset` 下发 + ACK 匹配 + 超时 | 必做 |
| E1 | 处置命令完整链路 | 命令与 ACK 统一 seq 匹配、超时 5s 标记、状态入库 | 拓展（已实现） |
| E2 | 房间用电排行 | 按平均功率 Top 5（总览页） | 拓展（已实现） |
| E3 | 分时统计 | 峰/平/谷时段采样数、平均/最大功率、估算电量 | 拓展（已实现） |
| E4 | 异常用电规则 | 夜间功率突增、夜间持续高功率（23:00–06:00） | 拓展（已实现） |
| E5 | 通信日志 | 连接/遥测/告警/命令/应答日志 + 关键字过滤 | 拓展（已实现） |
| E6 | 系统设置持久化 | 端口/离线超时/告警阈值写入 config.ini，启动加载并生效 | 拓展（已实现） |

## 1.3 硬件条件、数据来源与开发环境

采用**软件模拟路线**：
- 模拟器 `DormSimulator` 为独立 GUI 程序，内置 12 个虚拟设备（A101–A112），每个设备自身维护电压/电流/功率/电量，按可配置周期（默认 2000ms）生成遥测，并通过 TCP 发送。
- 数据生成规则：电压 217~223V；电流在基础负载附近波动，约 5% 概率出现超载（用于告警测试）；功率=电压×电流；电量按时间累加。
- 数据来源经过完整链路：模拟器 TCP 发送 → 监控端 4 字节长度头分帧 → JSON 解析 → DeviceService → DeviceModel/界面 + SQLite 入库。
- 未接入真实 ESP32/小熊派硬件（可选扩展未实施）。

开发环境见上表。

## 1.4 开发计划

开发计划与甘特图见 `docs/开发计划甘特图.xlsx`（计划周期 2026-12-01 ~ 12-27，5 阶段 18 个任务）。

【待插入：开发计划甘特图截图】

计划与实际：需求/设计、骨架、界面、通信/模拟器、数据库/告警、图表/导出/命令、测试与 Release 均按计划完成；P1/P2 增强项在后期补充完成；因使用 AI 辅助开发，实际进度整体提前。提交时间以真实工作时段记录，未回填或伪造时间。

---

# 二、系统架构设计

## 2.1 系统总体架构与数据流

【待插入：图1 系统总体架构与数据流图（可参考下方文字绘制）】

```
+--------------------+        TCP + JSON（4字节大端长度头分帧）        +---------------------------+
| DormSimulator      | ----------------------------------------------> | DormPowerMonitor          |
| 12 虚拟设备        |   register / telemetry / heartbeat / ack        | TcpServer + ClientSession |
| VirtualDevice      | <---------------------------------------------- | FrameParser               |
| TcpClient（重连）  |                command                          | DeviceService             |
+--------------------+                                                 +-------------+-------------+
                                                                                     |
                       +-------------------------------------------------------------+----------------------+
                       |                             |                      |                      |
                DeviceModel(View)            AlarmService           TelemetryRepository     CommandService
                       |                             |                      |                      |
                 8 个功能页面                alarms 表 + 告警页       SQLite 五表           commands 表 + ACK/超时
```

数据流说明：设备上报 → 分帧解析 → `DeviceService` 处理（更新 `DeviceModel`、写设备/遥测/日志）→ 界面自动刷新；遥测同时触发 `AlarmService` 判断阈值/夜间规则 → 写 `alarms` → 告警页/总览刷新。下行：界面命令 → `CommandService` 生成带 seq 的 command → 会话发送 → 模拟器回 ack → 按 device_id+seq 匹配并更新 `commands`（超时由定时器标记）。

## 2.2 模块划分与职责

| 模块名称 | 主要职责 | 输入与输出 | 关键类/函数及技术 |
|---|---|---|---|
| 界面层 | 导航、8 个功能页、状态反馈、命令交互 | 用户操作/模型数据 → 界面显示 | `MainWindow`、`PageBase`、各页面；Widgets、信号槽、Model/View |
| 通信接入层 | 监听、多连接、分帧、消息分发 | 字节流 ↔ JSON 消息 | `TcpServer`、`ClientSession`、`FrameCodec`/`FrameParser`；QTcpServer/QTcpSocket |
| 业务逻辑层 | 设备状态、告警规则、命令与超时、统计 | 消息/遥测 → 模型更新、告警、命令状态 | `DeviceService`、`AlarmService`、`CommandService`、`StatisticsService` |
| 数据持久化层 | SQLite 建表与读写、历史查询、配置读写 | 业务数据 ↔ 数据库/配置文件 | `DatabaseManager`、`DeviceRepository`、`TelemetryRepository`、`AlarmRepository`、`CommandRepository`、`LogRepository`、`AppConfig` |
| 导出 | CSV/JSON 导出 | 查询结果 → 文件 | `ExportService` |
| 独立模拟器 | 12 虚拟设备、上报/心跳/应答/重连 | 生成消息 ↔ 发送/接收 | `SimulatorWindow`、`VirtualDevice`、`TcpClient` |

## 2.3 数据模型与持久化设计

SQLite 数据库：`QStandardPaths::AppDataLocation/dormpower.db`，首次启动自动建表（`CREATE TABLE/INDEX IF NOT EXISTS`）。

| 数据表 | 关键字段 | 说明 |
|---|---|---|
| devices | device_id(PK), room, type, online, last_seen, created_at, updated_at | 设备信息与在线状态 |
| telemetry | id(PK), device_id, room, ts, voltage, current, power, energy | 遥测历史（索引 device_id+ts、ts） |
| alarms | id(PK), device_id, room, level, code, message, value, threshold, ts, confirmed, note, closed, confirmed_at, closed_at | 告警记录（索引 ts、device_id） |
| commands | id(PK), device_id, command, params, seq, status, ts, ack_ts, result, error | 命令与应答状态 |
| logs | id(PK), ts, direction, device_id, raw, parsed_ok | 通信/系统日志 |

完整说明见 `docs/database.md`。

## 2.4 设备通信与消息协议设计

通信方式：TCP；分帧：**4 字节大端长度头 + UTF-8 JSON 体**，单帧上限 1MB；半包缓存等待、粘包逐帧解析、非法/超长帧丢弃并计数。

| 方向 | 消息类型 | 关键字段 |
|---|---|---|
| 设备→监控 | register | device_id, room, type, msg_type, timestamp, seq, payload |
| 设备→监控 | telemetry | device_id, room, msg_type, timestamp, seq, payload{voltage,current,power,energy} |
| 设备→监控 | heartbeat | device_id, msg_type, timestamp, seq, payload{status} |
| 监控→设备 | command | device_id, msg_type="command", command, params, seq, timestamp |
| 设备→监控 | ack | device_id, msg_type="ack", seq, payload{result, error} |

典型报文：
```json
{"device_id":"A101","room":"A101","msg_type":"telemetry","timestamp":1796100002000,"seq":2,
 "payload":{"voltage":220.5,"current":1.25,"power":275.6,"energy":12.8}}
```
```json
{"device_id":"A101","msg_type":"command","command":"set_limit","params":{"power_limit":0},"seq":1001,"timestamp":1796100006000}
```
异常处理：心跳 5s、15s 超时判离线；连接断开时该连接下所有设备置离线；命令 5s 无 ACK 标记 timeout；非法报文不崩溃。完整协议见 `docs/protocol.md`。

## 2.5 多线程与异步任务设计

| 线程/任务 | 执行内容 | 启动/停止方式 | 与 UI 或其他模块的通信 |
|---|---|---|---|
| 主线程 | 界面显示与用户交互 | 程序启动/退出 | 信号与槽 |
| 网络 I/O | QTcpSocket/QTcpServer 异步事件 | 主线程事件循环，无额外线程 | 信号槽回调 `ClientSession`/`TcpServer` |
| 定时任务 | 心跳/离线检查（3s）、命令超时（500ms）、排行刷新（5s）、趋势刷新（3s） | `QTimer` | 信号槽更新模型/界面 |

说明：本版本未额外创建 `QThread`。`QTcpSocket` 为异步非阻塞，当前数据量下 SQLite 写入与图表查询耗时可接受；所有跨模块更新均通过信号槽在 Qt 事件循环中完成，未从工作线程直接操作界面。

## 2.6 摄像头/多媒体功能设计

不适用（本项目不涉及摄像头与视觉识别）。

## 2.7 Qt 界面设计与 Model/View 组织

【待插入：图2 主界面与导航结构截图】

- 顶部标题栏（系统名、当前页、监听/连接状态）；左侧 `QListWidget` 导航；中部 `QStackedWidget` 8 页；底部 `QStatusBar` 提示。
- 8 页：总览看板、设备管理、设备详情与处置、用电趋势、告警中心、历史查询与导出、通信日志、系统设置。
- Model/View：`DeviceModel : QAbstractTableModel` 提供 8 列设备数据；`DeviceFilterProxyModel : QSortFilterProxyModel` 实现搜索与在线/离线过滤；`QTableView` 自动随模型刷新。
- 状态反馈：连接状态、命令 seq/状态（sent/ack/failed/timeout）、告警未确认数、日志与状态栏双通道提示。
- 总览页动态统计卡片/系统状态文字/排行表/最近告警；趋势页 Qt Charts + 分时统计表；告警页等级筛选与确认/备注/关闭；日志页关键字过滤。

---

# 三、系统实现与测试

## 3.1 系统界面与核心功能实现

> 以下每张截图请本人运行程序后截取并插入；说明文字可直接使用。

- **图3（待截图）设备管理页**：展示 12 台设备实时电压/电流/功率/电量，使用 `DeviceModel + QSortFilterProxyModel + QTableView`，支持搜索与状态过滤。
- **图4（待截图）设备详情与命令应答**：选择设备后显示实时参数，点击"获取状态/远程限电/复位"下发命令，显示 seq、状态（ack/timeout）与结果。
- **图5（待截图）告警中心**：阈值告警/夜间规则告警入库，支持确认（备注）与关闭；总览页同步"未确认告警"与最近告警。
- **图6（待截图）趋势曲线与分时统计**：Qt Charts 绘制所选设备指标曲线，下方峰/平/谷统计表。
- **图7（待截图）历史查询与导出**：按房间/时间查询 SQLite 历史遥测，导出 CSV/JSON。

## 3.2 功能测试与异常测试

本项目共有 8 套自动化测试、**100 项用例全部 PASS**（详见 `docs/test-report.md`）。下表选取代表性用例：

| 编号 | 测试条件/输入 | 操作步骤 | 预期结果 | 实际结果与证据 |
|---|---|---|---|---|
| T01 | 无 Qt 环境的 Release 目录 | 启动监控端/模拟器 | 程序正常启动 | 启动后 3s 存活，PASS |
| T02 | TcpServer 监听端口 | QTcpSocket 连接并发送注册 | 设备进入模型且在线 | `tests/net_test` PASS |
| T03 | 长度头帧拆成两次发送 | 分两次写入 socket | 半包缓存后正确解析 | `tests/framecodec_test` "split packet" PASS |
| T04 | 两帧粘包一次发送 | 一次写入两帧 | 解析出 2 帧 | "sticky packets" PASS |
| T05 | 超长长度头 / 非法 JSON | 发送非法帧 | 丢弃、不崩溃 | "oversized frame rejected" / "invalid json dropped" PASS |
| T06 | 12 台设备注册并上报 | 模拟器发送 register+telemetry | 模型 12 行、全部在线、遥测数值正确 | `tests/e2e_test` PASS |
| T07 | 模拟器断开连接 | 断开 TCP | 该连接下 12 设备全部离线 | `tests/e2e_test` PASS |
| T08 | 功率 2000W（阈值 1000W） | checkTelemetry | 产生 OVERPOWER 告警并入库，30s 内不重复 | `tests/db_test` PASS |
| T09 | 告警记录 id | 确认(备注)/改备注/关闭 | 状态、备注、未确认数正确 | `tests/db_test` PASS |
| T10 | 关闭并重新打开数据库 | 重新加载设备/遥测/告警 | 数据仍存在且字段一致 | `tests/db_test` PASS |
| T11 | 夜间功率 100W→300W；白天同样变化 | 规则判断 | 夜间产生 NIGHT_SURGE，白天不产生 | `tests/night_rule_test` PASS |
| T12 | 夜间连续 5 次 350W；白天同样 | 规则判断 | 夜间第 5 次产生 NIGHT_LONG_HIGH，白天不产生 | `tests/night_rule_test` PASS |
| T13 | 历史遥测 2 条 | 导出 CSV / JSON | CSV 表头+行数正确；JSON 数组与字段正确 | `tests/m5_test` PASS |
| T14 | 监控端下发 reset 命令 | 模拟器侧读取帧 | 收到 msg_type=command、command=reset | `tests/m5_test` PASS |
| T15 | 模拟器回 ACK(ok)；另一命令不应答 | 等待 5s | ACK 入库为 ack；超时入库为 timeout | `tests/m5_test` PASS |
| T16 | 峰/平/谷构造数据 | 分时统计 | 时段边界与采样/功率/电量统计正确 | `tests/stats_test` PASS |
| T17 | 保存自定义配置/写入非法值 | AppConfig save/load | 正确回读；非法值回退默认 | `tests/config_test` PASS |

## 3.3 设备接入或模拟运行验证

模拟器运行：12 设备、周期上报、心跳、命令应答、在线/离线切换、自动重连；日志窗口显示连接与命令记录。

典型精简日志（实际运行格式）：
```
[HH:mm:ss] 已连接服务器 127.0.0.1:9000
[HH:mm:ss] 设备注册：A101（房间 A101）
[HH:mm:ss] 遥测 A101  U=220.5V I=1.25A P=275.6W
[HH:mm:ss] 下发命令：A101 → reset (seq=1001)
[HH:mm:ss] 收到命令 A101 → reset (seq=1001)
[HH:mm:ss] 发送 ACK：A101 seq=1001 ok
[HH:mm:ss] 命令应答：A101 reset seq=1001 → ok
```

【待插入：图8 模拟器运行截图 + 通信日志页截图】

## 3.4 Git 版本管理记录

- 当前共 18 次有效提交，提交粒度按功能/测试/文档拆分，提交信息采用 `type(scope): 内容`。
- 关键提交：
  - `c910157` feat(monitor)：接入 TCP 设备数据、在线状态与通信日志
  - `5bff0b3` feat(db)：SQLite 持久化、阈值告警与历史查询
  - `91d076b` feat(chart/export/command)：趋势曲线与排行、导出、命令 ACK/超时
  - `0dc54f0` feat(config)：系统设置持久化
  - `965b489` docs：同步测试报告/README/实施计划与提交节奏

【待插入：Git 提交历史截图】

---

# 四、AI Coding 工具使用记录

## 4.1 AI 工具使用情况

| AI 工具名称 | 版本/平台 | 使用环节与用途 | 本人审查/修改方式 |
|---|---|---|---|
| 【按实际填写，如 opencode/DeepSeek】 | 【版本】 | 需求讨论、架构/协议设计、代码生成与重构、测试用例设计、错误定位 | 【待补充：本人运行验证、阅读代码、修改/确认之处】 |

## 4.2 关键 Prompt 与使用过程记录（摘要）

| 序号 | Prompt/任务描述 | AI 输出摘要 | 本人修改、验证与理解 |
|---|---|---|---|
| 1 | 阅读课程材料并确定选题与分层架构 | 选题 #8 对齐、分层目录、协议字段与 SQLite 五表方案 | 核对题库原文，确认方向一，检查架构/表结构后采用 |
| 2 | 实现 4 字节长度头分帧与自测 | FrameCodec/FrameParser + 半包/粘包/超长/非法 JSON 用例 | 运行测试 5/5 PASS，理解缓冲与长度头处理 |
| 3 | 实现 TcpServer + 12 设备独立模拟器并联调 | 监听/会话/虚拟设备/上报/心跳/ACK/重连代码 | 编译并运行自测与联调，检查协议字段 |
| 4 | 实现数据库、告警、命令 ACK/超时、图表与导出 | 仓储层、AlarmService、CommandService、TrendPage、ExportService | 逐项运行测试，修复测试发现的问题（见 4.3） |

## 4.3 AI 生成代码审查与问题分析（2 例）

**问题1：命令消息缺少 `msg_type` 字段，导致模拟器不识别命令**
- 涉及文件/函数：`src/services/commandservice.cpp` → `CommandService::sendCommand`
- AI 初版方案：构造 `{device_id, command, params, seq, timestamp}` 直接发送。
- 实际问题：模拟器 `onClientMessage` 只处理 `msg_type == "command"`，因此不回应 ACK；`tests/m5_test` 的 "simulator received command" 用例失败。
- 定位过程：阅读测试断言与模拟器消息处理分支，对比 `docs/protocol.md` 中 command 示例，发现发送端漏写 `msg_type`。
- 修改方法：在命令 JSON 中补充 `"msg_type":"command"`，并同步协议文档示例。
- 测试结果：`tests/m5_test` 18/18 PASS（含命令到达与 ACK 匹配）。

**问题2：单连接承载多设备时，断线只让最后一个设备离线**
- 涉及文件/函数：`src/network/clientsession.*`、`src/services/deviceservice.cpp` → `handleSessionClosed`
- AI 初版方案：`ClientSession` 只保存一个 `deviceId`（被最后一条消息覆盖）。
- 实际问题：模拟器用 1 个 TCP 连接上报 12 个设备，断开连接时仅最后一个设备被置离线，其余需等 15s 心跳超时；与"断开后更新离线状态"的验收不一致。
- 定位过程：审查断线处理代码路径 + 设计端到端用例 "12 设备注册 → 断开 → 全部离线"。
- 修改方法：`ClientSession` 增加 `QSet<QString> m_deviceIds` 记录该连接出现过的设备；`handleSessionClosed` 遍历集合逐一置离线并入库。
- 测试结果：`tests/e2e_test` 的 "all devices offline after disconnect" 通过；`net_test` 11/11 PASS。

（可选补充：测试工程引入仓储依赖后 `net_test`/`e2e_test` 链接报 `undefined reference`，通过在测试 `.pro` 补充 `databasemanager.cpp`、`devicerepository.cpp`、`telemetryrepository.cpp` 与 `QT += sql` 解决。）

## 4.4 本人对关键代码的理解

> 【本人补充：选择一段代码（如 `FrameParser::append` 或 `DeviceModel::upsertDevice`），说明输入输出、核心逻辑、边界条件与本人修改。】

示例（FrameParser，可参考）：
- 输入：`QByteArray` 字节流；输出：`QList<QJsonObject>` 完整帧。
- 逻辑：追加到缓冲 → 读取 4 字节大端长度 → 长度非法（0 或超 1MB）则丢弃清空 → 数据不足一帧则等待（半包）→ 取出一帧 JSON 解析，失败丢弃计数。
- 边界：半包/粘包/超长/非法 JSON 均由 `tests/framecodec_test` 覆盖。

---

# 五、课程设计总结

本项目完成了一套可运行的智慧宿舍用电监测与安全提醒系统：Qt Widgets 监控端（8 页、TCP 服务端、SQLite 五表、阈值/夜间告警、Qt Charts、分时统计、排行、导出、命令 ACK/超时、设置持久化）+ 独立 GUI 模拟器（12 虚拟设备），并通过 8 套自动化测试（100 项用例）与 Release 部署验证。主要技术难点是 TCP 字节流分帧、单连接多设备的在线/离线管理、命令与 ACK 的序号匹配及超时处理、以及数据库与界面/业务的分层解耦；通过长度头分帧、设备集合、定时器超时与信号槽分层逐一解决。AI 辅助开发效率高，但测试暴露了协议字段缺失、多设备离线处理等问题，说明必须用测试与代码审查验证 AI 产出。后续可扩展：真实 ESP32/小熊派节点接入、MQTT 传输、多线程批量入库与更高频采样的性能优化。

---

## 附：待人工完成清单

- [ ] 个人信息、日期、AI 工具名称/版本
- [ ] 图1 架构图（可用 `docs/protocol.md` 与本文 2.1 文字绘制）
- [ ] 图2–图8 界面/模拟器/日志/Git 截图
- [ ] 4.4 本人对关键代码的理解
- [ ] 将内容粘贴进统一 Word 模板并排版（6–10 页）
- [ ] 录制 3–5 分钟演示视频
