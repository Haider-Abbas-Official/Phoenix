#pragma once
#include <QVariant>
#include <QStringList>
namespace Storage {
QString errorMessage();
bool open(const QString &location = {});
QVariant value(const QString &key);
bool save(const QString &key, const QVariant &value);
QByteArray protect(const QByteArray &plain, const QByteArray &key);
QByteArray unlock(const QByteArray &cipher, const QByteArray &key);
bool reset();
}
namespace Storage { bool importLegacy(); void log(const QString &message); void clearLogs(); QStringList logs(); }
struct Credential { qint64 id; QString title; QString password; };
namespace Storage {
QList<Credential> credentials(const QByteArray &key);
bool saveCredential(const QByteArray &key, const QString &title, const QString &password, qint64 id = 0);
bool deleteCredential(qint64 id);
int credentialCount();
QList<QStringList> dnsPresets();
bool saveOptions(const QVariantMap &options);
}
