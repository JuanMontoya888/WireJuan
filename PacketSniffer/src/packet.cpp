#include "packet.h"

#include <QByteArray>
#include <QDateTime>
#include <QHostAddress>
#include <algorithm>

// Constructores
Packet::Packet(int id, IpVersion ipVersion, int sizePacket, int sizeData)
    : m_id(id),
      m_ipVersion(ipVersion),
      m_sizePacket(sizePacket),
      m_sizeData(sizeData)
{
}

// Setters -------------------------------------------------------------------------

void Packet::setId(int id)
{
    m_id = id;
}

void Packet::setIpVersion(IpVersion ipVersion)
{
    m_ipVersion = ipVersion;
}

void Packet::setSizePacket(int sizePacket)
{
    m_sizePacket = sizePacket;
}

void Packet::setSizeData(int sizeData)
{
    m_sizeData = sizeData;
}

void Packet::setTimestampMs(int64_t timestampMs)
{
    m_timestampMs = timestampMs;
}

void Packet::setRawData(const uint8_t *data, size_t dataSize)
{
    if (!data || dataSize == 0) {
        m_rawData.clear();
        return;
    }
    m_rawData.assign(data, data + dataSize);
}

void Packet::setIPv4Data(const IPv4 &ipv4Data)
{
    m_ipData = ipv4Data;
    m_ipVersion = IpVersion::IPv4;
}

void Packet::setIPv6Data(const IPv6 &ipv6Data)
{
    m_ipData = ipv6Data;
    m_ipVersion = IpVersion::IPv6;
}

// Getters -------------------------------------------------------------------------

int Packet::getId() const
{
    return m_id;
}

Packet::IpVersion Packet::getIpVersion() const
{
    return m_ipVersion;
}

int Packet::getSizePacket() const
{
    return m_sizePacket;
}

int Packet::getSizeData() const
{
    return m_sizeData;
}

int64_t Packet::getTimestampMs() const
{
    return m_timestampMs;
}

QString Packet::getTimestampString() const
{
    if (m_timestampMs <= 0) {
        return QStringLiteral("-");
    }
    return QDateTime::fromMSecsSinceEpoch(m_timestampMs).toString(QStringLiteral("HH:mm:ss.zzz"));
}

QString Packet::getSourceAddress() const
{
    if (m_ipVersion == IpVersion::IPv4) {
        return getIPv4Source();
    }
    if (m_ipVersion == IpVersion::IPv6) {
        return getIPv6Source();
    }
    return {};
}

QString Packet::getDestinationAddress() const
{
    if (m_ipVersion == IpVersion::IPv4) {
        return getIPv4Destination();
    }
    if (m_ipVersion == IpVersion::IPv6) {
        return getIPv6Destination();
    }
    return {};
}

QString Packet::getProtocolName() const
{
    if (m_ipVersion == IpVersion::IPv4) {
        return getIPv4Protocol();
    }
    if (m_ipVersion == IpVersion::IPv6) {
        return getIPv6Protocol();
    }
    return {};
}

QString Packet::getIpVersionString() const
{
    switch (m_ipVersion) {
    case IpVersion::IPv4:
        return QStringLiteral("IPv4");
    case IpVersion::IPv6:
        return QStringLiteral("IPv6");
    default:
        return QStringLiteral("Desconocido");
    }
}

const std::vector<uint8_t> &Packet::getRawData() const
{
    return m_rawData;
}

QString Packet::getRawDataHex() const
{
    if (m_rawData.empty()) {
        return {};
    }

    constexpr size_t bytesPerLine = 16;
    const size_t totalBytes = m_rawData.size();
    const size_t numLines = (totalBytes + bytesPerLine - 1) / bytesPerLine;

    QString hexString;
    hexString.reserve(static_cast<qsizetype>(totalBytes * 3 + numLines));

    for (size_t offset = 0; offset < totalBytes; offset += bytesPerLine) {
        if (offset > 0) {
            hexString.append(QLatin1Char('\n'));
        }
        const size_t chunkSize = std::min(bytesPerLine, totalBytes - offset);
        const QByteArray hexChunk = QByteArray::fromRawData(
                                        reinterpret_cast<const char *>(m_rawData.data() + offset),
                                        static_cast<qsizetype>(chunkSize))
                                        .toHex(' ')
                                        .toUpper();
        hexString.append(QString::fromLatin1(hexChunk));
    }

    return hexString;
}

QString Packet::getRawDataCSV() const
{
    if (m_rawData.empty()) {
        return {};
    }

    const QByteArray hexBytes = QByteArray::fromRawData(
                                    reinterpret_cast<const char *>(m_rawData.data()),
                                    static_cast<qsizetype>(m_rawData.size()))
                                    .toHex(' ')
                                    .toUpper();
    return QString::fromLatin1(hexBytes);
}

// Getters para IPv4 ---------------------------------------------------------------

QString Packet::getIPv4Version() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number((ipv4->ip_vhl >> 4) & 0x0F);
}

QString Packet::getIPv4HeaderLength() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number(ipv4->ip_vhl & 0x0F);
}

QString Packet::getIPv4Source() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QHostAddress(static_cast<quint32>(ipv4->ip_src)).toString();
}

QString Packet::getIPv4Destination() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QHostAddress(static_cast<quint32>(ipv4->ip_dst)).toString();
}

