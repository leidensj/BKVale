#include "labelprinter.h"
#include "items/product.h"
#include "controls/databasepicker.h"
#include "widgets/jspinbox.h"
#include <QDateEdit>
#include <QFormLayout>
#include <QRadioButton>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>

LabelPrinter::LabelPrinter(QWidget* parent)
  : QDialog(parent)
  , m_product(nullptr)
  , m_date(nullptr)
  , m_expiration(nullptr)
  , m_refrigerated(nullptr)
  , m_frozen(nullptr)
  , m_room(nullptr)
  , m_copies(nullptr)
  , m_print(nullptr)
{
  setWindowFlags(Qt::Window);
  setWindowTitle(tr("Etiquetas"));
  setWindowIcon(QIcon(":/icons/res/label.png"));
  m_product = new DatabasePicker(PRODUCT_SQL_TABLE_NAME);
  m_date = new QDateEdit(QDate::currentDate());
  m_date->setDisplayFormat("dd/MM/yyyy");
  m_expiration = new QDateEdit(QDate::currentDate());
  m_expiration->setDisplayFormat("dd/MM/yyyy");

  m_refrigerated = new QRadioButton(ProductLabel::st_StorageToString(ProductLabel::Storage::Refrigerated));
  m_frozen = new QRadioButton(ProductLabel::st_StorageToString(ProductLabel::Storage::Frozen));
  m_room = new QRadioButton(ProductLabel::st_StorageToString(ProductLabel::Storage::Room));
  m_refrigerated->setChecked(true);
  auto ltstorage = new QHBoxLayout;
  ltstorage->addWidget(m_refrigerated);
  ltstorage->addWidget(m_frozen);
  ltstorage->addWidget(m_room);
  ltstorage->setAlignment(Qt::AlignLeft);

  m_copies = new JSpinBox;
  m_copies->setMinimum(1);
  m_copies->setMaximum(99);

  QFormLayout* flt = new QFormLayout;
  flt->addRow(tr("Produto:"), m_product);
  flt->addRow(tr("Data:"), m_date);
  flt->addRow(tr("Válido até:"), m_expiration);
  flt->addRow(tr("Armazenamento"), ltstorage);
  flt->addRow(tr("Cópias:"), m_copies);

  m_print = new QPushButton(QIcon(":/icons/res/printer.png"), tr("Imprimir"));
  m_print->setFlat(true);
  m_print->setIconSize(QSize(24, 24));

  QHBoxLayout* btnlt = new QHBoxLayout;
  btnlt->setAlignment(Qt::AlignLeft);
  btnlt->addWidget(m_print);

  QVBoxLayout* ltMain = new QVBoxLayout;
  ltMain->addLayout(flt);
  ltMain->addWidget(m_print);
  setLayout(ltMain);

  connect(m_product, SIGNAL(changedSignal()), this, SLOT(productChanged()));
  connect(m_date, SIGNAL(dateChanged(const QDate&)), this, SLOT(dateChanged()));
  connect(m_expiration, SIGNAL(dateChanged(const QDate&)), this, SLOT(updateControls()));
  connect(m_print, SIGNAL(clicked(bool)), this, SLOT(print()));
  updateControls();
}

void LabelPrinter::productChanged()
{
  Product o;
  o.m_id = m_product->getFirstId();
  if (o.m_id.isValid())
  {
    QString error;
    if (o.SQL_select(error))
    {
      m_expiration->setDate(m_date->date().addDays(o.m_label.m_expiration));
    }
  }
}

void LabelPrinter::dateChanged()
{
  if (m_expiration->date() < m_date->date())
    m_expiration->setDate(m_date->date());
  m_expiration->setMinimumDate(m_date->date());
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

