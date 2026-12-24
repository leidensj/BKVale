#include "labelprinter.h"
#include "items/product.h"
#include "databaseselector.h"
#include "widgets/jspinbox.h"
#include "widgets/jlineedit.h"
#include "widgets/jdateedit.h"
#include <QFormLayout>
#include <QRadioButton>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTextEdit>
#include <QSlider>
#include "settings.h"
#include "views/productview.h"

#include "etiquetavalidade.h"
#include "previaetiqueta.h"

LabelPrinter::LabelPrinter(QWidget* parent)
  : QDialog(parent)
  , m_tab(nullptr)
  , m_product(nullptr)
  , m_date(nullptr)
  , m_expiration(nullptr)
  , m_refrigerated(nullptr)
  , m_frozen(nullptr)
  , m_room(nullptr)
  , m_copies(nullptr)
  , m_batch(nullptr)
  , m_name(nullptr)
  , m_print(nullptr)
  , m_previa(nullptr)
  , m_text(nullptr)
  , m_size(nullptr)
  , m_left(nullptr)
  , m_center(nullptr)
{
  setWindowFlags(Qt::Window);
  setWindowTitle(tr("Etiquetas"));
  setWindowIcon(QIcon(":/icons/res/labelprinter.png"));

  m_tab = new QTabWidget;
  m_product = new JLineEdit(Text::Input::AlphanumericAndSpaces, true);
  m_product->setPlaceholderText("*");
  QAction* action = m_product->addAction(QIcon(":/icons/res/search.png"), QLineEdit::LeadingPosition);
  QAction* action2 = m_product->addAction(QIcon(":/icons/res/item.png"), QLineEdit::TrailingPosition);
  action->setToolTip(tr("Procurar produto"));
  action2->setToolTip(tr("Gerenciar produtos"));

  m_date = new JDateEdit;
  m_date->setCalendarPopup(true);
  m_expiration = new JDateEdit;
  m_expiration->setCalendarPopup(true);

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
  m_copies->setSuffix(tr(" cópias"));

  m_batch = new JLineEdit(Text::Input::AlphanumericAndSpaces, true);
  m_batch->setPlaceholderText(tr("(Opcional)"));
  m_name = new JLineEdit(Text::Input::AlphanumericAndSpaces, true);
  m_name->setPlaceholderText("*");
  Settings s;
  if (s.m_touch)
  {
    QFont f = font ();
    f.setPointSize (16);
    setFont (f);
    m_product->setTouchscreenMode();
    m_name->setTouchscreenMode();
    m_copies->setTouchscreenMode();
  }

  QFormLayout* flt = new QFormLayout;
  flt->addRow(tr("Produto:"), m_product);
  flt->addRow(tr("Data:"), m_date);
  flt->addRow(tr("Válido até:"), m_expiration);
  flt->addRow(tr("Armazenamento:"), ltstorage);
  flt->addRow(tr("Lote:"), m_batch);
  flt->addRow(tr("Responsável:"), m_name);

  m_text = new QTextEdit;
  m_text->setPlaceholderText(tr("Digite aqui..."));

  m_size = new QSlider;
  m_size->setOrientation(Qt::Horizontal);
  m_size->setMinimum(0);
  m_size->setMaximum(19);
  m_size->setTickPosition(QSlider::TicksBothSides);
  m_size->setTickInterval(1);
  m_size->setValue(3);

  m_left = new QRadioButton(tr("Esquerda"));
  m_left->setIcon(QIcon(":/icons/res/calcalignleft.png"));
  m_left->setChecked(true);
  m_center = new QRadioButton(tr("Centro"));
  m_center->setIcon(QIcon(":/icons/res/calcaligncenter.png"));
  auto alignlt = new QHBoxLayout;
  alignlt->addWidget(m_left);
  alignlt->addWidget(m_center);
  alignlt->setAlignment(Qt::AlignLeft);
  auto align = new QWidget;
  align->setLayout(alignlt);

  m_print = new QPushButton(QIcon(":/icons/res/printer.png"), tr("Imprimir"));
  m_print->setFlat(true);
  m_print->setIconSize(QSize(24, 24));
  m_print->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_P));
  m_print->setToolTip(tr("Imprimir (Ctrl+P)"));

  m_previa = new PreviaEtiqueta;

  QVBoxLayout* validadelt = new QVBoxLayout;
  validadelt->addLayout(flt);
  validadelt->setAlignment(Qt::AlignTop);

  auto validade = new QWidget;
  validade->setLayout(validadelt);

  auto textlt = new QVBoxLayout;
  auto sizelt = new QFormLayout;
  sizelt->addRow(tr("Tamanho:"), m_size);
  sizelt->addRow(tr("Alinhamento:"), align);
  textlt->addLayout(sizelt);
  textlt->addWidget(m_text);
  auto text = new QWidget;
  text->setLayout(textlt);

  m_tab->addTab(validade, QIcon(":/icons/res/label.png"), tr("Validade"));
  m_tab->addTab(text, QIcon(":/icons/res/text.png"), tr("Texto"));

  auto bottom = new QHBoxLayout;
  bottom->addWidget(m_copies);
  bottom->addWidget(m_print);
  bottom->setAlignment(Qt::AlignCenter);
  auto tablt = new QVBoxLayout;
  tablt->addWidget(m_tab);
  tablt->addLayout(bottom);
  auto tabs = new QWidget;
  tabs->setLayout(tablt);

  auto mainlt = new QHBoxLayout;
  mainlt->addWidget(tabs);
  mainlt->addWidget(m_previa);
  setLayout(mainlt);

  connect(m_product, SIGNAL(textChanged(const QString&)), this, SLOT(updateControls()));
  connect(m_date, SIGNAL(dateChanged(const QDate&)), this, SLOT(dateChanged()));
  connect(m_expiration, SIGNAL(dateChanged(const QDate&)), this, SLOT(updateControls()));
  connect(m_name, SIGNAL(textEdited(const QString&)), this, SLOT(updateControls()));
  connect(m_batch, SIGNAL(textEdited(const QString&)), this, SLOT(updateControls()));
  connect(m_refrigerated, SIGNAL(clicked(bool)), this, SLOT(updateControls()));
  connect(m_frozen, SIGNAL(clicked(bool)), this, SLOT(updateControls()));
  connect(m_room, SIGNAL(clicked(bool)), this, SLOT(updateControls()));
  connect(m_print, SIGNAL(clicked(bool)), this, SLOT(print()));
  connect(m_text, SIGNAL(textChanged()), this, SLOT(updateControls()));
  connect(m_tab, SIGNAL(currentChanged(int)), this, SLOT(updateControls()));
  connect(m_size, SIGNAL(valueChanged(int)), this, SLOT(updateControls()));
  connect(m_left, SIGNAL(clicked(bool)), this, SLOT(updateControls()));
  connect(m_center, SIGNAL(clicked(bool)), this, SLOT(updateControls()));
  connect(action, SIGNAL(triggered(bool)), this, SLOT(searchProduct()));
  connect(action2, SIGNAL(triggered(bool)), this, SLOT(viewProduct()));

  m_date->setDate(QDate::currentDate());
  m_expiration->setDate(QDate::currentDate());
  updateControls();
  m_printer.setLinguagem(s.m_lps.m_language == LabelPrinterSettings::Language::PPLB ? ImpressoraEtiquetas::Linguagem::PPLB : ImpressoraEtiquetas::Linguagem::ZPL);
  m_printer.setEndereco(s.m_lps.m_host, s.m_lps.m_port);
  m_previa->setLinguagem(s.m_lps.m_language == LabelPrinterSettings::Language::PPLB ? ImpressoraEtiquetas::Linguagem::PPLB : ImpressoraEtiquetas::Linguagem::ZPL);
  m_empresa = s.m_storeName;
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
  bool ok = false;
  if (m_tab->currentIndex() == 0)
  {
    ok = !m_product->text().isEmpty() && m_date->date() <= m_expiration->date() && !m_name->text().isEmpty();
    EtiquetaValidade e;
    getEtiqueta(e);
    m_previa->setModo(PreviaEtiqueta::Modo::Validade);
    m_previa->setEtiqueta(e);
  }
  else
  {
    ok = !m_text->toPlainText().isEmpty();
    EtiquetaTextoLivre e;
    e.tamanho = m_size->value();
    e.texto = m_text->toPlainText();
    e.copias = m_copies->value();
    e.alinhamento = m_left->isChecked() ? EtiquetaTextoLivre::Alinhamento::Esquerda : EtiquetaTextoLivre::Alinhamento::Centro;
    m_previa->setModo(PreviaEtiqueta::Modo::TextoLivre);
    m_previa->setTextoLivre(e);
  }
  m_print->setEnabled(ok);
}

