#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QUuid>
#include <QVariant>

template<class Visitor>
bool readCatalog(const QString &path, const QString &statement, Visitor visit)
{
    const QString connection = QUuid::createUuid().toString();
    bool ok = false;
    {
        auto db = QSqlDatabase::addDatabase("QSQLITE", connection);
        db.setDatabaseName(path);
        db.setConnectOptions("QSQLITE_OPEN_READONLY");
        if (db.open()) {
            QSqlQuery query(db);
            query.setForwardOnly(true);
            if (query.exec(statement)) {
                while (query.next()) visit(query);
                ok = !query.lastError().isValid();
            }
        }
    }
    QSqlDatabase::removeDatabase(connection);
    return ok;
}
