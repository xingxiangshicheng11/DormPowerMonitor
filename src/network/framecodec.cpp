#include "framecodec.h"

#include "common/protocol.h"

#include <QJsonDocument>
#include <QJsonParseError>
#include <QtEndian>

QByteArray FrameCodec::encode(const QJsonObject &message)
{
    const QByteArray body =
        QJsonDocument(message).toJson(QJsonDocument::Compact);

    QByteArray frame;
    frame.resize(static_cast<int>(Protocol::kLengthHeaderSize));
    qToBigEndian<quint32>(static_cast<quint32>(body.size()),
                          reinterpret_cast<uchar *>(frame.data()));
    frame.append(body);
    return frame;
}

FrameParser::FrameParser(quint32 maxFrameSize)
    : m_maxFrameSize(maxFrameSize > 0 ? maxFrameSize : Protocol::kMaxFrameSize)
{
}

QList<QJsonObject> FrameParser::append(const QByteArray &data)
{
    QList<QJsonObject> frames;
    if (!data.isEmpty())
        m_buffer.append(data);

    while (m_buffer.size() >= static_cast<int>(Protocol::kLengthHeaderSize)) {
        const quint32 length = qFromBigEndian<quint32>(
            reinterpret_cast<const uchar *>(m_buffer.constData()));

        // 长度为 0 或超过上限：视为非法帧，清空缓冲避免内存膨胀
        if (length == 0 || length > m_maxFrameSize) {
            ++m_droppedFrames;
            m_buffer.clear();
            break;
        }

        const quint32 total = Protocol::kLengthHeaderSize + length;
        if (static_cast<quint32>(m_buffer.size()) < total)
            break; // 半包：等待更多数据

        const QByteArray body =
            m_buffer.mid(static_cast<int>(Protocol::kLengthHeaderSize),
                         static_cast<int>(length));
        m_buffer.remove(0, static_cast<int>(total));

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(body, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) {
            ++m_droppedFrames;
            continue; // 丢弃该帧，继续解析后续帧
        }
        frames.append(doc.object());
    }

    return frames;
}

void FrameParser::reset()
{
    m_buffer.clear();
    m_droppedFrames = 0;
}
