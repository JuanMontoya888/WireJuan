#include "packets_window.h"
#include "ui_packets_window.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFontInfo>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QUrl>

packets_window::packets_window(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::packets_window)
    , m_tableModel(new PacketTableModel(this))
{
    ui->setupUi(this);
    setWindowFlags(windowFlags() | Qt::WindowMinimizeButtonHint | Qt::WindowMaximizeButtonHint);
    ui->tabWidget->setCurrentIndex(0);

    // Proporciones iniciales de los divisores (tabla vs detalle/hex)
    ui->mainSplitter->setStretchFactor(0, 3);
    ui->mainSplitter->setStretchFactor(1, 2);
    ui->bottomSplitter->setStretchFactor(0, 3);
    ui->bottomSplitter->setStretchFactor(1, 2);

    // Configurar vista de paquetes con modelo personalizado (Model/View)
    ui->table_packets->setModel(m_tableModel);
    ui->table_packets->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->table_packets->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->table_packets->setEditTriggers(QAbstractItemView::NoEditTriggers);
    ui->table_packets->setWordWrap(false);
    ui->table_packets->verticalHeader()->setVisible(false);
    ui->table_packets->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    ui->table_packets->verticalHeader()->setDefaultSectionSize(24);
    ui->table_packets->horizontalHeader()->setStretchLastSection(true);
    ui->table_packets->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    ui->table_packets->setColumnWidth(PacketTableModel::ColNo, 60);
    ui->table_packets->setColumnWidth(PacketTableModel::ColTime, 105);
    ui->table_packets->setColumnWidth(PacketTableModel::ColSource, 190);
    ui->table_packets->setColumnWidth(PacketTableModel::ColDestination, 190);
    ui->table_packets->setColumnWidth(PacketTableModel::ColProtocol, 95);
    ui->table_packets->setColumnWidth(PacketTableModel::ColLength, 80);

    setupMonospaceFonts();
    setupStatusBar();

    // Conectar eventos de selección y clic en la tabla
    if (ui->table_packets->selectionModel() != nullptr) {
        connect(ui->table_packets->selectionModel(), &QItemSelectionModel::currentRowChanged,
                this, &packets_window::onPacketSelectionChanged);
    }
    connect(ui->table_packets, &QTableView::clicked,
            this, [this](const QModelIndex &index) {
                showPacketDetailsForRow(index.row());
            });

    // Auto-scroll inteligente: solo seguir al final si la vista ya estaba abajo
    connect(m_tableModel, &QAbstractItemModel::rowsAboutToBeInserted,
            this, [this](const QModelIndex &, int, int) {
                QScrollBar *vBar = ui->table_packets->verticalScrollBar();
                m_autoScrollPending = (vBar == nullptr || vBar->value() >= vBar->maximum() - 1);
            });
    connect(m_tableModel, &QAbstractItemModel::rowsInserted,
            this, [this](const QModelIndex &, int, int) {
                if (m_autoScrollPending) {
                    ui->table_packets->scrollToBottom();
                }
            });
    connect(m_tableModel, &PacketTableModel::packetCountChanged,
            this, &packets_window::onPacketCountChanged);

    // Conectar barra de herramientas superior
    connect(ui->combo_interface, &QComboBox::currentIndexChanged,
            this, [this](int) {
                updateCaptureControlsState();
            });
    connect(ui->btn_refresh_devices, &QPushButton::clicked,
            this, &packets_window::on_pushButton_clicked);
    connect(ui->btn_start_capture, &QPushButton::clicked,
            this, &packets_window::onStartCaptureClicked);
    connect(ui->btn_stop_capture, &QPushButton::clicked,
            this, &packets_window::onStopCaptureClicked);
    connect(ui->btn_clear_packets, &QPushButton::clicked,
            this, &packets_window::onClearPacketsClicked);
    connect(ui->start_saving_data, &QPushButton::clicked,
            this, &packets_window::onsavingButtonClicked);
    connect(ui->btn_export_csv, &QPushButton::clicked,
            this, &packets_window::onExportCsvClicked);

    // Conectar controles de filtro en línea
    connect(ui->apply_filter, &QPushButton::clicked,
            this, &packets_window::onButtonClicked);
    connect(ui->btn_clear_filter, &QPushButton::clicked,
            this, &packets_window::onClearFilterClicked);
    connect(ui->enter_ip, &QLineEdit::returnPressed,
            this, &packets_window::onButtonClicked);
    connect(ui->select_filter, &QComboBox::currentIndexChanged,
            this, &packets_window::onComboBoxSelectionChanged);

    updateRecordingButtonStyle();
    updateCaptureControlsState();
    onComboBoxSelectionChanged();
    initializeShortcuts();
}

