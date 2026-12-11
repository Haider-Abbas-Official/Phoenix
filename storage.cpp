#include "storage.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <windows.h>
#include <wincrypt.h>

#include <QSqlError>
#include <QFile>
#include <QUuid>

static QString startupError;
QString Storage::errorMessage() { return startupError; }

bool Storage::open(const QString &location)
{
    startupError.clear();
    if (!QSqlDatabase::isDriverAvailable("QSQLITE")) {
        startupError = "Qt's SQLite driver is missing. Restore sqldrivers/qsqlite.dll from the app package.";
        return false;
    }
    auto db = QSqlDatabase::contains() ? QSqlDatabase::database() : QSqlDatabase::addDatabase("QSQLITE");
    QDir dir(location.isEmpty() ? QCoreApplication::applicationDirPath() : location);
    const QString path = dir.filePath("ProgramFiles/phoenix.sqlite");
    if (!dir.mkpath("ProgramFiles")) { startupError = "Cannot create " + QFileInfo(path).absolutePath(); return false; }
    db.setDatabaseName(path);
    if (!db.open()) { startupError = path + "\n" + db.lastError().text(); return false; }
    bool damaged = false;
    {
        QSqlQuery check(db);
        if (check.exec("PRAGMA quick_check") && check.next()) damaged = check.value(0).toString()!="ok";
        else {
            int code = check.lastError().nativeErrorCode().toInt() & 255;
            damaged = code==11 || code==26;
            if (!damaged) { startupError = path+"\n"+check.lastError().text(); return false; }
        }
    }
    if (damaged) {
        db.close();
        QString suffix = ".damaged-"+QUuid::createUuid().toString(QUuid::WithoutBraces);
        QStringList moved;
        for (auto side : {QString("-wal"),QString("-shm"),QString("-journal"),QString()}) {
            QString file = path+side;
            if (!QFile::exists(file)) continue;
            if (!QFile::rename(file,file+suffix)) {
                for (const auto &previous : moved) QFile::rename(previous+suffix,previous);
                startupError = "Could not preserve damaged database file: "+file;
                return false;
            }
            moved.prepend(file);
        }
        if (!db.open()) { startupError = db.lastError().text(); return false; }
        startupError = "Recovered a damaged database. Original saved at "+path+suffix;
    }
    QSqlQuery schema(db);
    if (schema.exec("CREATE TABLE IF NOT EXISTS preferences (name TEXT PRIMARY KEY, value BLOB NOT NULL)")) return true;
    startupError = path+"\n"+schema.lastError().text();
    return false;
}

QVariant Storage::value(const QString &key)
{
    QSqlQuery q;
    q.prepare("SELECT value FROM preferences WHERE name=?");
    q.addBindValue(key);
    return q.exec() && q.next() ? q.value(0) : QVariant();
}

bool Storage::save(const QString &key, const QVariant &value)
{
    QSqlQuery q;
    q.prepare("INSERT OR REPLACE INTO preferences(name,value) VALUES(?,?)");
    q.addBindValue(key);
    q.addBindValue(value);
    return q.exec();
}

bool Storage::reset()
{
    QSqlQuery q;
    auto db = QSqlDatabase::database();
    if (!db.transaction()) return false;
    if (q.exec("DELETE FROM credentials") && q.exec("DELETE FROM dns_presets") && q.exec("DELETE FROM preferences") && q.exec("DELETE FROM activity") &&
        q.exec("DELETE FROM quarantine") && db.commit()) return true;
    db.rollback();
    return false;
}

static QByteArray transform(const QByteArray &input, const QByteArray &key, bool encrypt)
{
    DATA_BLOB in{DWORD(input.size()), (BYTE*)input.constData()};
    DATA_BLOB entropy{DWORD(key.size()), (BYTE*)key.constData()}, out{};
    BOOL ok = encrypt ? CryptProtectData(&in, L"Phoenix vault", &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out)
                      : CryptUnprotectData(&in, nullptr, &entropy, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out);
    if (!ok) return {};
    QByteArray data(reinterpret_cast<const char*>(out.pbData), out.cbData);
    SecureZeroMemory(out.pbData, out.cbData);
    LocalFree(out.pbData);
    return data;
}

QByteArray Storage::protect(const QByteArray &plain, const QByteArray &key) { return transform(plain,key,true); }
QByteArray Storage::unlock(const QByteArray &cipher, const QByteArray &key) { return transform(cipher,key,false); }
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDateTime>

