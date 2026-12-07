#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QtGlobal>

// 监控端与模拟器之间统一使用的协议常量与字段名。
// 具体协议文档见 docs/protocol.md（后续补充）。
namespace Protocol {

// ---- 网络与运行参数 ----
constexpr quint16 kDefaultPort = 9000;
constexpr const char *kDefaultHost = "127.0.0.1";

constexpr int kDefaultTelemetryIntervalMs = 2000; // 遥测上报周期
constexpr int kHeartbeatIntervalMs = 5000;        // 心跳周期
constexpr int kOfflineTimeoutMs = 15000;          // 离线判定超时

// ---- 分帧参数：4 字节大端长度头 + JSON 体 ----
constexpr quint32 kLengthHeaderSize = 4;
constexpr quint32 kMaxFrameSize = 1024 * 1024;    // 单帧上限 1 MB

// ---- 消息类型 ----
namespace MsgType {
constexpr const char *Register = "register";
constexpr const char *Telemetry = "telemetry";
constexpr const char *Heartbeat = "heartbeat";
constexpr const char *Command = "command";
constexpr const char *Ack = "ack";
constexpr const char *Status = "status";
constexpr const char *Event = "event";
} // namespace MsgType

// ---- 消息字段名 ----
namespace Field {
constexpr const char *DeviceId = "device_id";
constexpr const char *Room = "room";
constexpr const char *Type = "type";
constexpr const char *MsgType = "msg_type";
constexpr const char *Timestamp = "timestamp";
constexpr const char *Seq = "seq";
constexpr const char *Payload = "payload";
constexpr const char *Voltage = "voltage";
constexpr const char *Current = "current";
constexpr const char *Power = "power";
constexpr const char *Energy = "energy";
constexpr const char *Status = "status";
constexpr const char *Command = "command";
constexpr const char *Params = "params";
constexpr const char *Result = "result";
constexpr const char *Error = "error";
} // namespace Field

} // namespace Protocol

#endif // PROTOCOL_H
