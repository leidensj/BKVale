#ifndef JSPINBOX_H
#define JSPINBOX_H

#include <QSpinBox>
#include <QKeyEvent>

class JSpinBox : public QSpinBox
{
  Q_OBJECT
public:
  JSpinBox(bool enterAsTab = true,
           QWidget* parent = nullptr);

public:
  void setValueBlockingSignals(int value);
  void setTouchscreenMode();

protected:
  void keyPressEvent(QKeyEvent *event);
  void mousePressEvent(QMouseEvent *event) override;

private:
  const bool m_enterAsTab;

signals:
  void enterSignal();
  void clickedSignal();
};

#endif // JSPINBOX_H
