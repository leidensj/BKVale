#pragma once

#include "etiquetavalidade.h"
#include <QWidget>

class QPainter;

// Pré-visualização da etiqueta, para colocar dentro de qualquer janela (é um QWidget).
// Mostra o mesmo layout que vai para a impressora, nos dois modos:
//   - Validade:   setEtiqueta(EtiquetaValidade)
//   - TextoLivre: setTextoLivre(EtiquetaTextoLivre)
// setModo() alterna qual dos dois aparece. Cada set* já redesenha na hora.
class PreviaEtiqueta : public QWidget
{
    Q_OBJECT
public:
    enum class Modo { Validade, TextoLivre };

    explicit PreviaEtiqueta(QWidget *parent = nullptr);

    void setModo(Modo m);
    Modo modo() const { return m_modo; }

    // Linguagem da impressora: no PPLB a prévia usa letra de largura fixa e
    // quebra as linhas igual à impressora. Padrão: ZPL.
    void setLinguagem(ImpressoraEtiquetas::Linguagem l);

    void setEtiqueta(const EtiquetaValidade &e);      // dados do modo Validade
    void setTextoLivre(const EtiquetaTextoLivre &t);  // dados do modo Texto livre

    // Layout que está sendo mostrado (o mesmo que deve ir para a impressora)
    LayoutEtiqueta layoutAtual() const;

    // Desenha um layout dentro de 'alvo' (útil para gerar imagens)
    static void desenhar(QPainter &p, const QRectF &alvo, const LayoutEtiqueta &l,
                         ImpressoraEtiquetas::Linguagem ling = ImpressoraEtiquetas::Linguagem::ZPL);

    QSize sizeHint() const override { return {576, 416}; }
    QSize minimumSizeHint() const override { return {200, 140}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    Modo m_modo = Modo::Validade;
    ImpressoraEtiquetas::Linguagem m_linguagem = ImpressoraEtiquetas::Linguagem::ZPL;
    EtiquetaValidade m_validade;
    EtiquetaTextoLivre m_textoLivre;
};
