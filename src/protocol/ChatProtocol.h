#ifndef CHAT_PROTOCOL_H
#define CHAT_PROTOCOL_H

#include <cstdint>
#include <QString>
#include <QByteArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>
#include <QtEndian>
#include <vector>

namespace Chat {

constexpr uint16_t MAGIC_HEADER = 0x5A5A;
constexpr uint32_t MAX_BODY_LEN = 65536;

enum class MsgType : uint16_t {
    UNKNOWN     = 0,
    LOGIN_REQ   = 1,
    LOGIN_RESP  = 2,
    CHAT        = 3,
    USER_LIST   = 4,
    USER_JOIN   = 5,
    USER_LEAVE  = 6,
    HEARTBEAT   = 7,
    QUIT        = 8
};

#pragma pack(push, 1)
struct MsgHeader {
    uint16_t magic;      // 0x5A5A
    uint16_t msg_type;   // 网络字节序
    uint32_t body_len;   // 网络字节序
    uint64_t timestamp;  // 网络字节序
};
#pragma pack(pop)

constexpr size_t HEADER_SIZE = sizeof(MsgHeader);

struct ParsedPacket {
    MsgType type;
    uint64_t timestamp;
    QJsonObject body;
};

class ProtocolHelper {
public:
    static QByteArray packMessage(MsgType type, const QJsonObject &body) {
        QJsonDocument doc(body);
        QByteArray payload = doc.toJson(QJsonDocument::Compact);

        MsgHeader header;
        header.magic = qToBigEndian<uint16_t>(MAGIC_HEADER);
        header.msg_type = qToBigEndian<uint16_t>(static_cast<uint16_t>(type));
        header.body_len = qToBigEndian<uint32_t>(static_cast<uint32_t>(payload.size()));
        header.timestamp = qToBigEndian<uint64_t>(static_cast<uint64_t>(QDateTime::currentMSecsSinceEpoch()));

        QByteArray packet;
        packet.append(reinterpret_cast<const char*>(&header), HEADER_SIZE);
        packet.append(payload);
        return packet;
    }

    // 从接收缓冲区切出所有完整数据帧
    static std::vector<ParsedPacket> unpackMessages(QByteArray &buffer) {
        std::vector<ParsedPacket> packets;

        while (static_cast<size_t>(buffer.size()) >= HEADER_SIZE) {
            const MsgHeader *rawHeader = reinterpret_cast<const MsgHeader*>(buffer.constData());
            uint16_t magic = qFromBigEndian<uint16_t>(rawHeader->magic);

            // 魔数校验：若不匹配，逐字节滑动对齐
            if (magic != MAGIC_HEADER) {
                buffer.remove(0, 1);
                continue;
            }

            uint32_t bodyLen = qFromBigEndian<uint32_t>(rawHeader->body_len);
            if (bodyLen > MAX_BODY_LEN) {
                // 异常超长包，丢弃当前帧头重新寻找魔数
                buffer.remove(0, HEADER_SIZE);
                continue;
            }

            // 检查半包：缓冲区不足一个完整帧
            if (static_cast<size_t>(buffer.size()) < HEADER_SIZE + bodyLen) {
                break;
            }

            // 提取完整帧
            uint16_t rawType = qFromBigEndian<uint16_t>(rawHeader->msg_type);
            uint64_t timestamp = qFromBigEndian<uint64_t>(rawHeader->timestamp);

            QByteArray payload = buffer.mid(HEADER_SIZE, bodyLen);
            buffer.remove(0, HEADER_SIZE + bodyLen);

            QJsonDocument doc = QJsonDocument::fromJson(payload);
            ParsedPacket packet;
            packet.type = static_cast<MsgType>(rawType);
            packet.timestamp = timestamp;
            if (doc.isObject()) {
                packet.body = doc.object();
            }

            packets.push_back(packet);
        }

        return packets;
    }
};

} // namespace Chat

#endif // CHAT_PROTOCOL_H