void Storage::log(const QString &message)
{
    QSqlQuery q;
    q.prepare("INSERT INTO activity(message) VALUES(?)");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate)+" "+message);
    q.exec();
}
void Storage::clearLogs() { QSqlQuery().exec("DELETE FROM activity"); }
QStringList Storage::logs()
{
    QStringList result;
    QSqlQuery q("SELECT message FROM activity ORDER BY rowid");
    while (q.next()) result.append(q.value(0).toString());
    return result;
}
bool Storage::importLegacy()
{
    if (value("imported").isValid()) return true;
    auto db = QSqlDatabase::database();
    if (!db.transaction()) return false;
    QDir dir(QFileInfo(db.databaseName()).absolutePath());
    auto import = [&] {
        QSqlQuery q;
        if (!q.exec("CREATE TABLE IF NOT EXISTS credentials(id INTEGER PRIMARY KEY, sealed BLOB NOT NULL)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS dns_presets(name TEXT, primary_dns TEXT, secondary_dns TEXT, description TEXT)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS activity(message TEXT NOT NULL)") ||
            !q.exec("CREATE TABLE IF NOT EXISTS quarantine(stored TEXT PRIMARY KEY,original TEXT NOT NULL)")) return false;
        QFile logs(dir.filePath("Logs.txt"));
        if (logs.exists()) {
            if (!logs.open(QIODevice::ReadOnly)) return false;
            while (!logs.atEnd()) {
                q.prepare("INSERT INTO activity(message) VALUES(?)");
                q.addBindValue(QString::fromUtf8(logs.readLine()).trimmed());
                if (!q.exec()) return false;
            }
        }
        QFile quarantine(dir.filePath("Quarantine.json"));
        if (quarantine.exists()) {
            if (!quarantine.open(QIODevice::ReadOnly)) return false;
            auto rows = QJsonDocument::fromJson(quarantine.readAll());
            if (!rows.isArray()) Storage::log("Skipped unreadable legacy quarantine index");
            for (auto entry : rows.array()) {
                auto row = entry.toObject();
                q.prepare("INSERT OR IGNORE INTO quarantine(stored,original) VALUES(?,?)");
                q.addBindValue(row.value("filename").toString());
                q.addBindValue(row.value("address").toString());
                if (!q.exec()) return false;
            }
        }
        QFile dns(dir.filePath("DataFiles/DNS.json"));
        if (!dns.exists()) dns.setFileName(":/DataFiles/DNS.json");
        if (!dns.open(QIODevice::ReadOnly)) return false;
        auto presets = dns.readAll();
        auto rows = QJsonDocument::fromJson(presets);
        if (!rows.isArray()) {
            QFile defaults(":/DataFiles/DNS.json");
            if (!defaults.open(QIODevice::ReadOnly)) return false;
            rows = QJsonDocument::fromJson(defaults.readAll());
            Storage::log("Restored default DNS presets");
        }
        for (auto entry : rows.array()) {
            q.prepare("INSERT INTO dns_presets VALUES(?,?,?,?)");
            for (const auto field : {"name","primary","secondary","description"})
                q.addBindValue(entry.toObject().value(field).toString());
            if (!q.exec()) return false;
        }
        QFile settings(dir.filePath("Settings.json"));
        QJsonObject options;
        if (settings.exists()) {
            if (!settings.open(QIODevice::ReadOnly)) return false;
            auto document = QJsonDocument::fromJson(settings.readAll());
            if (!document.isObject()) Storage::log("Restored default settings after invalid legacy settings");
            options = document.object();
        }
        for (const auto field : {"startup","admin-access","autoask-pass","autoclear-logs","supersecure"})
            if (!save(field,options.value(field).toVariant().toBool())) return false;
        return save("imported",1);
    };
    if (import() && db.commit()) return true;
    db.rollback();
    return false;
}

#include <QDataStream>
#include <stdexcept>
QList<Credential> Storage::credentials(const QByteArray &key)
{
    QList<Credential> records;
    QSqlQuery q;
    if (!q.exec("SELECT id, sealed FROM credentials ORDER BY id")) throw std::runtime_error("Read failed");
    while (q.next()) {
        QByteArray data = unlock(q.value(1).toByteArray(),key);
        QDataStream input(data);
        Credential record{q.value(0).toLongLong(),{},{}};
        input >> record.title >> record.password;
        if (input.status()!=QDataStream::Ok) throw std::runtime_error("Invalid credential");
        records.append(record);
    }
    return records;
}
bool Storage::saveCredential(const QByteArray &key, const QString &title, const QString &password, qint64 id)
{
    QByteArray data;
    QDataStream out(&data,QIODevice::WriteOnly);
    out << title << password;
    auto sealed = protect(data,key);
    if (out.status()!=QDataStream::Ok || sealed.isEmpty()) return false;
    QSqlQuery q;
    q.prepare(id ? "UPDATE credentials SET sealed=? WHERE id=?" : "INSERT INTO credentials(sealed) VALUES(?)");
    q.addBindValue(sealed);
    if (id) q.addBindValue(id);
    return q.exec() && q.numRowsAffected()==1;
}
bool Storage::deleteCredential(qint64 id)
{
    QSqlQuery q;
    q.prepare("DELETE FROM credentials WHERE id=?");
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected()==1;
}
int Storage::credentialCount() {
    QSqlQuery q("SELECT COUNT(*) FROM credentials");
    return q.next() ? q.value(0).toInt() : 0;
}
QList<QStringList> Storage::dnsPresets() {
    QList<QStringList> rows;
    QSqlQuery q("SELECT name,primary_dns,secondary_dns,description FROM dns_presets ORDER BY rowid");
    while(q.next()) rows.append(QStringList{q.value(0).toString(),q.value(1).toString(),q.value(2).toString(),q.value(3).toString()});
    return rows;
}
bool Storage::saveOptions(const QVariantMap &options) {
    auto db = QSqlDatabase::database();
    if (!db.transaction()) return false;
    for (auto i=options.cbegin(); i!=options.cend(); ++i) {
        if (!save(i.key(),i.value())) { db.rollback(); return false; }
    }
    if (db.commit()) return true;
    db.rollback();
    return false;
}
