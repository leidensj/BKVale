#include "tecladonumericovirtual.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int TAM_TECLA = 90;            // tamanho mínimo da tecla em pixels (bom para o dedo)
constexpr double TAM_FONTE = 2.2;        // fonte das teclas = fonte do sistema x 2,2
constexpr double TAM_FONTE_VISOR = 2.4;  // fonte do visor
}

TecladoNumericoVirtual::TecladoNumericoVirtual(QWidget *parent, const QString &textoInicial)
    : QDialog(parent)
{
    setWindowTitle(tr("Digite o número"));

    // Sem cores fixas: só aumenta o tamanho da fonte padrão do sistema
    QFont fonteTecla = font();
    fonteTecla.setPointSizeF(fonteTecla.pointSizeF() * TAM_FONTE);
    fonteTecla.setBold(true);
    QFont fonteVisor = font();
    fonteVisor.setPointSizeF(fonteVisor.pointSizeF() * TAM_FONTE_VISOR);

    m_visor = new QLineEdit(textoInicial, this);
    m_visor->setReadOnly(true);
    m_visor->setFocusPolicy(Qt::NoFocus);
    m_visor->setFont(fonteVisor);
    m_visor->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_visor->setMinimumHeight(TAM_TECLA * 3 / 4);

    auto novaTecla = [this, fonteTecla](const QString &texto) {
        auto *b = new QPushButton(texto, this);
        b->setFont(fonteTecla);
        b->setMinimumSize(TAM_TECLA, TAM_TECLA);
        b->setFocusPolicy(Qt::NoFocus);   // o foco fica no diálogo
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        return b;
    };

    // Linhas 1 a 3: 7 8 9 / 4 5 6 / 1 2 3
    auto *grade = new QGridLayout;
    grade->setSpacing(6);
    const QString linhas[] = {QStringLiteral("789"), QStringLiteral("456"), QStringLiteral("123")};
    for (int lin = 0; lin < 3; ++lin)
        for (int col = 0; col < 3; ++col) {
            const QString d(linhas[lin].at(col));
            auto *b = novaTecla(d);
            connect(b, &QPushButton::clicked, this, [this, d] { digitar(d); });
            grade->addWidget(b, lin, col);
        }

    // Linha 4: 0 (largo) e apagar
    auto *zero = novaTecla(QStringLiteral("0"));
    connect(zero, &QPushButton::clicked, this, [this] { digitar(QStringLiteral("0")); });
    grade->addWidget(zero, 3, 0, 1, 2);
    auto *apaga = novaTecla(QStringLiteral("⌫"));
    apaga->setAutoRepeat(true);                 // segurando, continua apagando
    connect(apaga, &QPushButton::clicked, this, &TecladoNumericoVirtual::apagar);
    grade->addWidget(apaga, 3, 2);

    // Linha 5: Cancelar e OK
    auto *cancelar = novaTecla(tr("Cancelar"));
    auto *ok = novaTecla(tr("OK"));
    ok->setDefault(true);
    connect(cancelar, &QPushButton::clicked, this, &QDialog::reject);
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    auto *rodape = new QHBoxLayout;
    rodape->setSpacing(6);
    rodape->addWidget(cancelar);
    rodape->addWidget(ok);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_visor);
    layout->addLayout(grade, 4);
    layout->addLayout(rodape, 1);

    resize(420, 620);
}

QString TecladoNumericoVirtual::getText() const
{
    return m_visor->text();
}

void TecladoNumericoVirtual::digitar(const QString &s)
{
    m_visor->setText(m_visor->text() + s);
}

void TecladoNumericoVirtual::apagar()
{
    QString t = m_visor->text();
    t.chop(1);
    m_visor->setText(t);
}

void TecladoNumericoVirtual::keyPressEvent(QKeyEvent *ev)
{
    switch (ev->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: accept(); return;
    case Qt::Key_Escape: reject(); return;
    case Qt::Key_Backspace: apagar(); return;
    default: break;
    }
    // Teclado físico: aceita só 0-9
    const QString t = ev->text();
    if (t.size() == 1 && t.at(0) >= '0' && t.at(0) <= '9') {
        digitar(t);
        return;
    }
    QDialog::keyPressEvent(ev);
}
