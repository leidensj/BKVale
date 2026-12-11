#pragma once

#include "etiquetavalidade.h"
#include <QFrame>

// Janela de pré-visualização da etiqueta 70x40, com o mesmo layout do ZPL.
// Uso:
//     PreviaEtiqueta previa(this);
//     previa.setEtiqueta(etiqueta);   // exibe ou atualiza
//     previa.exec();
class PreviaEtiqueta : public QFrame
{
    Q_OBJECT
public:
    explicit PreviaEtiqueta(QWidget *parent = nullptr);
    ~PreviaEtiqueta() override;

    void setEtiqueta(const EtiquetaValidade &e);

private:
    class Area;      // widget interno que desenha a etiqueta
    Area *m_area;
};
