#ifndef LABELPRINTER_H
#define LABELPRINTER_H

#include <QDialog>
#include "etiquetavalidade.h"

class DatabasePicker;
class JDateEdit;
class QDialogButtonBox;
class QRadioButton;
class JSpinBox;
class QPushButton;
class JLineEdit;
class PreviaEtiqueta;

class LabelPrinter : public QDialog
{
  Q_OBJECT

public:
  explicit LabelPrinter(QWidget* parent = nullptr);
  void getEtiqueta(EtiquetaValidade& e);

private slots:
  void dateChanged();
  void productChanged();
  void updateControls();
  void print();
  void productView();

protected:
  void closeEvent(QCloseEvent* event);

private:
  DatabasePicker* m_product;
  JDateEdit* m_date;
  JDateEdit* m_expiration;
  QRadioButton* m_refrigerated;
  QRadioButton* m_frozen;
  QRadioButton* m_room;
  JSpinBox* m_copies;
  JLineEdit* m_batch;
  JLineEdit* m_name;
  QPushButton* m_productview;
  QPushButton* m_print;
  PreviaEtiqueta* m_previa;
  ImpressoraEtiquetas m_printer;
  QString m_empresa;
};

#endif // LABELPRINTER_H
