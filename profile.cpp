#include "profile.h"
#include "vault.h"
#include "storage.h"
#include "json.hpp"
#include <QPasswordDigestor>
#include <QSqlDatabase>
#include <QUuid>
#include <QFile>
using nlohmann::json;

static json legacyData(const QString &directory, const QString &name, const QString &password, json fallback)
{
    QString source = directory + "/" + name;
    QString plain = source + ".json";
    if (QFile::exists(source+".vault")) {
        QByteArray bytes;
        QString original;
        if (!readLegacyVault(source+".vault",password.toUtf8(),bytes,original) || original != name+".json")
            throw std::runtime_error("Cannot read legacy vault");
        return json::parse(bytes.toStdString());
    }
    QFile file(plain);
    if (!file.exists()) return fallback;
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Cannot read legacy data");
    auto bytes = file.readAll();
    return bytes.trimmed().isEmpty() ? fallback : json::parse(bytes.toStdString());
}

QByteArray authenticateProfile(const QString &directory, const QString &user, const QString &pass)
{
    if (user.isEmpty() || pass.isEmpty()) return {};
    try {
        QByteArray salt = Storage::value("salt").toByteArray();
        if (salt.isEmpty()) salt = QUuid::createUuid().toRfc4122();
        const auto key = QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256,pass.toUtf8(),salt,600000,32);
        if (key.size()!=32) return {};
        auto profile = Storage::value("profile");
        if (profile.isValid()) {
            if (Storage::unlock(profile.toByteArray(),key) != user.toUtf8())
                throw std::runtime_error("Incorrect login");
        } else {
            auto old = legacyData(directory,"User",pass,nullptr);
            if (!old.is_null() && (old.at("username") != user.toStdString() || old.at("password") != pass.toStdString()))
                throw std::runtime_error("Incorrect login");
            auto entries = legacyData(directory,"Password",pass,json::array());
            if (!entries.is_array()) throw std::runtime_error("Invalid legacy vault");
            auto credentials = Storage::protect(user.toUtf8(),key);
            for (const auto &entry : entries)
                if (!entry.at("title").is_string() || !entry.at("password").is_string()) return {};
            auto db = QSqlDatabase::database();
            if (credentials.isEmpty() || !db.transaction())
                throw std::runtime_error("Vault creation failed");
            for (const auto &entry : entries) {
                if (!Storage::saveCredential(key, QString::fromStdString(entry.at("title").get<std::string>()),
                                            QString::fromStdString(entry.at("password").get<std::string>()))) {
                    db.rollback();
                    return {};
                }
            }
            if (!Storage::save("salt",salt) || !Storage::save("profile",credentials) || !db.commit()) {
                db.rollback();
                throw std::runtime_error("Vault save failed");
            }
        }
        return key;
    } catch (...) {
        return {};
    }
}