void LabelPrinter::getEtiqueta(EtiquetaValidade& e)
{
  e.produto = m_product->text();
  if (m_refrigerated->isChecked())
    e.armazenamento = EtiquetaValidade::Armazenamento::Resfriado;
  else if (m_frozen->isChecked())
    e.armazenamento = EtiquetaValidade::Armazenamento::Congelado;
  if (m_room->isChecked())
    e.armazenamento = EtiquetaValidade::Armazenamento::Ambiente;
  e.manipulacao = m_date->date();
  e.validadeManual = m_expiration->date();
  // e.diasValidade = 60;                          // para mudar os dias
  e.lote = m_batch->text();
  e.responsavel = m_name->text();
  e.copias = m_copies->value();
  e.empresa = m_empresa;
}

void LabelPrinter::print()
{
  if (m_tab->currentIndex() == 0)
  {
    EtiquetaValidade e;
    getEtiqueta(e);
    m_printer.imprimir(e);
  }
  else if (m_tab->currentIndex() == 1)
  {
    EtiquetaTextoLivre e;
    e.tamanho = m_size->value();
    e.texto = m_text->toPlainText ();
    e.alinhamento = m_left->isChecked() ? EtiquetaTextoLivre::Alinhamento::Esquerda : EtiquetaTextoLivre::Alinhamento::Centro;
    e.copias = m_copies->value();
    m_printer.imprimir(e);
  }
}

void LabelPrinter::searchProduct()
{
  DatabaseSelector db(PRODUCT_LABEL_SQL_TABLE_NAME, false, this);
  db.getViewer()->setFixedFilter(PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_LBL " = TRUE");
  if (db.exec())
  {
    Id id = db.getViewer()->getFirstSelectedId();
    if (id.isValid())
    {
      Product o;
      o.m_id = id;
      QString error;
      if (o.SQL_select(error))
      {
        m_product->setText(o.name());
        m_date->setDate(QDate::currentDate());
        m_expiration->setDate(m_date->date().addDays(o.m_label.m_expiration - 1));
        switch (o.m_label.m_storage)
        {
          case ProductLabel::Storage::Refrigerated: m_refrigerated->setChecked(true); break;
          case ProductLabel::Storage::Frozen: m_frozen->setChecked(true); break;
          case ProductLabel::Storage::Room: m_room->setChecked(true); break;
        }
        dateChanged();
      }
    }
  }
}

void LabelPrinter::viewProduct()
{
  auto p = new ProductView;
  JItemViewDialog w(p);
  w.setWindowTitle(QObject::tr("Gerenciar Produtos"));
  w.setWindowIcon(QIcon(":/icons/res/item.png"));
  w.exec();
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

