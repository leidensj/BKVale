#ifndef PRODUCTLABELWIDGET_H
#define PRODUCTLABELWIDGET_H

#include <QGroupBox>
#include "items/productlabel.h"

class JSpinBox;
class QRadioButton;

class ProductLabelWidget : public QGroupBox
{
  Q_OBJECT
public:
  explicit ProductLabelWidget (QWidget *parent = nullptr);
  void set(const ProductLabel& o);
  void get(ProductLabel& o);

private:
  QRadioButton* m_refrigerated;
  QRadioButton* m_frozen;
  QRadioButton* m_room;
  JSpinBox* m_expiration;
};

#endif // PRODUCTLABELWIDGET_H
