#ifndef FRAMECODEC_H
#define FRAMECODEC_H

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QtGlobal>

// 将 JSON 消息编码为 "4 字节大端长度头 + JSON 体" 的帧
class FrameCodec
{
public:
    static QByteArray encode(const QJsonObject &message);
};

// 处理 TCP 字节流：缓存不完整数据，按长度头拆出完整 JSON 帧，
// 解决粘包（多帧粘在一起）与半包（一帧分多次到达）问题。
class FrameParser
{
public:
    explicit FrameParser(quint32 maxFrameSize = 1024 * 1024);

    // 追加收到的字节，返回本次能解析出的所有完整帧
    QList<QJsonObject> append(const QByteArray &data);

    quint32 droppedFrames() const { return m_droppedFrames; }
    int bufferedBytes() const { return m_buffer.size(); }
    void reset();

private:
    QByteArray m_buffer;
    quint32 m_maxFrameSize;
    quint32 m_droppedFrames = 0;
};

#endif // FRAMECODEC_H
