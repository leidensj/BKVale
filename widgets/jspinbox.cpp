#include "jspinbox.h"
#include "tecladonumericovirtual.h"

JSpinBox::JSpinBox(bool enterAsTab,
                   QWidget* parent)
  : QSpinBox(parent)
  , m_enterAsTab(enterAsTab)
{
}

void JSpinBox::keyPressEvent(QKeyEvent *event)
{
  if (event->key() == Qt::Key_Enter || event->key() == Qt::Key_Return)
  {
    emit enterSignal();
    if (m_enterAsTab)
      focusNextChild();
  }
  else if (event->key() == Qt::Key_Down)
    focusNextChild();
  else if (event->key() == Qt::Key_Up)
    focusPreviousChild();
  else
    QSpinBox::keyPressEvent(event);
}

void JSpinBox::setValueBlockingSignals(int value)
{
  blockSignals(true);
  setValue(value);
  blockSignals(false);
}

void JSpinBox::mousePressEvent(QMouseEvent *event)
{
  if (event->button() == Qt::LeftButton)
    emit clickedSignal();
  QSpinBox::mousePressEvent(event);
}

void JSpinBox::setTouchscreenMode()
{
  setReadOnly(true);
  connect(this, &JSpinBox::clickedSignal, this, [this]()
             { TecladoNumericoVirtual tv;
               if (tv.exec())
                 {
                   setValue(tv.getText().toInt());
                 }
             });
}
