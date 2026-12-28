#include "productlabelwidget.h"
#include <QLayout>
#include <QFormLayout>
#include <QRadioButton>
#include <QGroupBox>
#include "jspinbox.h"

ProductLabelWidget::ProductLabelWidget(QWidget *parent)
  : QGroupBox(parent)
  , m_refrigerated(nullptr)
  , m_frozen(nullptr)
  , m_room(nullptr)
  , m_expiration(nullptr)
{
  setCheckable(true);
  setChecked(false);
  setTitle("Utiliza etiquetas");
  setFlat(true);
  m_refrigerated = new QRadioButton(tr("Resfriado"));
  m_frozen = new QRadioButton(tr("Congelado"));
  m_room = new QRadioButton(tr("Ambiente"));
  m_refrigerated->setChecked(true);
  m_expiration = new JSpinBox();
  m_expiration->setMinimum(1);
  m_expiration->setMaximum(9999);
  m_expiration->setSuffix(tr(" dias"));

  auto lstorage = new QHBoxLayout;
  lstorage->addWidget(m_refrigerated);
  lstorage->addWidget(m_frozen);
  lstorage->addWidget(m_room);
  lstorage->setAlignment(Qt::AlignLeft);
  auto lform = new QFormLayout;
  lform->addRow(tr("Armazenamento:"), lstorage);
  lform->addRow(tr("Validade:"), m_expiration);
  auto l = new QVBoxLayout;
  l->addLayout(lstorage);
  l->addLayout(lform);
  l->setAlignment(Qt::AlignTop);
  setLayout(l);
}

void ProductLabelWidget::set(const ProductLabel& o)
{
  setChecked(o.m_labeled);
  switch(o.m_storage)
  {
    case ProductLabel::Storage::Refrigerated: m_refrigerated->setChecked(true); break;
    case ProductLabel::Storage::Frozen: m_frozen->setChecked(true); break;
    case ProductLabel::Storage::Room: m_room->setChecked(true); break;
  }
  m_expiration->setValue(o.m_expiration);
}

void ProductLabelWidget::get(ProductLabel& o)
{
  o.m_labeled = isChecked();
  if (m_refrigerated->isChecked())
    o.m_storage = ProductLabel::Storage::Refrigerated;
  else if (m_frozen->isChecked())
    o.m_storage = ProductLabel::Storage::Frozen;
  else if (m_room->isChecked())
    o.m_storage = ProductLabel::Storage::Room;
  o.m_expiration = m_expiration->value();
}

