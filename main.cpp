#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include "mainwindow.h"
#include "dns.h"

#include <QCoreApplication>
#include <QFontDatabase>
#include <QApplication>
#include <fstream>

#include "storage.h"
#include <QMessageBox>
#include <QFile>
#include <QLockFile>
#include <QDir>
bool AdminCheck()
{
    return Storage::value("admin-access").toBool();
}

bool launchAsAdmin(const QString &appPath,const QString &arguments)
{
    std::wstring path = appPath.toStdWString();
    std::wstring args = arguments.toStdWString();

    HINSTANCE result = ShellExecuteW(
        NULL,
        L"runas",
        path.c_str(),
        args.c_str(),
        NULL,
        SW_SHOWNORMAL
        );

    return reinterpret_cast<INT_PTR>(result) > 32;
}


int main(int argc, char *argv[])
{
    srand(time(0));
    QApplication a(argc, argv);

    QFontDatabase::addApplicationFont("://font/Jura.ttf");

    QDir dir(QCoreApplication::applicationDirPath());
    if (!dir.mkpath("ProgramFiles")) {
        QMessageBox::critical(nullptr,"Phoenix Security","Cannot create ProgramFiles in "+dir.absolutePath());
        return 1;
    }
    QLockFile lock(dir.filePath("ProgramFiles/phoenix.lock"));
    if (!lock.tryLock(a.arguments().contains("--elevated") ? 12000 : 0)) {
        QMessageBox::warning(nullptr,"Phoenix Security",lock.error()==QLockFile::LockFailedError ?
            "Another instance is using this app folder." : "Cannot write the lock file in "+dir.absolutePath());
        return 1;
    }
    if (!Storage::open()) {
        QMessageBox::critical(nullptr,"Phoenix Security",Storage::errorMessage());
        return 1;
    }
    if (!Storage::importLegacy()) {
        QMessageBox::critical(nullptr,"Phoenix Security","Cannot initialize or import storage. Check read/write access and free space in "+dir.filePath("ProgramFiles"));
        return 1;
    }
    if (!Storage::errorMessage().isEmpty()) Storage::log(Storage::errorMessage());
    if (!a.arguments().contains("--elevated") && AdminCheck() && !isAdministrator()) {
        lock.unlock();
        if (launchAsAdmin(a.applicationFilePath(),"--elevated")) return 0;
        QMessageBox::information(nullptr,"Phoenix Security","Windows did not grant administrator access. Continuing with standard access.");
        if (!lock.tryLock()) return 1;
    }
    MainWindow w;
    QObject::connect(&w,&MainWindow::elevationRequested,&w,[&] {
        if (isAdministrator()) return;
        a.setQuitOnLastWindowClosed(false);
        if (w.close()) {
            if (launchAsAdmin(a.applicationFilePath(),"--elevated")) { a.quit(); return; }
            w.show();
            QMessageBox::information(&w,"Phoenix Security","Windows did not grant administrator access.");
        }
        a.setQuitOnLastWindowClosed(true);
    });
    w.show();
    return a.exec();
}