packets_window::~packets_window()
{
    if (csvFile.isOpen()) {
        csvFile.close();
    }
    delete ui;
}

void packets_window::setupMonospaceFonts()
{
    QFont monoFont(QStringLiteral("Cascadia Mono"), 9);
    if (QFontInfo(monoFont).family().compare(QStringLiteral("Cascadia Mono"), Qt::CaseInsensitive) != 0) {
        monoFont.setFamily(QStringLiteral("Consolas"));
    }
    if (QFontInfo(monoFont).family().compare(QStringLiteral("Consolas"), Qt::CaseInsensitive) != 0
        && QFontInfo(monoFont).family().compare(QStringLiteral("Cascadia Mono"), Qt::CaseInsensitive) != 0) {
        monoFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        monoFont.setPointSize(9);
    }

    ui->structured_data->setFont(monoFont);
    ui->raw_data->setFont(monoFont);
    ui->raw_data->setLineWrapMode(QTextEdit::NoWrap);
}

void packets_window::setupStatusBar()
{
    m_statusBar = new QStatusBar(this);
    m_statusBar->setSizeGripEnabled(true);

    m_statusStateLabel = new QLabel(QStringLiteral("Estado: Detenido"), m_statusBar);
    m_statusInterfaceLabel = new QLabel(QStringLiteral("Interfaz: Ninguna"), m_statusBar);
    m_statusCountLabel = new QLabel(QStringLiteral("Paquetes: 0"), m_statusBar);

    m_statusBar->addWidget(m_statusStateLabel);
    m_statusBar->addWidget(m_statusInterfaceLabel, 1);
    m_statusBar->addPermanentWidget(m_statusCountLabel);

    ui->rootLayout->addWidget(m_statusBar);
}

void packets_window::updateCaptureControlsState()
{
    const bool hasDevices = ui->combo_interface->count() > 0;
    const bool hasSelection = ui->combo_interface->currentIndex() >= 0;

    ui->combo_interface->setEnabled(!m_isCapturing && hasDevices);
    ui->btn_refresh_devices->setEnabled(!m_isCapturing);
    ui->btn_start_capture->setEnabled(!m_isCapturing && hasDevices && hasSelection);
    ui->btn_stop_capture->setEnabled(m_isCapturing);
    ui->listDevices->setEnabled(!m_isCapturing);
    ui->pushButton->setEnabled(!m_isCapturing);

    if (m_statusStateLabel != nullptr) {
        if (m_isCapturing) {
            m_statusStateLabel->setText(QStringLiteral("● Capturando"));
            m_statusStateLabel->setStyleSheet(QStringLiteral("color: #A6E3A1; font-weight: 600;"));
        } else {
            m_statusStateLabel->setText(QStringLiteral("■ Detenido"));
            m_statusStateLabel->setStyleSheet(QStringLiteral("color: #A6ADC8; font-weight: 600;"));
        }
    }

    if (m_statusInterfaceLabel != nullptr) {
        const QString ifaceText = (m_isCapturing && !m_activeDeviceName.isEmpty())
                                      ? m_activeDeviceName
                                      : QStringLiteral("Ninguna");
        m_statusInterfaceLabel->setText(QStringLiteral("Interfaz: %1").arg(ifaceText));
    }
}

