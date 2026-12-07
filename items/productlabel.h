#ifndef PRODUCTLABEL_H
#define PRODUCTLABEL_H

#include "jsubitemsql.h"

struct ProductLabel : public JSubItemSQL
{
  enum class Storage
  {
    Refrigerated,
    Frozen,
    Room
  };

  ProductLabel();
  void clear(bool bClearId = true);
  bool isValid() const;
  bool operator !=(const JItem& other) const;
  bool operator ==(const JItem& other) const;

  bool SQL_insert_proc(QSqlQuery& query) const;
  bool SQL_select_proc(QSqlQuery& query, QString& error);

  static bool SQL_select_by_owner_id_proc(QSqlQuery& query, Id ownerId, ProductLabel& o, QString& error);
  static bool SQL_remove_by_owner_id_proc(QSqlQuery& query, Id ownerId);

  static QString st_StorageToString(const Storage s);

  bool m_labeled;
  int m_expiration;
  Storage m_storage;
};


#endif // PRODUCTLABEL_H
