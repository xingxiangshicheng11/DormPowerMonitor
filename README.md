# 智慧宿舍用电监测与安全提醒系统（DormPowerMonitor）

《Qt 应用程序开发》课程设计 · 2026 秋季 · 题库 #8（方向一：智能家居与环境物联网）

## 1. 项目简介

对宿舍楼各房间用电参数进行集中监测、阈值告警、异常确认与数据导出，并提供可选远程处置命令。
系统由 **Qt Widgets 监控端** 与 **独立 GUI 设备模拟器** 组成，通过 TCP + JSON 通信。

> 安全说明：本课程设计仅使用低压/模拟数据，不接触市电。

## 2. 开发环境

| 项 | 配置 |
|---|---|
| Qt | 5.12.11（MinGW 7.3.0 64-bit） |
| IDE | Qt Creator 4.15.0 |
| 编译器 | MinGW 7.3.0 64-bit |
| 构建 | qmake（`.pro`） |
| 依赖模块 | Widgets、Network、Sql、Charts（Qt 自带，无第三方库） |

Qt 安装路径参考：`E:\Qt\Qt5.12.11\5.12.11\mingw73_64`

## 3. 构建与运行

### 方式一：Qt Creator（推荐）

1. 打开 `DormPowerMonitor.pro`，选择 `Desktop Qt 5.12.11 MinGW 64-bit` 套件；
2. 点击「构建 → 运行」，应弹出主窗口；
3. 模拟器：单独打开 `simulator/DormSimulator.pro`，同样构建运行。

### 方式二：命令行

```bat
:: 将 Qt 与 MinGW 加入 PATH
set PATH=E:\Qt\Qt5.12.11\5.12.11\mingw73_64\bin;E:\Qt\Qt5.12.11\Tools\mingw730_64\bin;%PATH%

mkdir build && cd build
qmake ..\DormPowerMonitor.pro
mingw32-make -j4
```

## 4. 目录结构

```
DormPowerMonitor/
├─ DormPowerMonitor.pro      # 主工程
├─ main.cpp                  # 入口
├─ src/
│  ├─ ui/                    # 主窗口及各页面
│  ├─ network/               # 通信：分帧、TCP、会话、心跳（待实现）
│  ├─ models/                # Model/View 数据模型（待实现）
│  ├─ services/              # 业务：设备/告警/命令/统计（待实现）
│  ├─ database/              # SQLite 持久化（待实现）
│  ├─ charts/                # Qt Charts 趋势图（待实现）
│  ├─ export/                # CSV/JSON 导出（待实现）
│  └─ common/                # 公共类型、配置、日志（待实现）
├─ ui/                       # .ui 界面文件
├─ resources/                # 资源文件
├─ simulator/                # 独立 GUI 模拟器子工程
└─ docs/                     # 项目实施计划、甘特图
```

## 5. 当前状态

- [x] 工程骨架：可编译、可运行、主窗口与模拟器窗口可弹出
- [x] 主界面：顶部标题栏 + 左侧导航 + 8 页切换 + 底部状态栏
- [x] 设备数据模型：`QAbstractTableModel` + 搜索/在线过滤（ProxyModel）
- [x] 通信层：TCP + 4 字节大端长度头分帧 + JSON
- [x] 独立模拟器：12 个虚拟房间、周期上报/心跳/应答/在线离线切换/自动重连
- [x] 监控端联动：设备实时刷新、在线/离线、总览统计、通信日志、自动监听 9000
- [x] 自测：分帧 / 网络 / 端到端 / 数据库 / M5（导出/排行/命令）
- [x] SQLite 持久化：5 表（devices/telemetry/alarms/commands/logs）+ 启动恢复
- [x] 阈值告警：功率/电流超限触发、入库、确认/备注/关闭
- [x] 历史查询页接入数据库
- [x] Qt Charts 用电趋势（电压/电流/功率/电量，设备/时间窗）
- [x] 房间用电排行（平均功率 Top 5）
- [x] CSV/JSON 数据导出
- [x] 命令下发（get_status / set_limit / reset）+ ACK 匹配 + 超时处理
- [ ] Release 打包、报告与演示视频

## 6. 文档

- 项目实施计划：`docs/项目实施计划.md`
- 开发计划甘特图：`docs/开发计划甘特图.xlsx`
- 通信协议说明：`docs/protocol.md`
- 开发日志：`docs/development-log.md`
