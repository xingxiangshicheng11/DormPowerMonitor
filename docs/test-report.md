# 测试报告

状态说明：区分"已实现 / 已编译 / 已运行 / 已测试 / 已验收"。本报告中的自动化测试均可在 `tests/` 下独立构建运行。

## 1. 自动化测试套件

| 套件 | 目录 | 覆盖内容 | 结果 |
|---|---|---|---|
| 分帧自测 | `tests/framecodec_test` | 完整帧/半包/粘包/超长/非法 JSON | 5/5 PASS |
| 网络自测 | `tests/net_test` | 监听/连接/注册/遥测/心跳/非法帧/断开离线 | 11/11 PASS |
| 端到端自测 | `tests/e2e_test` | 模拟器 12 设备注册/在线/遥测/断开全离线 | 6/6 PASS |
| 数据库/告警自测 | `tests/db_test` | 建表、设备/遥测读写、按房间查询、告警触发/冷却/确认/备注/关闭、命令/日志、重开库持久化 | 22/22 PASS |
| M5 自测 | `tests/m5_test` | CSV/JSON 导出内容、房间排行、命令到达、ACK 匹配入库、超时入库 | 18/18 PASS |
| 分时统计自测 | `tests/stats_test` | 峰/平/谷时段边界、采样数/平均/最大功率/估算电量、空范围 | 17/17 PASS |
| 配置自测 | `tests/config_test` | 默认值、保存/重读、非法值回退 | 13/13 PASS |
| 夜间规则自测 | `tests/night_rule_test` | 夜间突增、夜间持续高功率、白天不触发、低功率重置 | 8/8 PASS |

合计 **100 项自动化测试全部 PASS**。

### 运行方法

在 Qt Creator 中分别打开各 `tests/*/*.pro` 构建运行；或命令行（示例）：

```bat
cd tests\framecodec_test
qmake framecodec_test.pro
mingw32-make -j4
release\framecodec_test.exe
```

> 命令行在中文路径下可能遇到 qmake 参数编码问题，可复制到纯英文路径或使用 Qt Creator。

## 2. 验收测试项（AGENTS.md T01–T16）

| 编号 | 测试项目 | 方法/证据 | 结果 | 状态 |
|---|---|---|---|---|
| T01 | 启动监控端 | Release 部署目录在无 Qt PATH 下启动，3s 存活 | PASS | 已测试 |
| T02 | 启动模拟器 | 同上 | PASS | 已测试 |
| T03 | TCP 连接 | `net_test` / `e2e_test`：连接成功 | PASS | 已测试 |
| T04 | 设备注册 | `net_test` / `e2e_test`：注册后设备进入模型 | PASS | 已测试 |
| T05 | 数据上报 | `e2e_test`：12 设备遥测写入模型；`net_test`：数值校验 | PASS | 已测试 |
| T06 | 心跳检测 | `net_test`：心跳保持在线 | PASS | 已测试 |
| T07 | 断线检测 | `net_test` / `e2e_test`：断开后离线（含多设备同连接） | PASS | 已测试 |
| T08 | 阈值告警 | `db_test`：功率>1000W 触发告警并入库，冷却去重；`night_rule_test`：夜间突增/持续高功率规则 | PASS | 已测试 |
| T09 | 告警确认 | `db_test`：确认、备注、关闭与未确认计数 | PASS | 已测试 |
| T10 | 数据持久化 | `db_test`：关闭并重开数据库后设备/遥测/告警仍在 | PASS | 已测试 |
| T11 | 历史查询 | `db_test`：按房间查询、按时间/排行 SQL 校验；GUI 页面已接入 | PASS（数据层） | 已测试（界面待人工点验） |
| T12 | 趋势图 | 趋势页已用 Qt Charts 绑定数据库查询结果并构建通过 | 曲线显示需人工目视 | 已编译/已运行，目视待确认 |
| T13 | 数据导出 | `m5_test`：CSV 内容/行数、JSON 结构校验 | PASS | 已测试 |
| T14 | 命令下发 | `m5_test`：模拟器侧收到 `command`（含 msg_type） | PASS | 已测试 |
| T15 | ACK 应答 | `m5_test`：ACK 匹配并入库为 ack；超时入库为 timeout | PASS | 已测试 |
| T16 | 非法报文 | `framecodec_test`/`net_test`：非法 JSON、超长帧丢弃，不崩溃 | PASS | 已测试 |

### 补充测试项（P1 / P2 增强）

| 编号 | 测试项目 | 方法/证据 | 结果 | 状态 |
|---|---|---|---|---|
| S01 | 分时统计 | `stats_test`：10 项时段边界 + 峰/平/谷聚合 + 空范围 | PASS | 已测试 |
| S02 | 设置持久化 | `config_test`：默认/保存/重读/非法值回退 | PASS | 已测试 |
| S03 | 夜间异常规则 | `night_rule_test`：突增/持续高功率/白天不触发/低功率重置 | PASS | 已测试 |

## 3. 已修复缺陷记录

- **命令消息缺少 `msg_type` 字段**：`CommandService::sendCommand` 构造的控制消息最初漏写 `msg_type:"command"`，导致模拟器不识别、无法 ACK；由 `tests/m5_test` 的 "simulator received command" 用例发现并修复，复测通过。可作为报告 AI/调试问题分析素材之一。

## 4. 尚需人工完成的验收项

- 在真实界面中依次点击：设备管理、设备详情下发命令、告警确认/备注/关闭、历史查询与导出、趋势曲线目视确认。
- 补充功能点验：趋势页分时统计表格、系统设置保存/重启后回读、通信日志关键字过滤、夜间规则（可将系统时间调至夜间或说明规则）。
- 按提交要求准备 3–5 张核心界面截图（见 `docs/demo-script.md` 清单）。
- 录制 3–5 分钟演示视频。
