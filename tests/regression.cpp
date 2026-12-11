#include <QSqlQuery>
#include "storage.h"
#include "vault.h"
#include "profile.h"
#include "AES.hpp"
#include "scanner.h"
#include "quarantine.h"
#include <QtTest>
#include <QTemporaryDir>
#include <QCryptographicHash>
#include <QSqlDatabase>
#include <QSqlQuery>

static bool writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly|QIODevice::NewOnly) && file.write(bytes)==bytes.size();
}
class Regression : public QObject {
    Q_OBJECT
private slots:
    void corruptDatabaseRecovery()
    {
        QTemporaryDir fixture;
        QDir dir(fixture.path());
        QVERIFY(dir.mkpath("ProgramFiles"));
        const auto file=dir.filePath("ProgramFiles/phoenix.sqlite");
        QVERIFY(writeFile(file,"damaged test fixture"));
        QVERIFY(Storage::open(fixture.path()));
        QVERIFY(Storage::importLegacy());
        QCOMPARE(QDir(dir.filePath("ProgramFiles")).entryList({"phoenix.sqlite.damaged-*"},QDir::Files).size(),1);
        QVERIFY(Storage::credentialCount()==0);
        QSqlDatabase::database().close();
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
    }

    void migration()
    {
        QTemporaryDir fixture;
        QVERIFY(Storage::open(fixture.path()));
        QDir dir(fixture.filePath("ProgramFiles"));
        QVERIFY(writeFile(dir.filePath("Logs.txt"),"first log\n"));
        QVERIFY(writeFile(dir.filePath("Quarantine.json"),R"([{"filename":"old.bin","address":"C:/example/old.bin"}])"));
        QVERIFY(Storage::importLegacy());
        QVERIFY(Storage::importLegacy());
        QCOMPARE(Storage::logs(),QStringList{"first log"});
        QVERIFY(!Storage::dnsPresets().isEmpty());
        auto sealLegacy = [](const QByteArray &payload) {
            QByteArray data = "PHOENIX004json" + payload;
            const int padding=16-data.size()%16;
            data.append(padding,char(padding));
            auto key=QCryptographicHash::hash("test-password",QCryptographicHash::Sha256).toHex().left(32);
            Cipher::Aes<256> aes(reinterpret_cast<unsigned char*>(key.data()));
            for (qsizetype i=0;i<data.size();i+=16)
                aes.encrypt_block(reinterpret_cast<unsigned char*>(data.data()+i));
            return data;
        };
        QVERIFY(writeFile(dir.filePath("User.vault"),sealLegacy(R"({"username":"user","password":"test-password"})")));
        QByteArray credentials=R"([{"title":"test","password":"fixture-secret"}])";
        QVERIFY(writeFile(dir.filePath("Password.vault"),sealLegacy(credentials)));
        QVERIFY(authenticateProfile(dir.path(),"user","wrong").isEmpty());
        QVERIFY(!Storage::value("profile").isValid());
        auto key=authenticateProfile(dir.path(),"user","test-password");
        QVERIFY(!key.isEmpty());
        auto records = Storage::credentials(key);
        QCOMPARE(records.size(),1);
        QCOMPARE(records.first().title,"test");
        QCOMPARE(records.first().password,"fixture-secret");
        QVERIFY(Storage::saveCredential(key,"edited","new-value",records.first().id));
        QCOMPARE(Storage::credentials(key).first().password,"new-value");
        QVERIFY(Storage::deleteCredential(records.first().id));
        QCOMPARE(Storage::credentialCount(),0);
        QCOMPARE(authenticateProfile(dir.path(),"user","test-password"),key);
        QVERIFY(authenticateProfile(dir.path(),"wrong-user","test-password").isEmpty());
        QVERIFY(!QFile::exists(dir.filePath("Password.json")));
        QSqlDatabase::database().close();
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
    }

    void storageAndVault()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray plain(1048583,'x');
        QVERIFY(writeFile(dir.filePath("example.txt"),plain));
        QVERIFY(transformVault(dir.path(),"test password",false,false).isEmpty());
        QVERIFY(!QFile::exists(dir.filePath("example.txt")));
        QVERIFY(!transformVault(dir.path(),"wrong",true,false).isEmpty());
        QVERIFY(transformVault(dir.path(),"test password",true,false).isEmpty());
        QFile restored(dir.filePath("example.txt"));
        QVERIFY(restored.open(QIODevice::ReadOnly));
        QCOMPARE(restored.readAll(),plain);
        auto cipher=Storage::protect("local credential","master");
        QVERIFY(!cipher.isEmpty());
        QCOMPARE(Storage::unlock(cipher,"master"),QByteArray("local credential"));
        QVERIFY(Storage::unlock(cipher,"wrong").isEmpty());
    }

    void signatureAndQuarantine()
    {
        QTemporaryDir fixture;
        QDir dir(fixture.path());
        QVERIFY(dir.mkpath("app/ProgramFiles"));
        QVERIFY(dir.mkpath("app/Quarantine"));
        QVERIFY(dir.mkpath("a"));
        QVERIFY(dir.mkpath("b"));
        auto db=QSqlDatabase::addDatabase("QSQLITE","fixture");
        db.setDatabaseName(dir.filePath("app/ProgramFiles/phoenix.sqlite"));
        QVERIFY(db.open());
        QVERIFY(QSqlQuery(db).exec("CREATE TABLE quarantine(stored TEXT PRIMARY KEY, original TEXT NOT NULL)"));
        const QByteArray content("harmless scanner fixture");
        {
            auto db=QSqlDatabase::addDatabase("QSQLITE","fixtureHashes");
            db.setDatabaseName(dir.filePath("hashes"));
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec("CREATE TABLE signatures(sha256 BLOB)"));
            q.prepare("INSERT INTO signatures VALUES(?)");
            q.addBindValue(QCryptographicHash::hash(content,QCryptographicHash::Sha256));
            QVERIFY(q.exec());
        }
        QSqlDatabase::removeDatabase("fixtureHashes");
        QVERIFY(writeFile(dir.filePath("a/sample.txt"),content));
        QVERIFY(writeFile(dir.filePath("b/sample.txt"),content));
        QVERIFY(writeFile(dir.filePath("b/clean.txt"),"ordinary text"));
        std::atomic_bool cancel{false};
        std::atomic_int scanned{0},total{0};
        const auto folder=dir.filePath("app/Quarantine");
        auto result=scanFiles({dir.filePath("a"),dir.filePath("b")},folder,dir.filePath("hashes").toStdString(),cancel,scanned,total);
        QCOMPARE(result.quarantined,2);
        QCOMPARE(result.failed,0);
        QCOMPARE(scanned.load(),3);
        QVERIFY(QFile::exists(dir.filePath("b/clean.txt")));
        auto entries=QDir(folder).entryList(QDir::Files);
        QCOMPARE(entries.size(),2);
        for (auto entry:entries) {
            QString original=originalLocation(folder,entry);
            QVERIFY(!original.isEmpty());
            QVERIFY(QFile::rename(QDir(folder).filePath(entry),original));
        }
        QVERIFY(QFile::exists(dir.filePath("a/sample.txt")));
        QVERIFY(QFile::exists(dir.filePath("b/sample.txt")));
        db.close();
        db = {};
        QSqlDatabase::removeDatabase("fixture");
    }
};
QTEST_GUILESS_MAIN(Regression)
#include "regression.moc"
