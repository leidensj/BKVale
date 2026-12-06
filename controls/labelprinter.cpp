#include "labelprinter.h"
#include "items/product.h"
#include "controls/databasepicker.h"
#include "widgets/jspinbox.h"
#include <QDateEdit>
#include <QFormLayout>
#include <QIcon>
#include <QFileDialog>
#include <QLocale>
#include <QRadioButton>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>

LabelPrinter::LabelPrinter(QWidget* parent)
  : QDialog(parent)
  , m_product(nullptr)
  , m_date(nullptr)
  , m_expiration(nullptr)
  , m_copies(nullptr)
  , m_print(nullptr)
{
  setWindowFlags(Qt::Window);
  setWindowTitle(tr("Etiquetas"));
  setWindowIcon(QIcon(":/icons/res/label.png"));
  m_product = new DatabasePicker(STORE_SQL_TABLE_NAME);
  m_date = new QDateEdit(QDate::currentDate());
  m_date->setDisplayFormat("MMMM yyyy");
  m_expiration = new QDateEdit(QDate::currentDate());
  m_expiration->setDisplayFormat("MMMM yyyy");

  m_copies = new JSpinBox;
  m_copies->setMinimum(1);
  m_copies->setMaximum(99);

  QFormLayout* flt = new QFormLayout;
  flt->addRow(tr("Produto:"), m_product);
  flt->addRow(tr("Data:"), m_date);
  flt->addRow(tr("Valido até:"), m_date);
  flt->addRow(tr("Cópias:"), m_copies);

  m_print = new QPushButton;
  m_print->setFlat(true);
  m_print->setIconSize(QSize(24, 24));
  m_print->setToolTip(tr("Imprimir"));
  m_print->setIcon(QIcon(":/icons/res/print.png"));

  QHBoxLayout* btnlt = new QHBoxLayout;
  btnlt->setAlignment(Qt::AlignLeft);
  btnlt->addWidget(m_print);

  QVBoxLayout* ltMain = new QVBoxLayout;
  ltMain->addLayout(flt);
  ltMain->addLayout(btnlt);
  setLayout(ltMain);

  connect(m_product, SIGNAL(changedSignal()), this, SLOT(updateControls()));
  connect(m_date, SIGNAL(dateChanged(const QDate&)), this, SLOT(updateControls()));
  connect(m_expiration, SIGNAL(dateChanged(const QDate&)), this, SLOT(updateControls()));
  connect(m_print, SIGNAL(clicked(bool)), this, SLOT(print()));
  updateControls();
}

void LabelPrinter::updateControls()
{
  bool ok = m_product->getFirstId().isValid() && m_date->date() <= m_expiration->date();
  m_print->setEnabled(ok);
}

void LabelPrinter::print()
{
  // TODO
}

void LabelPrinter::closeEvent(QCloseEvent* event)
{
  if (QMessageBox::question(this,
                             tr("Sair"),
                             tr("Tem certeza que deseja sair?"),
                             QMessageBox::Yes,
                             QMessageBox::No) == QMessageBox::Yes)
    QDialog::closeEvent(event);
  else
    event->ignore();
}