void packets_window::updateRecordingButtonStyle()
{
    ui->start_saving_data->setText(
        savingInProgress ? QStringLiteral("Detener CSV") : QStringLiteral("Grabar CSV"));
    ui->start_saving_data->setProperty("recording", savingInProgress);
    ui->start_saving_data->style()->unpolish(ui->start_saving_data);
    ui->start_saving_data->style()->polish(ui->start_saving_data);
    ui->start_saving_data->update();
}

void packets_window::onDevicesDiscovered(const QStringList &devices)
{
    {
        QSignalBlocker listBlocker(ui->listDevices);
        ui->listDevices->clear();
        ui->listDevices->addItems(devices);
    }
    {
        const int previousIndex = ui->combo_interface->currentIndex();
        QSignalBlocker comboBlocker(ui->combo_interface);
        ui->combo_interface->clear();
        ui->combo_interface->addItems(devices);
        if (!devices.isEmpty()) {
            const int restoredIndex = (previousIndex >= 0 && previousIndex < devices.size())
                                          ? previousIndex
                                          : 0;
            ui->combo_interface->setCurrentIndex(restoredIndex);
        }
    }

    updateCaptureControlsState();
}

void packets_window::onPacketCaptured(const Packet &packet)
{
    m_tableModel->enqueuePacket(packet);

    if (savingInProgress && csvFile.isOpen()) {
        writePacketToCsv(csvStream, packet);
        csvStream.flush();
    }
}

void packets_window::onCaptureError(const QString &errorMessage)
{
    QMessageBox::warning(this, tr("Error de captura"), errorMessage);
    updateCaptureControlsState();
}

void packets_window::onCaptureStateChanged(bool capturing, const QString &deviceName)
{
    m_isCapturing = capturing;
    m_activeDeviceName = capturing ? deviceName : QString();
    updateCaptureControlsState();
}

void packets_window::addRawPacket(const QString &hexString)
{
    ui->raw_data->setText(hexString);
}

void packets_window::addPacketDetails(const QString &details)
{
    ui->structured_data->setText(details);
}

void packets_window::showPacketDetailsForRow(int row)
{
    const Packet *pack = m_tableModel->packetAt(row);
    if (!pack) {
        return;
    }

    addRawPacket(pack->getRawDataHex());
    addPacketDetails(pack->getPacketDetails());
}

void packets_window::onPacketSelectionChanged(const QModelIndex &current, const QModelIndex &previous)
{
    Q_UNUSED(previous);
    if (!current.isValid()) {
        return;
    }

    showPacketDetailsForRow(current.row());
}

void packets_window::onStartCaptureClicked()
{
    const int selected = ui->combo_interface->currentIndex();
    if (selected < 0) {
        QMessageBox::information(this, tr("Seleccionar interfaz"),
                                 tr("Selecciona una interfaz de red antes de iniciar la captura."));
        return;
    }

    ui->tabWidget->setCurrentIndex(0);
    emit startCaptureRequested(selected);
}

void packets_window::onStopCaptureClicked()
{
    emit stopCaptureRequested();
}

void packets_window::onClearPacketsClicked()
{
    m_tableModel->clear();
    ui->raw_data->clear();
    ui->structured_data->clear();
}

void packets_window::onExportCsvClicked()
{
    saveAllPackets();
}

void packets_window::onClearFilterClicked()
{
    {
        QSignalBlocker comboBlocker(ui->select_filter);
        ui->select_filter->setCurrentIndex(0);
    }
    ui->enter_ip->clear();
    onComboBoxSelectionChanged();
    if (m_isCapturing) {
        emit filterApplied(QString());
    }
}

void packets_window::onPacketCountChanged(int count)
{
    if (m_statusCountLabel != nullptr) {
        m_statusCountLabel->setText(QStringLiteral("Paquetes: %1").arg(count));
    }
}

