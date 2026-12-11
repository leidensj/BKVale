#include "productlabelmodel.h"

ProductLabelModel::ProductLabelModel(QObject *parent)
  : JModel(parent)
{

}

QString ProductLabelModel::getStrQuery()
{
  QString strQuery("SELECT "
                   PRODUCT_SQL_TABLE_NAME "." SQL_COLID ","
                   PRODUCT_SQL_TABLE_NAME "." PRODUCT_SQL_COL_NAM ","
                   PRODUCT_SQL_TABLE_NAME "." PRODUCT_SQL_COL_UNI ","
                   CATEGORY_SQL_TABLE_NAME "." CATEGORY_SQL_COL_NAM ","
                   IMAGE_SQL_TABLE_NAME "." IMAGE_SQL_COL_IMA ","
                   PRODUCT_LABEL_SQL_TABLE_NAME "." PRODUCT_LABEL_SQL_COL_LBL
                   " FROM "
                   PRODUCT_SQL_TABLE_NAME
                   " LEFT OUTER JOIN "
                   CATEGORY_SQL_TABLE_NAME
                   " ON "
                   PRODUCT_SQL_TABLE_NAME "." PRODUCT_SQL_COL_CID
                   " = "
                   CATEGORY_SQL_TABLE_NAME "." SQL_COLID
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
  setHeaderData(2, Qt::Horizontal, tr("Unidade"));
  setHeaderData(3, Qt::Horizontal, tr("Categoria"));
  setHeaderData(4, Qt::Horizontal, tr("Imagem"));
  if (header != nullptr && header->count() == 6)
  {
    header->hideSection(0);
    header->setSectionResizeMode(1, QHeaderView::ResizeMode::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeMode::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeMode::Stretch);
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
      QPixmap px(QSize(32, 32));
      px.loadFromData(QSqlQueryModel::data(createIndex(idx.row(), 4), Qt::EditRole).toByteArray());
      value = QVariant::fromValue(QIcon(px));
    }
  }
  return value;
}
