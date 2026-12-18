#ifndef PACKET_CAPTURE_WORKER_H
#define PACKET_CAPTURE_WORKER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <pcap.h>
#include "packet.h"

class QTimer;

class PacketCaptureWorker : public QObject
{
    Q_OBJECT

public:
    explicit PacketCaptureWorker(QObject *parent = nullptr);
    ~PacketCaptureWorker() override;

    // Seguro llamarlo desde el hilo principal antes de detener el QThread
    void requestStop();

signals:
    void devicesDiscovered(const QStringList &devices);
    void packetCaptured(const Packet &packet);
    void errorOccurred(const QString &errorMessage);
    void captureStateChanged(bool capturing, const QString &deviceName);

public slots:
    void discoverDevices();
    void startCapture(int deviceIndex);
    void stopCapture();
    void applyFilter(const QString &filter);

private slots:
    void pollPackets();

private:
    void processPacket(const struct pcap_pkthdr *pkthdr, const u_char *packetData);
    void freeDevices();
    void closeCaptureHandle();

    pcap_if_t *m_allDevices = nullptr;
    pcap_t *m_captureHandle = nullptr;
    QTimer *m_pollTimer = nullptr;
    int m_linkHdrLength = 0;
    int m_packetCounter = 0;
    std::atomic<bool> m_capturing{false};
};

#endif // PACKET_CAPTURE_WORKER_H