void packets_window::onComboBoxSelectionChanged()
{
    const int idx = ui->select_filter->currentIndex();
    switch (idx) {
    case 6:
        ui->enter_ip->setEnabled(true);
        ui->enter_ip->setPlaceholderText(QStringLiteral("IP origen, ej. 192.168.1.10"));
        break;
    case 7:
        ui->enter_ip->setEnabled(true);
        ui->enter_ip->setPlaceholderText(QStringLiteral("IP destino, ej. 8.8.8.8"));
        break;
    case 8:
        ui->enter_ip->setEnabled(true);
        ui->enter_ip->setPlaceholderText(QStringLiteral("Subred CIDR, ej. 192.168.1.0/24"));
        break;
    default:
        ui->enter_ip->setEnabled(false);
        ui->enter_ip->setPlaceholderText(QStringLiteral("No requiere valor adicional para este filtro"));
        break;
    }
}

void packets_window::onButtonClicked()
{
    QString filter;
    const QString value = ui->enter_ip->text().trimmed();

    switch (ui->select_filter->currentIndex()) {
    case 0:
        filter.clear();
        break;
    case 1:
        filter = QStringLiteral("tcp");
        break;
    case 2:
        filter = QStringLiteral("udp");
        break;
    case 3:
        filter = QStringLiteral("icmp");
        break;
    case 4:
        filter = QStringLiteral("ip");
        break;
    case 5:
        filter = QStringLiteral("ip6");
        break;
    case 6:
        if (value.isEmpty()) {
            QMessageBox::information(this, tr("Filtro incompleto"),
                                     tr("Ingresa una dirección IP de origen."));
            return;
        }
        filter = QStringLiteral("src host %1").arg(value);
        break;
    case 7:
        if (value.isEmpty()) {
            QMessageBox::information(this, tr("Filtro incompleto"),
                                     tr("Ingresa una dirección IP de destino."));
            return;
        }
        filter = QStringLiteral("dst host %1").arg(value);
        break;
    case 8:
        if (value.isEmpty()) {
            QMessageBox::information(this, tr("Filtro incompleto"),
                                     tr("Ingresa una subred (por ejemplo 192.168.1.0/24)."));
            return;
        }
        filter = QStringLiteral("net %1").arg(value);
        break;
    default:
        filter.clear();
        break;
    }

    emit filterApplied(filter);
}

void packets_window::on_listDevices_itemSelectionChanged()
{
    if (m_isCapturing) {
        return;
    }

    const int selected = ui->listDevices->currentRow();
    if (selected < 0) {
        return;
    }

    {
        QSignalBlocker comboBlocker(ui->combo_interface);
        if (selected < ui->combo_interface->count()) {
            ui->combo_interface->setCurrentIndex(selected);
        }
    }

    ui->tabWidget->setCurrentIndex(0);
    updateCaptureControlsState();
    emit startCaptureRequested(selected);
}

void packets_window::on_listProtocol_itemSelectionChanged()
{
    QString filter;
    switch (ui->listProtocol->currentRow()) {
    case 0:
        filter.clear();
        break;
    case 1:
        filter = QStringLiteral("tcp");
        break;
    case 2:
        filter = QStringLiteral("udp");
        break;
    case 3:
        filter = QStringLiteral("icmp");
        break;
    default:
        filter.clear();
        break;
    }

    emit filterApplied(filter);
}

void packets_window::on_comboIP_activated(int index)
{
    QString filter;
    switch (index) {
    case 1:
        filter = QStringLiteral("ip");
        break;
    case 2:
        filter = QStringLiteral("ip6");
        break;
    default:
        filter.clear();
        break;
    }

    emit filterApplied(filter);
}

void packets_window::on_checkIPSource_stateChanged(int arg1)
{
    QString filter;
    switch (arg1) {
    case 0:
        filter.clear();
        break;
    case 2:
        filter = QStringLiteral("src host %1").arg(ui->txtIPSource->text().trimmed());
        break;
    default:
        return;
    }

    emit filterApplied(filter);
}

