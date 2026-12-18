#ifndef PACKET_TABLE_MODEL_H
#define PACKET_TABLE_MODEL_H

#include <QAbstractTableModel>
#include <QString>
#include <QVector>
#include "packet.h"

class QTimer;

class PacketTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column
    {
        ColNo = 0,
        ColTime,
        ColSource,
        ColDestination,
        ColProtocol,
        ColLength,
        ColIpVersion,
        ColCount
    };

    explicit PacketTableModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void enqueuePacket(const Packet &packet);
    void flushPending();
    void clear();

    const Packet *packetAt(int row) const;
    QVector<Packet> allPacketsSnapshot();
    int totalPacketCount() const;

signals:
    void packetCountChanged(int count);

private:
    struct PacketEntry
    {
        Packet packet;
        QString timestamp;
        QString source;
        QString destination;
        QString protocol;
        QString ipVersion;
    };

    static PacketEntry makeEntry(const Packet &packet);

    QVector<PacketEntry> m_entries;
    QVector<PacketEntry> m_pending;
    QTimer *m_flushTimer = nullptr;
};

#endif // PACKET_TABLE_MODEL_H
