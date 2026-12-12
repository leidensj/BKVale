#include "settingsdialog.h"
#include "ui_settingsdialog.h"
#include "defines.h"
#include "controls/databasepicker.h"
#include <QSerialPortInfo>
#include <QPushButton>
#include <QCheckBox>
#include <QFileDialog>

SettingsDialog::SettingsDialog(const Settings& settings, QWidget *parent)
  : QDialog(parent)
  , m_settings(settings)
  , ui(new Ui::SettingsDialog)
  , m_store(nullptr)
  , m_touch(nullptr)
{
  ui->setupUi(this);
  m_store = new DatabasePicker(STORE_SQL_TABLE_NAME);
  m_touch = new QCheckBox(tr("Adaptar controles para monitor touch"));
  m_touch->setIcon(QIcon(":/icons/res/touch.png"));
  ui->ltPreferences->addRow(tr("Loja padrão:"), m_store);
  ui->ltPreferences->addRow(tr("Monitor touch:"), m_touch);

  connect(this, SIGNAL(accepted()), this, SLOT(update()));
  refreshAvailablePorts();
  doDataExchange(true);
}

SettingsDialog::~SettingsDialog()
{
  delete ui;
}

void SettingsDialog::doDataExchange(bool toUI)
{
  if (toUI)
  {
    ui->rdoSerial->setChecked(!m_settings.m_bIsPrinterEthernet);
    ui->rdoEthernet->setChecked(m_settings.m_bIsPrinterEthernet);
    ui->cbSerialPort->setCurrentIndex(ui->cbSerialPort->findText(m_settings.m_serialPort, Qt::MatchExactly));
    ui->edEthernetIP->setText(m_settings.m_ethernetIP);
    ui->sbEthernetPort->setValue(m_settings.m_ethernetPort);
    ui->rdoElginI9->setChecked(m_settings.m_printerModel == PRINTER_MODEL_ELGINI9);
    ui->rdoBema4200TH->setChecked(m_settings.m_printerModel == PRINTER_MODEL_BEMATECH4200TH);
    m_store->addItem(m_settings.m_storeId, m_settings.m_storeName, QByteArray());
    m_touch->setChecked(m_settings.m_touch);
    ui->labelhost->setText(m_settings.m_lps.m_host);
    ui->labelport->setValue(m_settings.m_lps.m_port);
    ui->labelpplb->setChecked(m_settings.m_lps.m_language == LabelPrinterSettings::Language::PPLB);
  }
  else
  {
    m_settings.m_bIsPrinterEthernet = ui->rdoEthernet->isChecked();
    m_settings.m_serialPort = ui->cbSerialPort->currentText();
    m_settings.m_ethernetIP = ui->edEthernetIP->text();
    m_settings.m_ethernetPort = ui->sbEthernetPort->value();
    m_settings.m_printerModel = ui->rdoBema4200TH->isChecked() ? PRINTER_MODEL_BEMATECH4200TH : PRINTER_MODEL_ELGINI9;
    m_settings.m_storeId = m_store->getFirstId().get();
    m_settings.m_storeName = m_store->getFirstName();
    m_settings.m_touch = m_touch->isChecked();
    m_settings.m_lps.m_host = ui->labelhost->text();
    m_settings.m_lps.m_port = ui->labelport->value();
    m_settings.m_lps.m_language = ui->labelpplb->isChecked() ? LabelPrinterSettings::Language::PPLB : LabelPrinterSettings::Language::ZPL;
  }
}

void SettingsDialog::refreshAvailablePorts()
{
  ui->cbSerialPort->clear();
  const auto info = QSerialPortInfo::availablePorts();
  for (const auto& it : info)
    ui->cbSerialPort->addItem(it.portName());
}

void SettingsDialog::update()
{
  doDataExchange(false);
}