void packets_window::on_checkIPDest_stateChanged(int arg1)
{
    QString filter;
    switch (arg1) {
    case 0:
        filter.clear();
        break;
    case 2:
        filter = QStringLiteral("dst host %1").arg(ui->txtIPDest->text().trimmed());
        break;
    default:
        return;
    }

    emit filterApplied(filter);
}

void packets_window::on_checkIPSubnet_stateChanged(int arg1)
{
    QString filter;
    switch (arg1) {
    case 0:
        filter.clear();
        break;
    case 2:
        filter = QStringLiteral("net %1").arg(ui->txtIPSubnet->text().trimmed());
        break;
    default:
        return;
    }

    emit filterApplied(filter);
}

void packets_window::on_pushButton_clicked()
{
    emit discoverDevicesRequested();
}

void packets_window::onsavingButtonClicked()
{
    if (savingInProgress) {
        savingInProgress = false;
        updateRecordingButtonStyle();

        if (csvFile.isOpen()) {
            csvFile.close();
            qDebug() << "Guardado temporal de paquetes finalizado.";
        }

        if (m_tempCsvPath.isEmpty() || !QFile::exists(m_tempCsvPath)) {
            m_tempCsvPath.clear();
            return;
        }

        const QString fileName = QFileDialog::getSaveFileName(
            this,
            QStringLiteral("Guardar archivo CSV final"),
            QDir::homePath() + QStringLiteral("/captured_packets_final.csv"),
            QStringLiteral("Archivos CSV (*.csv)"));

        if (fileName.isEmpty()) {
            QFile::remove(m_tempCsvPath);
            m_tempCsvPath.clear();
            qDebug() << "Guardado final cancelado por el usuario.";
            return;
        }

        if (fileName != m_tempCsvPath && QFile::exists(fileName)) {
            QFile::remove(fileName);
        }

        bool success = (fileName == m_tempCsvPath) || QFile::rename(m_tempCsvPath, fileName);
        if (!success) {
            if (QFile::copy(m_tempCsvPath, fileName)) {
                QFile::remove(m_tempCsvPath);
                success = true;
            }
        }

        if (success) {
            qDebug() << "Archivo CSV final guardado como:" << fileName;
        } else {
            QMessageBox::warning(this, tr("Error al guardar"),
                                 tr("No se pudo guardar el archivo CSV final en:\n%1").arg(fileName));
        }

        m_tempCsvPath.clear();
    } else {
        m_tempCsvPath = QDir::tempPath() +
                        QStringLiteral("/captured_packets_%1.csv")
                            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss")));

        csvFile.setFileName(m_tempCsvPath);
        if (!csvFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            QMessageBox::warning(this, tr("Error al guardar"),
                                 tr("No se pudo crear el archivo temporal:\n%1").arg(csvFile.errorString()));
            m_tempCsvPath.clear();
            return;
        }

        csvStream.setDevice(&csvFile);
        csvStream << "PacketNo,Source,Destination,Protocol,Length,Raw\n";
        csvStream.flush();

        savingInProgress = true;
        updateRecordingButtonStyle();
        qDebug() << "Archivo temporal creado para guardar paquetes:" << m_tempCsvPath;
    }
}

void packets_window::writePacketToCsv(QTextStream &stream, const Packet &packet) const
{
    stream << packet.getId() << ','
           << packet.getSourceAddress() << ','
           << packet.getDestinationAddress() << ','
           << packet.getIpVersionString() << ','
           << packet.getSizePacket() << ','
           << packet.getRawDataCSV() << '\n';
}

void packets_window::closeEvent(QCloseEvent *event)
{
    const QMessageBox::StandardButton reply =
        QMessageBox::question(this, QStringLiteral("Guardar datos"),
                              QStringLiteral("¿Deseas guardar los paquetes capturados antes de salir?"),
                              QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);

    if (reply == QMessageBox::Yes) {
        saveAllPackets();
    } else if (reply == QMessageBox::Cancel) {
        event->ignore();
        return;
    }

    if (savingInProgress && csvFile.isOpen()) {
        csvFile.close();
        savingInProgress = false;
    }
    if (!m_tempCsvPath.isEmpty() && QFile::exists(m_tempCsvPath)) {
        QFile::remove(m_tempCsvPath);
        m_tempCsvPath.clear();
    }

    emit stopCaptureRequested();
    event->accept();
}

