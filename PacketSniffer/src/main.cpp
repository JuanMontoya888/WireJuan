#include "packet.h"
#include "packet_capture_worker.h"
#include "packets_window.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include <QMetaObject>
#include <QThread>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QFile styleFile(QStringLiteral(":/styles/styles.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        a.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
    }

    qRegisterMetaType<Packet>("Packet");

    packets_window window;
    window.setWindowIcon(QIcon(QStringLiteral(":/iconos/wirejuan1.ico")));
    window.show();

    QThread captureThread;
    auto *worker = new PacketCaptureWorker();
    worker->moveToThread(&captureThread);

    // Ciclo de vida del worker y descubrimiento inicial de interfaces
    QObject::connect(&captureThread, &QThread::started,
                     worker, &PacketCaptureWorker::discoverDevices);
    QObject::connect(&captureThread, &QThread::finished,
                     worker, &QObject::deleteLater);

    // Comunicación UI -> Worker (encolada en el hilo de captura)
    QObject::connect(&window, &packets_window::discoverDevicesRequested,
                     worker, &PacketCaptureWorker::discoverDevices, Qt::QueuedConnection);
    QObject::connect(&window, &packets_window::startCaptureRequested,
                     worker, &PacketCaptureWorker::startCapture, Qt::QueuedConnection);
    QObject::connect(&window, &packets_window::stopCaptureRequested,
                     worker, &PacketCaptureWorker::stopCapture, Qt::QueuedConnection);
    QObject::connect(&window, &packets_window::filterApplied,
                     worker, &PacketCaptureWorker::applyFilter, Qt::QueuedConnection);

    // Comunicación Worker -> UI (encolada en el hilo principal)
    QObject::connect(worker, &PacketCaptureWorker::devicesDiscovered,
                     &window, &packets_window::onDevicesDiscovered, Qt::QueuedConnection);
    QObject::connect(worker, &PacketCaptureWorker::packetCaptured,
                     &window, &packets_window::onPacketCaptured, Qt::QueuedConnection);
    QObject::connect(worker, &PacketCaptureWorker::errorOccurred,
                     &window, &packets_window::onCaptureError, Qt::QueuedConnection);
    QObject::connect(worker, &PacketCaptureWorker::captureStateChanged,
                     &window, &packets_window::onCaptureStateChanged, Qt::QueuedConnection);

    captureThread.start();

    const int exitCode = a.exec();

    // Cierre seguro del hilo de captura antes de salir
    worker->requestStop();
    QMetaObject::invokeMethod(worker, &PacketCaptureWorker::stopCapture, Qt::QueuedConnection);
    captureThread.quit();
    captureThread.wait();

    return exitCode;
}
