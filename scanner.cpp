#include "scanner.h"
#include "quarantine.h"
#include "PathProvider.h"
#include "MalwareHashComparison.h"
#include "HeuristicScanner.h"
#include <QCryptographicHash>
#include <QDirIterator>
#include <QFile>
#include <QSet>

QStringList scanRoots(bool full)
{
    QStringList result;
    for (const auto &path : full ? PathProvider::getFullScanPaths() : PathProvider::getQuickScanPaths())
        if (!path.empty()) result.append(QString::fromStdString(path));
    return result;
}

ScanResult scanFiles(const QStringList &roots, const QString &folder, const std::string &signatures,
                     std::atomic_bool &cancelled, std::atomic_int &scanned, std::atomic_int &total)
{
    ScanResult result;
    MalwareHashComparison hashes;
    hashes.loadHashes(signatures);
    if (!hashes.size()) {
        result.error = "Signature database missing or empty";
        return result;
    }
    QSet<QString> files;
    const auto app = QDir::cleanPath(QDir(folder).absoluteFilePath("..")) + "/";
    for (const auto &root : roots) {
        QDirIterator entries(root, QDir::Files|QDir::Hidden|QDir::NoSymLinks, QDirIterator::Subdirectories);
        while (!cancelled && entries.hasNext()) {
            const auto path = entries.next();
            if (!path.startsWith(app,Qt::CaseInsensitive)) files.insert(path);
        }
        if (cancelled) return result;
    }
    total = int(files.size());
    HeuristicScanner heuristics;
    QByteArray buffer(1024*1024,Qt::Uninitialized);
    for (const auto &path : files) {
        if (cancelled) break;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) { ++result.failed; continue; }
        QCryptographicHash digest(QCryptographicHash::Sha256);
        qint64 bytes;
        while (!cancelled && (bytes=file.read(buffer.data(),buffer.size()))>0)
            digest.addData(QByteArrayView(buffer.constData(),bytes));
        if (cancelled) break;
        if (file.error()!=QFileDevice::NoError) { ++result.failed; continue; }
        file.close();
        if (hashes.checkHash(digest.result().toHex().toStdString()).isMalicious ||
            heuristics.analyzeFile(path.toStdString()).suspicious) {
            if (quarantineFile(folder,path).isEmpty()) ++result.failed;
            else ++result.quarantined;
        }
        ++scanned;
    }
    return result;
}
