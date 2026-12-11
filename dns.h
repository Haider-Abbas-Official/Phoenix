#pragma once
#include <QStringList>
bool isAdministrator();
struct DnsResult { QStringList servers; QString error; };
DnsResult queryDns(int index);
DnsResult changeDns(int index, const QStringList &servers, bool automatic);
QString dnsCommand(int index,const QString &change);