QString Packet::getIPv4Protocol() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }

    switch (ipv4->ip_p) {
    case 0: return QStringLiteral("Reserved");
    case 1: return QStringLiteral("ICMP");
    case 2: return QStringLiteral("IGMP");
    case 6: return QStringLiteral("TCP");
    case 17: return QStringLiteral("UDP");
    case 41: return QStringLiteral("IPv6 encapsulado");
    case 50: return QStringLiteral("ESP");
    case 51: return QStringLiteral("AH");
    case 58: return QStringLiteral("ICMPv6");
    case 89: return QStringLiteral("OSPF");
    default: return QString::number(ipv4->ip_p);
    }
}

QString Packet::getIPv4TTL() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number(ipv4->ip_ttl);
}

QString Packet::getIPv4Checksum() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number(ipv4->ip_sum, 16);
}

QString Packet::getIPv4TotalLength() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number(ipv4->ip_len);
}

QString Packet::getIPv4Identification() const
{
    const auto *ipv4 = std::get_if<IPv4>(&m_ipData);
    if (!ipv4) {
        return {};
    }
    return QString::number(ipv4->ip_id);
}

// Getters para IPv6 ---------------------------------------------------------------

QString Packet::getIPv6PayloadLength() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }
    return QString::number(ipv6->ip_len);
}

QString Packet::getIPv6Source() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }
    return QHostAddress(ipv6->ip_src.data()).toString();
}

QString Packet::getIPv6Destination() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }
    return QHostAddress(ipv6->ip_dst.data()).toString();
}

QString Packet::getIPv6Protocol() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }

    switch (ipv6->ip_nh) {
    case 0: return QStringLiteral("Reserved");
    case 1: return QStringLiteral("ICMP");
    case 2: return QStringLiteral("IGMP");
    case 6: return QStringLiteral("TCP");
    case 17: return QStringLiteral("UDP");
    case 43: return QStringLiteral("Routing Header");
    case 44: return QStringLiteral("Fragment Header");
    case 50: return QStringLiteral("ESP");
    case 51: return QStringLiteral("AH");
    case 58: return QStringLiteral("ICMPv6");
    default: return QString::number(ipv6->ip_nh);
    }
}

QString Packet::getIPv6HopLimit() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }
    return QString::number(ipv6->ip_hlim);
}

QString Packet::getIPv6Version() const
{
    const auto *ipv6 = std::get_if<IPv6>(&m_ipData);
    if (!ipv6) {
        return {};
    }
    return QString::number((ipv6->ip_vtc_flow >> 28) & 0x0F);
}

// Detalles completos --------------------------------------------------------------

QString Packet::getPacketDetails() const
{
    QString details;

    details += QStringLiteral("ID del Paquete: ") + QString::number(m_id) + QLatin1Char('\n');
    details += QStringLiteral("Tiempo: ") + getTimestampString() + QLatin1Char('\n');
    details += QStringLiteral("Tamaño del Paquete (con cabecera): ") + QString::number(m_sizePacket) + QStringLiteral(" bytes\n");
    details += QStringLiteral("Tamaño de los Datos: ") + QString::number(m_sizeData) + QStringLiteral(" bytes\n");

    if (const auto *ipv4 = std::get_if<IPv4>(&m_ipData)) {
        details += QStringLiteral("IPv4 Version: ") + getIPv4Version() + QLatin1Char('\n');
        details += QStringLiteral("Longitud del Encabezado IPv4: ") + getIPv4HeaderLength() + QLatin1Char('\n');
        details += QStringLiteral("Dirección de Origen IPv4: ") + getIPv4Source() + QLatin1Char('\n');
        details += QStringLiteral("Dirección de Destino IPv4: ") + getIPv4Destination() + QLatin1Char('\n');
        details += QStringLiteral("Protocolo IPv4: ") + getIPv4Protocol() + QLatin1Char('\n');
        details += QStringLiteral("TTL IPv4: ") + getIPv4TTL() + QLatin1Char('\n');
        details += QStringLiteral("Checksum IPv4: ") + getIPv4Checksum() + QLatin1Char('\n');
        details += QStringLiteral("Longitud Total IPv4: ") + getIPv4TotalLength() + QLatin1Char('\n');
        details += QStringLiteral("Identificación IPv4: ") + getIPv4Identification() + QLatin1Char('\n');
        details += QStringLiteral("Flags IPv4: ") + QString::number(ipv4->ip_off >> 13) + QLatin1Char('\n');
        details += QStringLiteral("Fragment Offset IPv4: ") + QString::number(ipv4->ip_off & 0x1FFF) + QLatin1Char('\n');
    } else if (const auto *ipv6 = std::get_if<IPv6>(&m_ipData)) {
        details += QStringLiteral("IPv6 Version: ") + getIPv6Version() + QLatin1Char('\n');
        details += QStringLiteral("Longitud de Payload IPv6: ") + getIPv6PayloadLength() + QLatin1Char('\n');
        details += QStringLiteral("Dirección de Origen IPv6: ") + getIPv6Source() + QLatin1Char('\n');
        details += QStringLiteral("Dirección de Destino IPv6: ") + getIPv6Destination() + QLatin1Char('\n');
        details += QStringLiteral("Protocolo IPv6: ") + getIPv6Protocol() + QLatin1Char('\n');
        details += QStringLiteral("Hop Limit IPv6: ") + getIPv6HopLimit() + QLatin1Char('\n');
        details += QStringLiteral("Flow Label IPv6: ") + QString::number(ipv6->ip_vtc_flow & 0xFFFFF) + QLatin1Char('\n');
        details += QStringLiteral("Traffic Class IPv6: ") + QString::number((ipv6->ip_vtc_flow >> 20) & 0xFF) + QLatin1Char('\n');
    }

    return details;
}
