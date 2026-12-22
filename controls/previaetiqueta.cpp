#include "previaetiqueta.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QStringList>
#include <algorithm>

PreviaEtiqueta::PreviaEtiqueta(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void PreviaEtiqueta::setModo(Modo m)
{
    m_modo = m;
    update();
}

void PreviaEtiqueta::setLinguagem(ImpressoraEtiquetas::Linguagem l)
{
    m_linguagem = l;
    update();
}

void PreviaEtiqueta::setEtiqueta(const EtiquetaValidade &e)
{
    m_validade = e;
    update();
}

void PreviaEtiqueta::setTextoLivre(const EtiquetaTextoLivre &t)
{
    m_textoLivre = t;
    update();
}

LayoutEtiqueta PreviaEtiqueta::layoutAtual() const
{
    return m_modo == Modo::Validade ? m_validade.layout() : m_textoLivre.layout();
}

void PreviaEtiqueta::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    p.fillRect(rect(), palette().window());

    const LayoutEtiqueta l = layoutAtual();
    // Encaixa a etiqueta no widget, mantendo a proporção
    const QRectF area = QRectF(rect()).adjusted(8, 8, -8, -8);
    const double esc = std::min(area.width() / l.largura, area.height() / l.altura);
    QRectF alvo(0, 0, l.largura * esc, l.altura * esc);
    alvo.moveCenter(area.center());

    p.fillRect(alvo.translated(2, 3), QColor(0, 0, 0, 40)); // sombra leve
    desenhar(p, alvo, l, m_linguagem);
}

void PreviaEtiqueta::desenhar(QPainter &p, const QRectF &alvo, const LayoutEtiqueta &l,
                              ImpressoraEtiquetas::Linguagem ling)
{
    const double W = l.largura, H = l.altura;
    p.save();
    // A partir daqui tudo é em pontos da impressora
    p.translate(alvo.topLeft());
    p.scale(alvo.width() / W, alvo.height() / H);
    const QRectF fundo(0, 0, W, H);
    p.fillRect(fundo, Qt::white);

    const bool pplb = (ling == ImpressoraEtiquetas::Linguagem::PPLB);
    // ZPL: parecida com a fonte 0 (sem serifa, negrito, um pouco condensada).
    // PPLB: letra de largura fixa, como as fontes internas da impressora.
    QFont fonte(pplb ? QStringLiteral("Consolas") : QStringLiteral("Arial"));
    fonte.setStyleHint(pplb ? QFont::TypeWriter : QFont::SansSerif);
    fonte.setFixedPitch(pplb);
    fonte.setBold(true);
    if (!pplb) fonte.setStretch(QFont::SemiCondensed);

    for (const auto &el : l.elementos) {
        if (el.tipo == ElementoEtiqueta::Tipo::Caixa) {
            p.fillRect(QRectF(el.x, el.y, el.largura, el.altura), Qt::black);
            continue;
        }
        fonte.setPixelSize(el.altura);
        if (pplb) {
            // Mantém a proporção normal da letra. Só estreita quando a letra da tela ficaria
            // mais larga que a da impressora (ex.: XXXG), para não "vazar" da etiqueta.
            fonte.setStretch(100);
            const double atual = QFontMetricsF(fonte).horizontalAdvance(QLatin1Char('M'));
            const double alvoLarg = ImpressoraEtiquetas::larguraCaracterePplb(el.altura);
            if (atual > alvoLarg && atual > 0)
                fonte.setStretch(std::clamp(int(std::lround(100.0 * alvoLarg / atual)), 1, 100));
        }
        p.setFont(fonte);
        p.setPen(el.reverso ? Qt::white : Qt::black);
        const QFontMetricsF fm(fonte);
        const double largura = el.largura > 0 ? el.largura : W - el.x;
        // No PPLB a impressora não tem acentos nem °: a prévia mostra igual
        QString textoEl = el.texto;
        if (pplb) {
            QStringList partes = textoEl.split('\n');
            for (QString &x : partes) x = ImpressoraEtiquetas::semAcentos(x);
            textoEl = partes.join('\n');
        }
        QStringList linhas{textoEl};
        if (el.largura > 0) {
            if (pplb) {
                const int maxChars = std::max(1, el.largura / ImpressoraEtiquetas::larguraCaracterePplb(el.altura));
                linhas = ImpressoraEtiquetas::quebrarLinhas(
                    textoEl, [&](const QString &t) { return t.size() <= maxChars; }, el.linhas, maxChars);
            } else {
                linhas = ImpressoraEtiquetas::quebrarLinhas(
                    textoEl, [&](const QString &t) { return fm.horizontalAdvance(t) <= largura; }, el.linhas);
            }
        }
        for (int i = 0; i < linhas.size(); ++i) {
            const QRectF r(el.x, el.y + i * (el.altura + 2), largura, el.altura);
            const QString linha = el.centralizado ? linhas[i].trimmed() : linhas[i];
            p.drawText(r, Qt::AlignVCenter | (el.centralizado ? Qt::AlignHCenter : Qt::AlignLeft), linha);
        }
    }
    p.setPen(QPen(QColor(150, 150, 150), 1.5));
    p.setBrush(Qt::NoBrush);
    p.drawRect(fundo);
    p.restore();
}
