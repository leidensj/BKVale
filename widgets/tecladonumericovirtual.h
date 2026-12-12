#pragma once

#include <QDialog>

class QLineEdit;

// Teclado virtual numérico para tela touch.
// Usa as cores do sistema (funciona no tema claro e no escuro).
// Uso:
//     TecladoNumericoVirtual teclado(this);        // ou TecladoNumericoVirtual teclado(this, "10");
//     if (teclado.exec() == QDialog::Accepted)
//         QString texto = teclado.getText();      // ex.: teclado.getText().toInt()
class TecladoNumericoVirtual : public QDialog
{
    Q_OBJECT
public:
    explicit TecladoNumericoVirtual(QWidget *parent = nullptr, const QString &textoInicial = QString());

    QString getText() const;

protected:
    void keyPressEvent(QKeyEvent *ev) override; // também aceita o teclado físico

private:
    void digitar(const QString &s);
    void apagar();

    QLineEdit *m_visor;
};
