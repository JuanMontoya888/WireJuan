#include "packet_table_model.h"

#include <QBrush>
#include <QColor>
#include <QTimer>
#include <utility>

namespace {
constexpr int kFlushIntervalMs = 40;
constexpr int kImmediateFlushThreshold = 256;

struct RowColors
{
    QColor background;
    QColor foreground;
};

RowColors colorsForEntry(Packet::IpVersion ipVersion, const QString &protocol)
{
    // ICMP / ICMPv6: ámbar/naranja suave
    if (protocol == QLatin1String("ICMP") || protocol == QLatin1String("ICMPv6")) {
        return {QColor(78, 52, 22), QColor(254, 243, 199)};
    }

    // IPv6 (salvo ICMPv6) o encabezados/túneles IPv6: morado suave
    if (ipVersion == Packet::IpVersion::IPv6
        || protocol == QLatin1String("IPv6 encapsulado")
        || protocol == QLatin1String("Routing Header")
        || protocol == QLatin1String("Fragment Header")) {
        return {QColor(55, 41, 82), QColor(233, 213, 255)};
    }

    // TCP: azul suave
    if (protocol == QLatin1String("TCP")) {
        return {QColor(30, 58, 95), QColor(219, 234, 254)};
    }

    // UDP: verde/cyan suave
    if (protocol == QLatin1String("UDP")) {
        return {QColor(22, 68, 70), QColor(204, 251, 241)};
    }

    // Otros protocolos: gris pizarra sutil
    return {QColor(42, 45, 62), QColor(205, 214, 244)};
}
} // namespace

PacketTableModel::PacketTableModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_flushTimer(new QTimer(this))
{
    m_flushTimer->setSingleShot(true);
    m_flushTimer->setInterval(kFlushIntervalMs);
    connect(m_flushTimer, &QTimer::timeout, this, &PacketTableModel::flushPending);
}

PacketTableModel::PacketEntry PacketTableModel::makeEntry(const Packet &packet)
{
    PacketEntry entry;
    entry.packet = packet;
    entry.timestamp = packet.getTimestampString();
    entry.source = packet.getSourceAddress();
    entry.destination = packet.getDestinationAddress();
    entry.protocol = packet.getProtocolName();
    entry.ipVersion = packet.getIpVersionString();
    return entry;
}

int PacketTableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return static_cast<int>(m_entries.size());
}

int PacketTableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return ColCount;
}

QVariant PacketTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
        return {};
    }

    const PacketEntry &entry = m_entries.at(index.row());

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case ColNo:
            return entry.packet.getId();
        case ColTime:
            return entry.timestamp;
        case ColSource:
            return entry.source;
        case ColDestination:
            return entry.destination;
        case ColProtocol:
            return entry.protocol;
        case ColLength:
            return entry.packet.getSizePacket();
        case ColIpVersion:
            return entry.ipVersion;
        default:
            return {};
        }

    case Qt::TextAlignmentRole:
        if (index.column() == ColSource || index.column() == ColDestination) {
            return static_cast<int>(Qt::AlignVCenter | Qt::AlignLeft);
        }
        return static_cast<int>(Qt::AlignCenter);

    case Qt::BackgroundRole:
        return QBrush(colorsForEntry(entry.packet.getIpVersion(), entry.protocol).background);

    case Qt::ForegroundRole:
        return QBrush(colorsForEntry(entry.packet.getIpVersion(), entry.protocol).foreground);

    default:
        return {};
    }
}

QVariant PacketTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return {};
    }

    switch (section) {
    case ColNo:
        return QStringLiteral("No.");
    case ColTime:
        return QStringLiteral("Tiempo");
    case ColSource:
        return QStringLiteral("Origen");
    case ColDestination:
        return QStringLiteral("Destino");
    case ColProtocol:
        return QStringLiteral("Protocolo");
    case ColLength:
        return QStringLiteral("Longitud");
    case ColIpVersion:
        return QStringLiteral("Versión IP");
    default:
        return {};
    }
}

void PacketTableModel::enqueuePacket(const Packet &packet)
{
    m_pending.append(makeEntry(packet));

    if (m_pending.size() >= kImmediateFlushThreshold) {
        flushPending();
    } else if (!m_flushTimer->isActive()) {
        m_flushTimer->start();
    }
}

void PacketTableModel::flushPending()
{
    if (m_flushTimer->isActive()) {
        m_flushTimer->stop();
    }

    if (m_pending.isEmpty()) {
        return;
    }

    const int firstRow = static_cast<int>(m_entries.size());
    const int lastRow = firstRow + static_cast<int>(m_pending.size()) - 1;

    beginInsertRows(QModelIndex(), firstRow, lastRow);
    m_entries.reserve(m_entries.size() + m_pending.size());
    for (PacketEntry &entry : m_pending) {
        m_entries.append(std::move(entry));
    }
    m_pending.clear();
    endInsertRows();

    emit packetCountChanged(static_cast<int>(m_entries.size()));
}

void PacketTableModel::clear()
{
    if (m_flushTimer->isActive()) {
        m_flushTimer->stop();
    }
    m_pending.clear();

    if (m_entries.isEmpty()) {
        emit packetCountChanged(0);
        return;
    }

    beginResetModel();
    m_entries.clear();
    endResetModel();

    emit packetCountChanged(0);
}

const Packet *PacketTableModel::packetAt(int row) const
{
    if (row < 0 || row >= m_entries.size()) {
        return nullptr;
    }
    return &m_entries.at(row).packet;
}

QVector<Packet> PacketTableModel::allPacketsSnapshot()
{
    flushPending();

    QVector<Packet> snapshot;
    snapshot.reserve(m_entries.size());
    for (const PacketEntry &entry : m_entries) {
        snapshot.append(entry.packet);
    }
    return snapshot;
}

int PacketTableModel::totalPacketCount() const
{
    return static_cast<int>(m_entries.size() + m_pending.size());
}
