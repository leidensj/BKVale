#ifndef LABELPRINTER_H
#define LABELPRINTER_H

#include <QDialog>

class DatabasePicker;
class QDateEdit;
class QDialogButtonBox;
class QRadioButton;
class JSpinBox;
class QPushButton;

class LabelPrinter : public QDialog
{
  Q_OBJECT

public:
  explicit LabelPrinter(QWidget* parent = nullptr);

private slots:
  void dateChanged();
  void productChanged();
  void updateControls();
  void print();

protected:
  void closeEvent(QCloseEvent* event);

private:
  DatabasePicker* m_product;
  QDateEdit* m_date;
  QDateEdit* m_expiration;
  QRadioButton* m_refrigerated;
  QRadioButton* m_frozen;
  QRadioButton* m_room;
  JSpinBox* m_copies;
  QPushButton* m_print;
};

#endif // LABELPRINTER_H
