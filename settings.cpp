#include "settings.h"
#include "defines.h"
#include <QSettings>

#define DATABASE_HOST_NAME     "databaseHostName"
#define DATABASE_PORT          "databasePort"
#define IS_ETHERNET            "isethernet"
#define SERIAL_PORT            "serial/port"
#define ETHERNET_IP            "ethernet/ip"
#define ETHERNET_PORT          "ethernet/port"
#define PRINTER_MODEL          "printer/model"
#define DEFAULT_STORE_ID       "store/id"
#define DEFAULT_STORE_NAME     "store/name"
#define TOUCHSCREEN_MODE       "touchscreenmode"
#define LABEL_PRINTER_HOST     "labelprinter/host"
#define LABEL_PRINTER_PORT     "labelprinter/port"
#define LABEL_PRINTER_LANGUAGE "labelprinter/language"

#define DEFAULT_DATABASE_PORT 5432

LabelPrinterSettings::LabelPrinterSettings()
{
  clear();
}

void LabelPrinterSettings::clear()
{
  m_host.clear();
  m_port = 9100;
  m_language = Language::PPLB;
}

Settings::Settings()
{
  clear();
  load();
}

void Settings::clear()
{
  m_databaseHostName.clear();
  m_databasePort = DEFAULT_DATABASE_PORT;
  m_bIsPrinterEthernet = false;
  m_serialPort.clear();
  m_ethernetIP.clear();
  m_ethernetPort = 9100;
  m_printerModel = PRINTER_MODEL_NONE;
  m_storeId = 0;
  m_storeName.clear();
  m_touch = false;
  m_lps.clear();
}

void Settings::save() const
{
  QSettings settings(SETTINGS_COMPANY_NAME, SETTINGS_APP_NAME);
  settings.setValue(DATABASE_HOST_NAME, m_databaseHostName);
  settings.setValue(DATABASE_PORT, m_databasePort);
  settings.setValue(IS_ETHERNET, m_bIsPrinterEthernet);
  settings.setValue(SERIAL_PORT, m_serialPort);
  settings.setValue(ETHERNET_IP, m_ethernetIP);
  settings.setValue(ETHERNET_PORT, m_ethernetPort);
  settings.setValue(PRINTER_MODEL, m_printerModel);
  settings.setValue(DEFAULT_STORE_ID, m_storeId);
  settings.setValue(DEFAULT_STORE_NAME, m_storeName);
  settings.setValue(TOUCHSCREEN_MODE, m_touch);
  settings.setValue(LABEL_PRINTER_HOST, m_lps.m_host);
  settings.setValue(LABEL_PRINTER_PORT, m_lps.m_port);
  settings.setValue(LABEL_PRINTER_LANGUAGE, (int)m_lps.m_language);
}

void Settings::load()
{
  QSettings settings(SETTINGS_COMPANY_NAME, SETTINGS_APP_NAME);
  m_databaseHostName = settings.value(DATABASE_HOST_NAME).toString();
  m_databasePort = settings.value(DATABASE_PORT, DEFAULT_DATABASE_PORT).toInt();
  m_bIsPrinterEthernet = settings.value(IS_ETHERNET, false).toBool();
  m_serialPort = settings.value(SERIAL_PORT).toString();
  m_ethernetIP = settings.value(ETHERNET_IP).toString();
  m_ethernetPort = settings.value(ETHERNET_PORT, 9100).toInt();
  m_printerModel = settings.value(PRINTER_MODEL, PRINTER_MODEL_NONE).toInt();
  m_storeId = settings.value(DEFAULT_STORE_ID, 0).toLongLong();
  m_storeName = settings.value(DEFAULT_STORE_NAME).toString();
  m_touch = settings.value(TOUCHSCREEN_MODE).toBool();
  m_lps.m_host = settings.value(LABEL_PRINTER_HOST).toString();
  m_lps.m_port = settings.value(LABEL_PRINTER_PORT, 9100).toUInt();
  m_lps.m_language = (LabelPrinterSettings::Language)settings.value(LABEL_PRINTER_LANGUAGE, 0).toInt();
}
