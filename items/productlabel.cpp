#include "productlabel.h"

QString ProductLabel::st_StorageToString(const Storage s)
{
  switch (s)
  {
    case Storage::Refrigerated: return "Refrigerado";
    case Storage::Frozen: return "Congelado";
    case Storage::Room: return "Ambiente";
    default: return "";
  }
}

ProductLabel::ProductLabel()
{
  ProductLabel::clear();
}

void ProductLabel::clear(bool bClearId)
{
  if (bClearId)
    m_id.clear();
  m_labeled = false;
  m_storage = Storage::Refrigerated;
  m_expiration = 0;
  m_ownerId.clear();
}

bool ProductLabel::isValid() const
{
  return true;
}

bool ProductLabel::operator !=(const JItem& other) const
{
  const ProductLabel& another = dynamic_cast<const ProductLabel&>(other);
  return
      m_storage != another.m_storage ||
      m_expiration != another.m_expiration;
}

bool ProductLabel::operator ==(const JItem& other) const
{
  return !(*this != other);
}

bool ProductLabel::SQL_insert_proc(QSqlQuery& query) const
{
  QString q = "INSERT INTO " PRODUCT_LABEL_SQL_TABLE_NAME " ("
                PRODUCT_LABEL_SQL_COL_OID ","
                PRODUCT_LABEL_SQL_COL_LBL ","
                PRODUCT_LABEL_SQL_COL_STO ","
                PRODUCT_LABEL_SQL_COL_EXP
                ") VALUES ("
                "(:_v01),"
                "(:_v02),"
                "(:_v03),"
                "(:_v04))";
  query.prepare(q);
  query.bindValue(":_v01", m_ownerId.get());
  query.bindValue(":_v02", m_labeled);
  query.bindValue(":_v03", (int)m_storage);
  query.bindValue(":_v04", m_expiration);
  bool ok = query.exec();

  if (ok)
    m_id.set(query.lastInsertId().toLongLong());
  return ok;
}

bool ProductLabel::SQL_select_by_owner_id_proc(QSqlQuery& query, Id ownerId, ProductLabel& o, QString& error)
{
  error.clear();
  o.clear();
  query.prepare("SELECT "
                 SQL_COLID ","
                 PRODUCT_LABEL_SQL_COL_LBL ","
                 PRODUCT_LABEL_SQL_COL_STO ","
                 PRODUCT_LABEL_SQL_COL_EXP
                 " FROM " PRODUCT_LABEL_SQL_TABLE_NAME
                 " WHERE " PRODUCT_LABEL_SQL_COL_OID " = (:_v01)");
  query.bindValue(":_v01", ownerId.get());
  bool ok = query.exec();
  if (ok && query.next())
  {
    o.m_ownerId = ownerId;
    o.m_id.set(query.value(0).toLongLong());
    o.m_labeled = query.value(1).toBool();
    o.m_storage = (Storage)query.value(2).toInt();
    o.m_expiration = query.value(3).toInt();
  }

  return ok;
}

bool ProductLabel::SQL_select_proc(QSqlQuery& query, QString& error)
{
  error.clear();
  query.prepare("SELECT "
                 PRODUCT_LABEL_SQL_COL_OID ","
                 PRODUCT_LABEL_SQL_COL_LBL ","
                 PRODUCT_LABEL_SQL_COL_STO ","
                 PRODUCT_LABEL_SQL_COL_EXP
                 " FROM " PRODUCT_LABEL_SQL_TABLE_NAME
                 " WHERE " SQL_COLID " = (:_v00)");
  query.bindValue(":_v00", m_id.get());
  bool ok = query.exec();
  if (ok && query.next())
  {
    m_ownerId.set(query.value(0).toLongLong());
    m_labeled = query.value(1).toBool();
    m_storage = (Storage)query.value(2).toInt();
    m_expiration = query.value(3).toInt();
  }
  else
  {
    error = "Etiqueta não encontrada.";
    ok = false;
  }

  return ok;
}

bool ProductLabel::SQL_remove_by_owner_id_proc(QSqlQuery& query, Id ownerId)
{
  query.prepare("DELETE FROM " PRODUCT_LABEL_SQL_TABLE_NAME
                 " WHERE " PRODUCT_LABEL_SQL_COL_OID " = (:_v01)");
  query.bindValue(":_v01", ownerId.get());
  return query.exec();
}
