#ifndef PRODUCTLABELMODEL_H
#define PRODUCTLABELMODEL_H

#include "jmodel.h"

class ProductLabelModel : public JModel
{
public:
  ProductLabelModel(QObject *parent);
  QString getStrQuery();
  void select(QHeaderView* header);
  QVariant data(const QModelIndex &idx, int role) const;
};

#endif // PRODUCTLABELMODEL_H
