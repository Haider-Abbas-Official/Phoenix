#pragma once
#include <atomic>
#include <string>
#include <QStringList>
struct ScanResult {
    int quarantined = 0;
    int failed = 0;
    QString error;
};
QStringList scanRoots(bool full);
ScanResult scanFiles(const QStringList &roots, const QString &folder, const std::string &signatures,
                     std::atomic_bool &cancelled, std::atomic_int &scanned, std::atomic_int &total);
