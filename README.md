# 智慧宿舍用电监测与安全提醒系统（DormPowerMonitor）

《Qt 应用程序开发》课程设计 · 2026 秋季 · 题库 #8（方向一：智能家居与环境物联网）

> 安全说明：本课程设计仅使用低压/模拟数据与软件模拟器，不接触市电。

## 1. 项目简介

系统对宿舍楼 12 个房间的用电参数进行集中监测、阈值告警、异常确认、历史查询与数据导出，并支持向设备下发控制命令（含 ACK 与超时处理）。

由两个独立程序组成，通过 TCP + JSON 通信：

- **DormPowerMonitor**：Qt Widgets 监控端（TCP 服务端 + SQLite + Qt Charts）。
- **DormSimulator**：独立 GUI 设备模拟器（12 个虚拟房间节点，周期上报/心跳/命令应答/自动重连）。

## 2. 功能清单

- 主界面：顶部标题栏 + 左侧导航 + 8 个功能页 + 底部状态栏。
- 设备接入与在线管理：TCP 监听 9000、多连接、注册、心跳（5s）、15s 超时离线、断线离线。
- 实时监测：设备列表（`QAbstractTableModel` + `QSortFilterProxyModel` 搜索/在线过滤）。
- 用电参数：电压、电流、功率、电量实时刷新。
- 阈值告警：功率 > 1000W、电流 > 5A 触发；30s 冷却去重；确认/备注/关闭。
- 历史查询：按房间与时间范围查询 SQLite 中的遥测数据。
- 用电趋势：Qt Charts 绘制电压/电流/功率/电量曲线（按设备与时间窗）。
- 房间用电排行：平均功率 Top 5。
- 分时统计：峰/平/谷用电统计（采样数、平均/最大功率、估算电量）。
- 夜间异常规则：夜间功率突增、夜间持续高功率告警。
- 通信日志：关键字过滤、清空。
- 系统设置持久化：端口/离线超时/告警阈值写入 `config.ini` 并即时生效。
- 数据导出：CSV / JSON。
- 命令下发：`get_status / set_limit / reset`，唯一 seq，ACK 匹配，5s 超时标记。
- 数据持久化：SQLite 五表（devices/telemetry/alarms/commands/logs），启动恢复历史。
- 模拟器：12 个虚拟设备、周期可配（500–10000ms）、心跳、命令应答、在线离线切换、自动重连、运行日志。

## 3. 开发环境

| 项 | 配置 |
|---|---|
| Qt | 5.12.11（MinGW 7.3.0 64-bit） |
| IDE | Qt Creator 4.15.0 |
| 编译器 | MinGW 7.3.0 64-bit |
| 构建 | qmake（`.pro`） |
| 依赖模块 | Widgets、Network、Sql、Charts（Qt 自带，无第三方库） |

Qt 安装路径参考：`E:\Qt\Qt5.12.11\5.12.11\mingw73_64`

## 4. 构建与运行

### 方式一：Qt Creator（推荐）

1. 打开 `DormPowerMonitor.pro`，选择 `Desktop Qt 5.12.11 MinGW 64-bit`，构建运行监控端；
2. 单独打开 `simulator/DormSimulator.pro`，构建运行模拟器；
3. 监控端启动后自动监听 9000；模拟器点击"连接"即可看到 12 个设备实时数据。

### 方式二：命令行

```bat
set PATH=E:\Qt\Qt5.12.11\5.12.11\mingw73_64\bin;E:\Qt\Qt5.12.11\Tools\mingw730_64\bin;%PATH%

:: 监控端
qmake DormPowerMonitor.pro
mingw32-make -j4

:: 模拟器
cd simulator
qmake DormSimulator.pro
mingw32-make -j4
```

### 方式三：Release 部署目录（免安装 Qt）

工程根目录的 `dist/` 下为已用 `windeployqt` 部署好的可独立运行版本（本地产物，未纳入 Git）：

- `dist/DormPowerMonitor/DormPowerMonitor.exe`
- `dist/DormSimulator/DormSimulator.exe`

已在移除 Qt PATH 的环境下验证可启动。

## 5. 测试

| 套件 | 目录 | 结果 |
|---|---|---|
| 分帧 | `tests/framecodec_test` | 5/5 PASS |
| 网络 | `tests/net_test` | 11/11 PASS |
| 端到端 | `tests/e2e_test` | 6/6 PASS |
| 数据库/告警 | `tests/db_test` | 22/22 PASS |
| M5（导出/排行/命令） | `tests/m5_test` | 18/18 PASS |
| 分时统计 | `tests/stats_test` | 17/17 PASS |
| 配置持久化 | `tests/config_test` | 13/13 PASS |
| 夜间规则 | `tests/night_rule_test` | 8/8 PASS |

合计 **100 项自动化测试全部 PASS**。在 Qt Creator 中分别打开各 `tests/*/*.pro` 构建运行即可。详见 `docs/test-report.md`。

## 6. 数据存储

- SQLite 文件：`QStandardPaths::AppDataLocation/dormpower.db`（Windows 典型路径 `C:\Users\<用户>\AppData\Roaming\DormCourse\DormPowerMonitor\dormpower.db`）。
- 首次启动自动建表；删除该文件即可重置数据。
- 配置文件：`QStandardPaths::AppDataLocation/config.ini`（端口、离线超时、功率/电流阈值；非法值回退默认）。
- 详细表结构见 `docs/database.md`。

## 7. 目录结构

```
DormPowerMonitor/
├─ DormPowerMonitor.pro      # 监控端工程
├─ main.cpp
├─ src/
│  ├─ ui/                    # 主窗口
│  │  └─ pages/              # 8 个功能页（基类 PageBase）
│  ├─ network/               # framecodec / clientsession / tcpserver
│  ├─ models/                # DeviceModel / DeviceFilterProxyModel
│  ├─ services/              # DeviceService / AlarmService / CommandService
│  ├─ database/              # DatabaseManager 与 5 个 Repository
│  ├─ export/                # ExportService（CSV/JSON）
│  ├─ charts/                # 预留（趋势图在 pages/trendpage）
│  └─ common/                # protocol.h / appconfig.h
├─ ui/mainwindow.ui
├─ resources/
├─ simulator/                # 独立模拟器子工程（VirtualDevice/TcpClient/SimulatorWindow）
├─ tests/                    # 8 个自动化测试工程
├─ docs/                     # 实施计划、甘特图、协议、数据库、测试报告、演示脚本、开发日志
├─ dist/                     # Release 部署产物（本地，未入库）
├─ AGENTS.md                 # 项目开发指导书
├─ README.md
└─ .gitignore / .gitattributes
```

## 8. 文档

- 通信协议：`docs/protocol.md`
- 数据库设计：`docs/database.md`
- 测试报告：`docs/test-report.md`
- 演示脚本与截图清单：`docs/demo-script.md`
- 开发日志：`docs/development-log.md`
- 项目实施计划：`docs/项目实施计划.md`
- 开发计划甘特图：`docs/开发计划甘特图.xlsx`

## 9. 提交前待人工完成

- [ ] 在 Qt Creator 中运行并目视确认界面/曲线/命令/告警/导出流程
- [ ] 截取 3–5 张核心界面截图（见 `docs/demo-script.md` 清单）
- [ ] 按统一模板撰写课程设计报告（补充截图、Git 记录、AI 使用记录）
- [ ] 录制 3–5 分钟演示视频
- [ ] 按 `学号-姓名-项目名称-...` 命名并打包提交材料
