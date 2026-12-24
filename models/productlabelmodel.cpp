#include "productlabelmodel.h"
#include "items/productlabel.h"

ProductLabelModel::ProductLabelModel(QObject *parent)
  : JModel(parent)
{

}

QString ProductLabelModel::getStrQuery()
{
  QString strQuery("SELECT "
                   PRODUCT_SQL_TABLE_NAME "." SQL_COLID ","
                   PRODUCT_SQL_TABLE_NAME "." PRODUCT_SQL_COL_NAM ","
                   PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_STO ","
                   PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_EXP ","
                    PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_LBL ","
                    IMAGE_SQL_TABLE_NAME "." IMAGE_SQL_COL_IMA
                   " FROM "
                   PRODUCT_SQL_TABLE_NAME
                    " LEFT OUTER JOIN "
                    IMAGE_SQL_TABLE_NAME
                    " ON "
                    IMAGE_SQL_TABLE_NAME "." SQL_COLID
                    " = "
                    PRODUCT_SQL_TABLE_NAME "." PRODUCT_SQL_COL_IID
                    " LEFT OUTER JOIN "
                    PRODUCT_LABEL_SQL_TABLE_NAME
                    " ON "
                    PRODUCT_SQL_TABLE_NAME "." SQL_COLID
                    " = "
                    PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_OID);
  return strQuery;
}

void ProductLabelModel::select(QHeaderView* header)
{
  JModel::select("");
  setHeaderData(0, Qt::Horizontal, tr("ID"));
  setHeaderData(1, Qt::Horizontal, tr("Nome"));
  setHeaderData(2, Qt::Horizontal, tr("Armazenamento"));
  setHeaderData(3, Qt::Horizontal, tr("Validade (dias)"));
  setHeaderData(4, Qt::Horizontal, tr("Etiqueta"));
  setHeaderData(5, Qt::Horizontal, tr("Imagem"));
  if (header != nullptr && header->count() == 6)
  {
    header->hideSection(0);
    header->setSectionResizeMode(1, QHeaderView::ResizeMode::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeMode::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeMode::ResizeToContents);
    header->hideSection(4);
    header->hideSection(5);
  }
}

QVariant ProductLabelModel::data(const QModelIndex &idx, int role) const
{
  QVariant value = QSqlQueryModel::data(idx, role);
  if (role == Qt::DecorationRole)
  {
    if (idx.column() == 1)
    {
      QPixmap px;
      px.loadFromData(QSqlQueryModel::data(createIndex(idx.row(), 5), Qt::EditRole).toByteArray());
      value = QVariant::fromValue(QIcon(px));
    }
  }
  else if (role == Qt::DisplayRole)
  {
    if (idx.column () == 2)
      value = ProductLabel::st_StorageToString((ProductLabel::Storage)value.toInt());
  }
  return value;
}
