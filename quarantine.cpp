#include "quarantine.h"
#include <QFile>
#include <QDir>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>
#include <QUuid>
#include <QVariant>

class QuarantineConnection {
    QString name = QUuid::createUuid().toString();
public:
    QSqlDatabase db;
    explicit QuarantineConnection(const QString &folder)
        : db(QSqlDatabase::addDatabase("QSQLITE",name))
    {
        db.setDatabaseName(QDir(folder).absoluteFilePath("../ProgramFiles/phoenix.sqlite"));
        db.open();
    }
    ~QuarantineConnection()
    {
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(name);
    }
};

QString quarantineFile(const QString &folder, const QString &original)
{
    QuarantineConnection connection(folder);
    auto &db = connection.db;
    const QString stored = QUuid::createUuid().toString(QUuid::WithoutBraces) + ".quarantine";
    QSqlQuery record(db);
    record.prepare("INSERT INTO quarantine(stored, original) VALUES (?, ?)");
    record.addBindValue(stored);
    record.addBindValue(original);
    if (!record.exec())
        return {};
    if (QFile::rename(original, QDir(folder).filePath(stored)))
        return stored;
    record.prepare("DELETE FROM quarantine WHERE stored = ?");
    record.addBindValue(stored);
    record.exec();
    return {};
}

QString originalLocation(const QString &folder, const QString &stored)
{
    QuarantineConnection connection(folder);
    QSqlQuery query(connection.db);
    query.prepare("SELECT original FROM quarantine WHERE stored = ?");
    query.addBindValue(stored);
    if (query.exec() && query.next())
        return query.value(0).toString();
    return {};
}
