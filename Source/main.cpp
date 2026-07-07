#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include "mainwindow.h"
#include "json.hpp"
using nlohmann::json;

#include <QCoreApplication>
#include <QFontDatabase>
#include <QApplication>
#include <fstream>

bool AdminCheck()
{
    json j;
    QString AppPath = QCoreApplication::applicationDirPath();
    QString ProgramFiles = AppPath + "/ProgramFiles";

    string path = ProgramFiles.toStdString();

    fstream file(path +"/Settings.json",ios::in);

    if(!file.is_open())
        return false;

    try
    {
        file>>j;
        file.close();

        if(j["admin-access"] == "true")
            return true;
        else
            return false;

    }catch (...){file.close();return false;}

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

    QString appPath = QCoreApplication::applicationFilePath();

    // already elevated instance
    if (argc > 1 && QString(argv[1]) == "--elevated")
    {
        MainWindow w;
        w.show();
        return a.exec();
    }

    // check config
    if (AdminCheck())
    {
        bool ok = launchAsAdmin(appPath, "--elevated");

        if (!ok)
        {
            // fallback: run normally instead of crashing/exiting
            MainWindow w;
            w.show();
            return a.exec();
        }

        return 0; // exit normal instance
    }

    // normal run
    MainWindow w;
    w.show();
    return a.exec();
}
