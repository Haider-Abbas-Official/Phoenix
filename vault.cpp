#include "vault.h"
#include "storage.h"
#include <cstdint>
#include "AES.hpp"
#include <QCryptographicHash>
#include <QDataStream>
#include <QDir>
#include <QTemporaryFile>
#include <QUuid>

static const QByteArray magic("PHXVLT02");
static constexpr int chunk = 1024 * 1024;

bool readLegacyVault(const QString &path, const QByteArray &password, QByteArray &contents, QString &name)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() < 16 || file.size() % 16) return false;
    auto data = file.readAll();
    if (data.size() != file.size()) return false;
    auto key = QCryptographicHash::hash(password,QCryptographicHash::Sha256).toHex().left(32);
    Cipher::Aes<256> aes(reinterpret_cast<unsigned char*>(key.data()));
    for (qsizetype offset=0; offset<data.size(); offset+=16)
        aes.decrypt_block(reinterpret_cast<unsigned char*>(data.data()+offset));
    const int pad = uchar(data.back());
    if (pad < 1 || pad > 16 || !data.endsWith(QByteArray(pad,char(pad)))) return false;
    data.chop(pad);
    bool ok;
    const int length = data.mid(7,3).toInt(&ok);
    if (!ok || !data.startsWith("PHOENIX") || length < 0 || data.size()<10+length) return false;
    name = QString::fromUtf8(data.mid(10,length));
    if (path.endsWith(".vault")) name = QFileInfo(path).baseName()+"."+name;
    contents = data.mid(10+length);
    return true;
}

static bool pack(QFile &in, QTemporaryFile &out, const QByteArray &key)
{
    const auto nonce = QUuid::createUuid().toRfc4122();
    const auto size = in.size();
    QByteArray header;
    QDataStream metadata(&header,QIODevice::WriteOnly);
    metadata << QFileInfo(in).fileName() << size;
    QDataStream stream(&out);
    if (out.write(magic+nonce) != magic.size()+nonce.size()) return false;
    auto sealed = Storage::protect(header,key+nonce+"header");
    if (sealed.isEmpty()) return false;
    stream << sealed;
    for (qint64 offset=0; offset<size; offset+=chunk) {
        const auto length = qMin<qint64>(size-offset,chunk);
        auto bytes = in.read(length);
        if (bytes.size()!=length) return false;
        auto block = Storage::protect(bytes,key+nonce+QByteArray::number(offset));
        if (block.isEmpty()) return false;
        stream << block;
    }
    return stream.status()==QDataStream::Ok && in.atEnd();
}

static QByteArray readBlock(QFile &in, const QByteArray &key)
{
    QDataStream stream(&in);
    quint32 length=0;
    stream >> length;
    if (!length || length>chunk+65536 || length>in.bytesAvailable()) return {};
    return Storage::unlock(in.read(length),key);
}

static bool unpack(QFile &in, QTemporaryFile &out, const QByteArray &key, QString &name)
{
    in.seek(magic.size());
    auto nonce = in.read(16);
    auto header = readBlock(in,key+nonce+"header");
    if (header.isEmpty()) return false;
    QDataStream metadata(header);
    qint64 size;
    metadata >> name >> size;
    if (metadata.status()!=QDataStream::Ok || size<0) return false;
    for (qint64 offset=0; offset<size; offset+=chunk) {
        auto bytes = readBlock(in,key+nonce+QByteArray::number(offset));
        if (bytes.size()!=qMin<qint64>(chunk,size-offset) || out.write(bytes)!=bytes.size()) return false;
    }
    return in.atEnd();
}

QStringList transformVault(const QString &folder, const QByteArray &key, bool unlock, bool hideNames, const QByteArray &legacyKey)
{
    QDir dir(folder);
    QStringList errors;
    for (const auto &info : dir.entryInfoList(QDir::Files|QDir::NoSymLinks|QDir::Hidden)) {
        QFile in(info.filePath());
        if (!in.open(QIODevice::ReadOnly)) { errors << info.fileName(); continue; }
        const bool modern = in.peek(magic.size()) == magic;
        const bool legacy = info.suffix()=="vault" || (hideNames && info.suffix().isEmpty());
        if ((unlock && !modern && !legacy) || (!unlock && modern)) continue;
        if (!unlock && legacy) {
            QByteArray payload;
            QString original;
            if (readLegacyVault(info.filePath(),legacyKey,payload,original)) continue;
            if (info.suffix()=="vault") { errors << info.fileName(); continue; }
        }
        QTemporaryFile out(dir.filePath(".phoenix-XXXXXX"));
        if (!out.open()) { errors << info.fileName(); continue; }
        QString target;
        bool ok;
        if (!unlock) {
            target = (hideNames ? QUuid::createUuid().toString(QUuid::WithoutBraces) : info.fileName())+".phx";
            ok = pack(in,out,key);
        } else if (modern) {
            ok = unpack(in,out,key,target);
        } else {
            QByteArray bytes;
            ok = readLegacyVault(info.filePath(),legacyKey,bytes,target) && out.write(bytes)==bytes.size();
        }
        in.close();
        if (!ok || target.isEmpty() || target=="." || target==".." || target.contains(':') ||
            QFileInfo(target).fileName()!=target || !out.flush() || QFile::exists(dir.filePath(target))) {
            errors << info.fileName(); continue;
        }
        out.close();
        if (!out.rename(dir.filePath(target))) { errors << info.fileName(); continue; }
        out.setAutoRemove(false);
        if (!in.remove()) errors << info.fileName();
    }
    return errors;
}