void packets_window::saveAllPackets()
{
    // Copia snapshot tras volcar pendientes para evitar mutaciones durante QFileDialog
    const QVector<Packet> packetsSnapshot = m_tableModel->allPacketsSnapshot();
    if (packetsSnapshot.isEmpty()) {
        qDebug() << "No packets to save.";
        return;
    }

    const QString currentDateTime = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString suggestedFileName = QStringLiteral("all_packets_saved_") + currentDateTime + QStringLiteral(".csv");

    const QString fileName = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Guardar archivo CSV"),
        QDir::homePath() + QLatin1Char('/') + suggestedFileName,
        QStringLiteral("Archivos CSV (*.csv)"));

    if (fileName.isEmpty()) {
        qDebug() << "Save operation cancelled.";
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Error al guardar"),
                             tr("No se pudo abrir el archivo para escritura:\n%1").arg(file.errorString()));
        return;
    }

    QTextStream outStream(&file);
    outStream << "Packet ID,Source,Destination,Protocol,Length,Raw Data\n";

    for (const Packet &packet : packetsSnapshot) {
        writePacketToCsv(outStream, packet);
    }

    file.close();
    qDebug() << "File saved successfully at:" << fileName;
}

void packets_window::on_help_button_clicked()
{
    const QString link = QStringLiteral("https://dancing-duckanoo-00ec21.netlify.app/");
    QDesktopServices::openUrl(QUrl(link));
}

void packets_window::initializeShortcuts()
{
    auto *ctrlS = new QShortcut(QKeySequence(QStringLiteral("Ctrl+S")), this);
    connect(ctrlS, &QShortcut::activated, this, &packets_window::onCtrlS);

    auto *ctrlH = new QShortcut(QKeySequence(QStringLiteral("Ctrl+H")), this);
    connect(ctrlH, &QShortcut::activated, this, &packets_window::onCtrlH);

    auto *ctrlW = new QShortcut(QKeySequence(QStringLiteral("Ctrl+W")), this);
    connect(ctrlW, &QShortcut::activated, this, &packets_window::onCtrlW);

    auto *ctrlU = new QShortcut(QKeySequence(QStringLiteral("Ctrl+U")), this);
    connect(ctrlU, &QShortcut::activated, this, &packets_window::onCtrlU);

    auto *ctrlT = new QShortcut(QKeySequence(QStringLiteral("Ctrl+T")), this);
    connect(ctrlT, &QShortcut::activated, this, &packets_window::onCtrlT);

    auto *ctrlI = new QShortcut(QKeySequence(QStringLiteral("Ctrl+I")), this);
    connect(ctrlI, &QShortcut::activated, this, &packets_window::onCtrlI);

    auto *altT = new QShortcut(QKeySequence(QStringLiteral("Alt+T")), this);
    connect(altT, &QShortcut::activated, this, &packets_window::onAltT);
}

void packets_window::onCtrlS()
{
    ui->start_saving_data->click();
}

void packets_window::onCtrlH()
{
    ui->help_button->click();
}

void packets_window::onCtrlW()
{
    ui->raw_data->clear();
    ui->structured_data->clear();
}

void packets_window::onCtrlU()
{
    emit filterApplied(QStringLiteral("udp"));
}

void packets_window::onCtrlT()
{
    emit filterApplied(QStringLiteral("tcp"));
}

void packets_window::onCtrlI()
{
    emit filterApplied(QStringLiteral("icmp"));
}

void packets_window::onAltT()
{
    ui->tabWidget->setCurrentIndex(ui->tabWidget->currentIndex() == 0 ? 1 : 0);
}
