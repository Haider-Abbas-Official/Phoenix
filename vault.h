#pragma once
#include <QStringList>
#include <QByteArray>
bool readLegacyVault(const QString &path, const QByteArray &password, QByteArray &contents, QString &name);
QStringList transformVault(const QString &folder, const QByteArray &password, bool unlock, bool hideNames, const QByteArray &legacyKey = {});

