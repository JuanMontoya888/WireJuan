#include "packet_capture_worker.h"

#include <QDebug>
#include <QTimer>
#include <cstring>

namespace {
uint16_t readU16BE(const uint8_t *p)
{
    uint16_t value = 0;
    std::memcpy(&value, p, sizeof(value));
    return ntohs(value);
}

uint32_t readU32BE(const uint8_t *p)
{
    uint32_t value = 0;
    std::memcpy(&value, p, sizeof(value));
    return ntohl(value);
}
} // namespace

PacketCaptureWorker::PacketCaptureWorker(QObject *parent)
    : QObject(parent)
{
}

PacketCaptureWorker::~PacketCaptureWorker()
{
    closeCaptureHandle();
    freeDevices();
}

void PacketCaptureWorker::requestStop()
{
    m_capturing.store(false);
}

void PacketCaptureWorker::freeDevices()
{
    if (m_allDevices != nullptr) {
        pcap_freealldevs(m_allDevices);
        m_allDevices = nullptr;
    }
}

void PacketCaptureWorker::closeCaptureHandle()
{
    m_capturing.store(false);
    if (m_pollTimer != nullptr) {
        m_pollTimer->stop();
    }
    if (m_captureHandle != nullptr) {
        pcap_close(m_captureHandle);
        m_captureHandle = nullptr;
    }
}

void PacketCaptureWorker::discoverDevices()
{
    freeDevices();

    char errbuf[PCAP_ERRBUF_SIZE] = {};
    if (pcap_findalldevs(&m_allDevices, errbuf) == -1) {
        emit errorOccurred(
            QStringLiteral("Error al listar dispositivos: %1").arg(QString::fromLocal8Bit(errbuf)));
        return;
    }

    QStringList devices;
    for (pcap_if_t *dev = m_allDevices; dev != nullptr; dev = dev->next) {
        const QString label = dev->description
                                  ? QString::fromLocal8Bit(dev->description)
                                  : QString::fromLocal8Bit(dev->name);
        devices.append(label);
    }

    emit devicesDiscovered(devices);
}

void PacketCaptureWorker::startCapture(int deviceIndex)
{
    closeCaptureHandle();

    if (deviceIndex < 0 || m_allDevices == nullptr) {
        emit errorOccurred(QStringLiteral("Índice de dispositivo de red inválido."));
        return;
    }

    pcap_if_t *target = m_allDevices;
    for (int i = 0; i < deviceIndex && target != nullptr; ++i) {
        target = target->next;
    }

    if (target == nullptr) {
        emit errorOccurred(QStringLiteral("Índice de dispositivo de red inválido."));
        return;
    }

    char errbuf[PCAP_ERRBUF_SIZE] = {};
    // Timeout de 50 ms para ceder el control al event loop sin busy-wait
    m_captureHandle = pcap_open_live(target->name, BUFSIZ, 1, 50, errbuf);
    if (m_captureHandle == nullptr) {
        emit errorOccurred(
            QStringLiteral("No se pudo abrir el dispositivo: %1").arg(QString::fromLocal8Bit(errbuf)));
        return;
    }

    switch (pcap_datalink(m_captureHandle)) {
    case DLT_NULL:
        m_linkHdrLength = 4;
        break;
    case DLT_EN10MB:
        m_linkHdrLength = 14;
        break;
    default:
        m_linkHdrLength = 0;
        break;
    }

    if (m_pollTimer == nullptr) {
        m_pollTimer = new QTimer(this);
        m_pollTimer->setInterval(0);
        connect(m_pollTimer, &QTimer::timeout, this, &PacketCaptureWorker::pollPackets);
    }

    const QString deviceLabel = target->description
                                    ? QString::fromLocal8Bit(target->description)
                                    : QString::fromLocal8Bit(target->name);

    m_capturing.store(true);
    m_pollTimer->start();
    emit captureStateChanged(true, deviceLabel);
}

void PacketCaptureWorker::stopCapture()
{
    const bool wasCapturing = m_capturing.load() || m_captureHandle != nullptr;
    closeCaptureHandle();
    if (wasCapturing) {
        emit captureStateChanged(false, QString());
    }
}

void PacketCaptureWorker::pollPackets()
{
    if (!m_capturing.load() || m_captureHandle == nullptr) {
        if (m_pollTimer != nullptr) {
            m_pollTimer->stop();
        }
        return;
    }

    constexpr int kMaxPacketsPerTick = 64;
    struct pcap_pkthdr *header = nullptr;
    const u_char *pktData = nullptr;

    for (int count = 0; count < kMaxPacketsPerTick && m_capturing.load(); ++count) {
        const int result = pcap_next_ex(m_captureHandle, &header, &pktData);
        if (result == 1) {
            processPacket(header, pktData);
        } else if (result == 0) {
            // Timeout de lectura: volver al event loop
            break;
        } else if (result == -1) {
            const QString errMsg = QString::fromLocal8Bit(pcap_geterr(m_captureHandle));
            stopCapture();
            emit errorOccurred(QStringLiteral("Error durante la captura: %1").arg(errMsg));
            break;
        } else if (result == -2) {
            // Fin de lectura / breakloop
            stopCapture();
            break;
        }
    }
}

