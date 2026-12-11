#include "dns.h"
#include <QProcess>
#include <QHostAddress>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <windows.h>

bool isAdministrator()
{
    HANDLE token;
    if (!OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token)) return false;
    TOKEN_ELEVATION elevation{};
    DWORD size{};
    bool elevated = GetTokenInformation(token,TokenElevation,&elevation,sizeof(elevation),&size) && elevation.TokenIsElevated;
    CloseHandle(token);
    return elevated;
}

QString dnsCommand(int index,const QString &change)
{
    const QString lookup = QString("Get-DnsClientServerAddress -InterfaceIndex %1 -AddressFamily IPv4 -ErrorAction Stop").arg(index);
    return "$ErrorActionPreference='Stop'; try { $adapter="+lookup+"; "+change+
        "; ConvertTo-Json -Compress -InputObject @(("+lookup+").ServerAddresses) } catch { [Console]::Error.WriteLine($_.Exception.Message); exit 1 }";
}

static DnsResult runDns(int index, QString change)
{
    if (index<=0) return {{}, "Select an active IPv4 adapter."};
    wchar_t system[MAX_PATH];
    if (!GetSystemDirectoryW(system,MAX_PATH)) return {{}, "Windows system directory unavailable."};
    const QString script=dnsCommand(index,change);
    QProcess process;
    process.start(QDir(QString::fromWCharArray(system)).filePath("WindowsPowerShell/v1.0/powershell.exe"),
                  {"-NoProfile","-NonInteractive","-Command",script});
    if (!process.waitForStarted(4000)) return {{},process.errorString()};
    if (!process.waitForFinished(20000)) { process.kill(); process.waitForFinished(); return {{},"DNS operation timed out. Refresh the adapter to check its state."}; }
    if (process.exitStatus()!=QProcess::NormalExit || process.exitCode()!=0)
        return {{},QString::fromLocal8Bit(process.readAllStandardError()).trimmed().prepend("Windows DNS error: ")};
    auto result = QJsonDocument::fromJson(process.readAllStandardOutput());
    if (!result.isArray()) return {{}, "Windows returned unreadable DNS information."};
    QStringList servers;
    for (auto value : result.array()) servers << value.toString();
    return {servers,{}};
}

DnsResult queryDns(int index) { return runDns(index,{}); }

DnsResult changeDns(int index,const QStringList &servers,bool automatic)
{
    QStringList addresses;
    for (auto address : servers) {
        QHostAddress ip(address);
        if (ip.protocol()!=QAbstractSocket::IPv4Protocol) return {{},"Invalid IPv4 DNS address."};
        addresses << "'"+ip.toString()+"'";
    }
    if (!automatic && addresses.isEmpty()) return {{},"Select a DNS preset."};
    if (!isAdministrator()) return {{},"Administrator approval is required."};
    auto result = runDns(index,"$adapter | Set-DnsClientServerAddress -ErrorAction Stop "+
        (automatic ? QString("-ResetServerAddresses") : "-ServerAddresses @("+addresses.join(",")+")"));
    if (!automatic && result.error.isEmpty() && result.servers!=servers)
        result.error="Windows reported a different DNS configuration after applying the preset.";
    return result;
}
