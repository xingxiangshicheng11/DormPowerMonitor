#include "network/framecodec.h"
#include "common/protocol.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QtEndian>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *name)
{
    if (condition) {
        std::printf("PASS  %s\n", name);
    } else {
        std::printf("FAIL  %s\n", name);
        ++g_failures;
    }
}

QByteArray makeRawFrame(const QByteArray &body)
{
    QByteArray frame;
    frame.resize(static_cast<int>(Protocol::kLengthHeaderSize));
    qToBigEndian<quint32>(static_cast<quint32>(body.size()),
                          reinterpret_cast<uchar *>(frame.data()));
    frame.append(body);
    return frame;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QJsonObject message;
    message[QString::fromLatin1(Protocol::Field::DeviceId)] = QStringLiteral("A101");
    message[QString::fromLatin1(Protocol::Field::MsgType)] =
        QString::fromLatin1(Protocol::MsgType::Telemetry);
    message[QString::fromLatin1(Protocol::Field::Seq)] = 1;

    const QByteArray frame = FrameCodec::encode(message);

    // 1. 完整帧
    {
        FrameParser parser;
        const QList<QJsonObject> frames = parser.append(frame);
        check(frames.size() == 1
                  && frames.first().value(QString::fromLatin1(Protocol::Field::DeviceId))
                         .toString()
                         == QStringLiteral("A101"),
              "single frame");
    }

    // 2. 半包（拆两次喂入）
    {
        FrameParser parser;
        const QList<QJsonObject> first = parser.append(frame.left(3));
        const QList<QJsonObject> second = parser.append(frame.mid(3));
        check(first.isEmpty() && second.size() == 1, "split packet (half packet)");
    }

    // 3. 粘包（两帧粘一起）
    {
        FrameParser parser;
        const QList<QJsonObject> frames = parser.append(frame + frame);
        check(frames.size() == 2, "sticky packets");
    }

    // 4. 超长帧拒绝
    {
        QByteArray oversized;
        oversized.resize(static_cast<int>(Protocol::kLengthHeaderSize));
        qToBigEndian<quint32>(Protocol::kMaxFrameSize + 10,
                              reinterpret_cast<uchar *>(oversized.data()));
        oversized.append("xxxx");

        FrameParser parser;
        const QList<QJsonObject> frames = parser.append(oversized);
        check(frames.isEmpty() && parser.droppedFrames() >= 1, "oversized frame rejected");
    }

    // 5. 非法 JSON 丢弃
    {
        const QByteArray badFrame = makeRawFrame(QByteArray("not json"));
        FrameParser parser;
        const QList<QJsonObject> frames = parser.append(badFrame);
        check(frames.isEmpty() && parser.droppedFrames() >= 1, "invalid json dropped");
    }

    if (g_failures == 0)
        std::printf("ALL FRAME TESTS PASSED\n");
    else
        std::printf("%d TEST(S) FAILED\n", g_failures);

    return g_failures == 0 ? 0 : 1;
}
