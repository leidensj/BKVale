#pragma once

#include <QDialog>

class QLineEdit;

// Teclado virtual alfanumérico QWERTY (só maiúsculas) para tela touch.
// Usa as cores do sistema (funciona no tema claro e no escuro).
// Uso:
//     TecladoVirtual teclado(this);            // ou TecladoVirtual teclado(this, "texto inicial");
//     if (teclado.exec() == QDialog::Accepted)
//         QString texto = teclado.getText();
class TecladoVirtual : public QDialog
{
    Q_OBJECT
public:
    explicit TecladoVirtual(QWidget *parent = nullptr, const QString &textoInicial = QString());

    QString getText() const;

protected:
    void keyPressEvent(QKeyEvent *ev) override; // também aceita o teclado físico

private:
    void digitar(const QString &s);
    void apagar();

    QLineEdit *m_visor;
};
