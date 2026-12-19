#include "previaetiqueta.h"

#include <QFontMetricsF>
#include <QPainter>
#include <QStringList>
#include <algorithm>

namespace {
// Quebra o texto como o ^FB do ZPL: por palavras, até 'maxLinhas'. "\n" força nova linha.
// 'cabe' diz se um trecho cabe na linha (por medida da fonte no ZPL, por nº de letras no PPLB)
// maxChars > 0 (PPLB): palavra maior que a linha é cortada, igual ao gerarPplb().
template <typename Cabe>
QStringList quebrar(const QString &texto, Cabe cabe, int maxLinhas, int maxChars = 0)
{
    QStringList linhas;
    for (const QString &paragrafo : texto.split('\n')) {
        QString atual;
        for (QString w : paragrafo.split(' ', Qt::SkipEmptyParts)) {
            while (maxChars > 0 && w.size() > maxChars) {
                if (!atual.isEmpty()) { linhas << atual; atual.clear(); }
                linhas << w.left(maxChars);
                w = w.mid(maxChars);
            }
            const QString t = atual.isEmpty() ? w : atual + ' ' + w;
            if (cabe(t) || atual.isEmpty()) atual = t;
            else { linhas << atual; atual = w; }
        }
        linhas << atual;
    }
    // Sem "\n" e texto de uma linha só: tira a linha vazia que sobra
    while (linhas.size() > 1 && linhas.last().isEmpty() && !texto.endsWith('\n')) linhas.removeLast();
    return linhas.mid(0, maxLinhas);
}
}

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
                linhas = quebrar(textoEl, [&](const QString &t) { return t.size() <= maxChars; }, el.linhas, maxChars);
            } else {
                linhas = quebrar(textoEl, [&](const QString &t) { return fm.horizontalAdvance(t) <= largura; }, el.linhas);
            }
        }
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
