#ifndef PACKETS_WINDOW_H
#define PACKETS_WINDOW_H

#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QModelIndex>
#include <QShortcut>
#include <QStatusBar>
#include <QStringList>
#include <QTableView>
#include <QTextStream>
#include <QTime>
#include <QVector>
#include "packet.h"
#include "packet_table_model.h"

namespace Ui {
class packets_window;
}

class packets_window : public QDialog
{
    Q_OBJECT

public:
    explicit packets_window(QWidget *parent = nullptr);
    ~packets_window() override;

    void addRawPacket(const QString &hexString);
    void addPacketDetails(const QString &details);

    void initializeShortcuts();

signals:
    void discoverDevicesRequested();
    void startCaptureRequested(int deviceIndex);
    void stopCaptureRequested();
    void filterApplied(const QString &filter);

public slots:
    void onDevicesDiscovered(const QStringList &devices);
    void onPacketCaptured(const Packet &packet);
    void onCaptureError(const QString &errorMessage);
    void onCaptureStateChanged(bool capturing, const QString &deviceName);

private slots:
    void onPacketSelectionChanged(const QModelIndex &current, const QModelIndex &previous);
    void onButtonClicked();
    void onsavingButtonClicked();
    void onComboBoxSelectionChanged();

    void onStartCaptureClicked();
    void onStopCaptureClicked();
    void onClearPacketsClicked();
    void onExportCsvClicked();
    void onClearFilterClicked();
    void onPacketCountChanged(int count);

    void on_listDevices_itemSelectionChanged();
    void on_listProtocol_itemSelectionChanged();
    void on_comboIP_activated(int index);
    void on_checkIPSource_stateChanged(int arg1);
    void on_checkIPDest_stateChanged(int arg1);
    void on_checkIPSubnet_stateChanged(int arg1);

    void onCtrlS();
    void onCtrlH();
    void onCtrlW();
    void onCtrlU();
    void onCtrlT();
    void onCtrlI();
    void onAltT();

    void on_pushButton_clicked();
    void on_help_button_clicked();

private:
    Ui::packets_window *ui;
    PacketTableModel *m_tableModel = nullptr;
    QStatusBar *m_statusBar = nullptr;
    QLabel *m_statusStateLabel = nullptr;
    QLabel *m_statusInterfaceLabel = nullptr;
    QLabel *m_statusCountLabel = nullptr;
    QString m_activeDeviceName;

    bool m_autoScrollPending = true;
    bool savingInProgress = false;
    bool m_isCapturing = false;

    QFile csvFile;
    QTextStream csvStream;
    QString m_tempCsvPath;

    void setupStatusBar();
    void setupMonospaceFonts();
    void updateCaptureControlsState();
    void updateRecordingButtonStyle();
    void showPacketDetailsForRow(int row);
    void writePacketToCsv(QTextStream &stream, const Packet &packet) const;
    void saveAllPackets();

protected:
    void closeEvent(QCloseEvent *event) override;
};

#endif // PACKETS_WINDOW_H