void PacketCaptureWorker::processPacket(const struct pcap_pkthdr *pkthdr, const u_char *packetData)
{
    if (!pkthdr || !packetData || m_linkHdrLength < 0) {
        return;
    }

    if (pkthdr->caplen < static_cast<bpf_u_int32>(m_linkHdrLength + 1)) {
        return;
    }

    const uint8_t *ipPtr = packetData + m_linkHdrLength;
    const int capturedDataSize = static_cast<int>(pkthdr->caplen) - m_linkHdrLength;
    const uint8_t ipVersion = (*ipPtr) >> 4;

    Packet::IpVersion version = Packet::IpVersion::Unknown;
    if (ipVersion == 4) {
        if (capturedDataSize < 20) {
            return;
        }
        version = Packet::IpVersion::IPv4;
    } else if (ipVersion == 6) {
        if (capturedDataSize < 40) {
            return;
        }
        version = Packet::IpVersion::IPv6;
    } else {
        return;
    }

    Packet packet(++m_packetCounter, version, static_cast<int>(pkthdr->len), capturedDataSize);
    const int64_t timestampMs = static_cast<int64_t>(pkthdr->ts.tv_sec) * 1000
                                + static_cast<int64_t>(pkthdr->ts.tv_usec) / 1000;
    packet.setTimestampMs(timestampMs);
    packet.setRawData(ipPtr, static_cast<size_t>(capturedDataSize));

    if (version == Packet::IpVersion::IPv4) {
        Packet::IPv4 ipv4Data;
        ipv4Data.ip_vhl = ipPtr[0];
        ipv4Data.ip_tos = ipPtr[1];
        ipv4Data.ip_len = readU16BE(ipPtr + 2);
        ipv4Data.ip_id = readU16BE(ipPtr + 4);
        ipv4Data.ip_off = readU16BE(ipPtr + 6);
        ipv4Data.ip_ttl = ipPtr[8];
        ipv4Data.ip_p = ipPtr[9];
        ipv4Data.ip_sum = readU16BE(ipPtr + 10);
        ipv4Data.ip_src = readU32BE(ipPtr + 12);
        ipv4Data.ip_dst = readU32BE(ipPtr + 16);
        packet.setIPv4Data(ipv4Data);
    } else if (version == Packet::IpVersion::IPv6) {
        Packet::IPv6 ipv6Data;
        ipv6Data.ip_vtc_flow = readU32BE(ipPtr);
        ipv6Data.ip_len = readU16BE(ipPtr + 4);
        ipv6Data.ip_nh = ipPtr[6];
        ipv6Data.ip_hlim = ipPtr[7];
        std::memcpy(ipv6Data.ip_src.data(), ipPtr + 8, ipv6Data.ip_src.size());
        std::memcpy(ipv6Data.ip_dst.data(), ipPtr + 24, ipv6Data.ip_dst.size());
        packet.setIPv6Data(ipv6Data);
    }

    emit packetCaptured(packet);
}

void PacketCaptureWorker::applyFilter(const QString &filter)
{
    if (m_captureHandle == nullptr) {
        emit errorOccurred(
            QStringLiteral("No hay ningún dispositivo de captura abierto para aplicar el filtro."));
        return;
    }

    const QByteArray filterBytes = filter.toUtf8();
    struct bpf_program fp{};
    if (pcap_compile(m_captureHandle, &fp, filterBytes.constData(), 1, PCAP_NETMASK_UNKNOWN) == -1) {
        const QString errMsg = QString::fromLocal8Bit(pcap_geterr(m_captureHandle));
        emit errorOccurred(QStringLiteral("Error al compilar el filtro '%1': %2").arg(filter, errMsg));
        return;
    }

    const int setResult = pcap_setfilter(m_captureHandle, &fp);
    const QString setErrMsg =
        (setResult == -1) ? QString::fromLocal8Bit(pcap_geterr(m_captureHandle)) : QString();
    pcap_freecode(&fp);

    if (setResult == -1) {
        emit errorOccurred(QStringLiteral("Error al aplicar el filtro '%1': %2").arg(filter, setErrMsg));
    } else {
        qDebug() << "Filter applied successfully:" << filter;
    }
}
