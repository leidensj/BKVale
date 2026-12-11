#include "previaetiqueta.h"

#include <QDialogButtonBox>
#include <QFontMetricsF>
#include <QPainter>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>
#include <algorithm>

namespace {
// Quebra o texto como o ^FB do ZPL: por palavras, até 'maxLinhas'
QStringList quebrar(const QString &texto, const QFontMetricsF &fm, double largura, int maxLinhas)
{
    QStringList linhas;
    QString atual;
    for (const QString &w : texto.split(' ', Qt::SkipEmptyParts)) {
        const QString t = atual.isEmpty() ? w : atual + ' ' + w;
        if (fm.horizontalAdvance(t) <= largura || atual.isEmpty()) atual = t;
        else { linhas << atual; atual = w; }
    }
    if (!atual.isEmpty()) linhas << atual;
    return linhas.mid(0, maxLinhas);
}

// Desenha a etiqueta dentro de 'alvo' a partir de EtiquetaValidade::elementos()
void desenhar(QPainter &p, const QRectF &alvo, const EtiquetaValidade &e)
{
    const double W = EtiquetaValidade::larguraPontos, H = EtiquetaValidade::alturaPontos;
    p.save();
    // A partir daqui tudo é em pontos da impressora (560 x 320)
    p.translate(alvo.topLeft());
    p.scale(alvo.width() / W, alvo.height() / H);
    const QRectF fundo(0, 0, W, H);
    p.fillRect(fundo, Qt::white);

    // Parecida com a fonte 0 do ZPL (sem serifa, negrito, um pouco condensada)
    QFont fonte(QStringLiteral("Arial"));
    fonte.setStyleHint(QFont::SansSerif);
    fonte.setBold(true);
    fonte.setStretch(QFont::SemiCondensed);

    for (const auto &el : e.elementos()) {
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa) {
            p.fillRect(QRectF(el.x, el.y, el.largura, el.altura), Qt::black);
            continue;
        }
        fonte.setPixelSize(el.altura);
        p.setFont(fonte);
        p.setPen(el.reverso ? Qt::white : Qt::black);
        const QFontMetricsF fm(fonte);
        const double largura = el.largura > 0 ? el.largura : W - el.x;
        const QStringList linhas = el.largura > 0 ? quebrar(el.texto, fm, largura, el.linhas)
                                                  : QStringList{el.texto};
        for (int i = 0; i < linhas.size(); ++i) {
            const QRectF r(el.x, el.y + i * (el.altura + 2), largura, el.altura);
            p.drawText(r, Qt::AlignVCenter | (el.centralizado ? Qt::AlignHCenter : Qt::AlignLeft), linhas[i]);
        }
    }
    p.setPen(QPen(QColor(150, 150, 150), 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRect(fundo);
    p.restore();
}
}

// ---------- Widget interno que desenha ----------
class PreviaEtiqueta::Area : public QWidget
{
public:
    explicit Area(QWidget *parent) : QWidget(parent)
    {
        setMinimumSize(280, 160);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    QSize sizeHint() const override { return {576, 336}; }

    EtiquetaValidade etiqueta;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);
        p.fillRect(rect(), palette().window());

        // Encaixa 70x40 na área, mantendo a proporção
        const double W = EtiquetaValidade::larguraPontos, H = EtiquetaValidade::alturaPontos;
        const QRectF area = QRectF(rect()).adjusted(8, 8, -8, -8);
        const double esc = std::min(area.width() / W, area.height() / H);
        QRectF alvo(0, 0, W * esc, H * esc);
        alvo.moveCenter(area.center());

        p.fillRect(alvo.translated(2, 3), QColor(0, 0, 0, 40)); // sombra leve
        desenhar(p, alvo, etiqueta);
    }
};

// ---------- PreviaEtiqueta (QDialog) ----------
PreviaEtiqueta::PreviaEtiqueta(QWidget *parent)
  : QFrame(parent), m_area(new Area(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(m_area, 1);
}

PreviaEtiqueta::~PreviaEtiqueta() = default;

void PreviaEtiqueta::setEtiqueta(const EtiquetaValidade &e)
{
    m_area->etiqueta = e;
    m_area->update(); // redesenha (se a janela estiver aberta, atualiza na hora)
}
