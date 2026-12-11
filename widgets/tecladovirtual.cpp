#include "tecladovirtual.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int TAM_TECLA = 72;            // tamanho mínimo da tecla em pixels (bom para o dedo)
constexpr double TAM_FONTE = 1.8;        // fonte das teclas = fonte do sistema x 1,8
constexpr double TAM_FONTE_VISOR = 2.2;  // fonte do visor
}

TecladoVirtual::TecladoVirtual(QWidget *parent, const QString &textoInicial) : QDialog(parent)
{
    setWindowTitle(tr("Digite o texto"));

    // Sem cores fixas: só aumenta o tamanho da fonte padrão do sistema
    QFont fonteTecla = font();
    fonteTecla.setPointSizeF(fonteTecla.pointSizeF() * TAM_FONTE);
    fonteTecla.setBold(true);
    QFont fonteVisor = font();
    fonteVisor.setPointSizeF(fonteVisor.pointSizeF() * TAM_FONTE_VISOR);

    m_visor = new QLineEdit(textoInicial.toUpper(), this);
    m_visor->setReadOnly(true);
    m_visor->setFocusPolicy(Qt::NoFocus);
    m_visor->setFont(fonteVisor);
    m_visor->setMinimumHeight(TAM_TECLA);

    auto novaTecla = [this, fonteTecla](const QString &texto) {
        auto *b = new QPushButton(texto, this);
        b->setFont(fonteTecla);
        b->setMinimumSize(TAM_TECLA, TAM_TECLA);
        b->setFocusPolicy(Qt::NoFocus);   // o foco fica no diálogo
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        return b;
    };

    // Grade de 10 colunas
    auto *grade = new QGridLayout;
    grade->setSpacing(6);
    auto linha = [&](int lin, const QString &teclas) {
        int col = 0;
        for (QChar c : teclas) {
            auto *b = novaTecla(QString(c));
            connect(b, &QPushButton::clicked, this, [this, c] { digitar(QString(c)); });
            grade->addWidget(b, lin, col++);
        }
        return col;
    };

    // Linha 1: números
    linha(0, QStringLiteral("1234567890"));
    // Linha 2: Q a P
    linha(1, QStringLiteral("QWERTYUIOP"));
    // Linha 3: A a L + apagar
    int col = linha(2, QStringLiteral("ASDFGHJKL"));
    auto *apaga = novaTecla(QStringLiteral("⌫"));
    apaga->setAutoRepeat(true);                 // segurando, continua apagando
    connect(apaga, &QPushButton::clicked, this, &TecladoVirtual::apagar);
    grade->addWidget(apaga, 2, col);
    // Linha 4: Z a M + limpar
    col = linha(3, QStringLiteral("ZXCVBNM"));
    auto *limpar = novaTecla(tr("Limpar"));
    connect(limpar, &QPushButton::clicked, m_visor, &QLineEdit::clear);
    grade->addWidget(limpar, 3, col, 1, 10 - col);

    // Linha 5: Cancelar, Espaço, OK
    auto *cancelar = novaTecla(tr("Cancelar"));
    auto *espaco = novaTecla(tr("Espaço"));
    auto *ok = novaTecla(tr("OK"));
    ok->setDefault(true);
    connect(cancelar, &QPushButton::clicked, this, &QDialog::reject);
    connect(espaco, &QPushButton::clicked, this, [this] { digitar(QStringLiteral(" ")); });
    connect(ok, &QPushButton::clicked, this, &QDialog::accept);
    auto *rodape = new QHBoxLayout;
    rodape->setSpacing(6);
    rodape->addWidget(cancelar, 2);
    rodape->addWidget(espaco, 5);
    rodape->addWidget(ok, 2);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_visor);
    layout->addLayout(grade, 4);
    layout->addLayout(rodape, 1);

    resize(1000, 560);
}

QString TecladoVirtual::getText() const
{
    return m_visor->text();
}

void TecladoVirtual::digitar(const QString &s)
{
    m_visor->setText(m_visor->text() + s.toUpper()); // sempre maiúsculas
}

void TecladoVirtual::apagar()
{
    QString t = m_visor->text();
    t.chop(1);
    m_visor->setText(t);
}

void TecladoVirtual::keyPressEvent(QKeyEvent *ev)
{
    switch (ev->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: accept(); return;
    case Qt::Key_Escape: reject(); return;
    case Qt::Key_Backspace: apagar(); return;
    default: break;
    }
    // Teclado físico: aceita só o que existe na tela (A-Z, 0-9 e espaço)
    const QString t = ev->text().toUpper();
    if (t.size() == 1) {
        const QChar c = t.at(0);
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ') {
            digitar(t);
            return;
        }
    }
    QDialog::keyPressEvent(ev);
}
