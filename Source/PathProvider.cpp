#include "PathProvider.h"

#include <windows.h>
#include <shlobj.h>

#include <fstream>
#include <iostream>
#include <cstdlib>

using namespace std;

vector<string> PathProvider::getQuickScanPaths()
{
    vector<string> paths;

    paths.push_back(getDesktopDirectory());
    paths.push_back(getDocumentsDirectory());
    paths.push_back(getDownloadsDirectory());
    paths.push_back(getPicturesDirectory());
    paths.push_back(getVideosDirectory());
    paths.push_back(getMusicDirectory());
    paths.push_back(getFavoritesDirectory());
    paths.push_back(getOneDriveDirectory());

    paths.push_back(getTempDirectory());
    paths.push_back(getUserLocalTempDirectory());

    paths.push_back(getRecentFilesDirectory());

    paths.push_back(getStartupDirectory());
    paths.push_back(getCommonStartupDirectory());

    return paths;
}

vector<string> PathProvider::getFullScanPaths()
{
    vector<string> paths;

    // User folders
    paths.push_back(getDesktopDirectory());
    paths.push_back(getDocumentsDirectory());
    paths.push_back(getDownloadsDirectory());
    paths.push_back(getPicturesDirectory());
    paths.push_back(getVideosDirectory());
    paths.push_back(getMusicDirectory());
    paths.push_back(getFavoritesDirectory());
    paths.push_back(getOneDriveDirectory());

    // Temp/AppData
    paths.push_back(getTempDirectory());
    paths.push_back(getUserLocalTempDirectory());
    paths.push_back(getRoamingAppDataDirectory());
    paths.push_back(getLocalAppDataDirectory());
    paths.push_back(getLocalLowAppDataDirectory());

    // Windows/System
    paths.push_back(getWindowsDirectory());
    paths.push_back(getPrefetchDirectory());

    paths.push_back(getProgramFilesDirectory());
    paths.push_back(getProgramFilesX86Directory());
    paths.push_back(getProgramDataDirectory());

    // Startup folders
    paths.push_back(getStartupDirectory());
    paths.push_back(getCommonStartupDirectory());

    // Other
    paths.push_back(getRecycleBinDirectory());

    return paths;
}

vector<string> PathProvider::getJunkCleanerPaths()
{
    vector<string> paths;

    paths.push_back(getTempDirectory());
    paths.push_back(getUserLocalTempDirectory());

    paths.push_back(getPrefetchDirectory());

    paths.push_back(getRecentFilesDirectory());

    paths.push_back(getRecycleBinDirectory());

    return paths;
}

vector<string> PathProvider::loadPathsFromTextFile(
    const string& filePath)
{
    vector<string> paths;

    ifstream inputFile(filePath);

    if (!inputFile.is_open())
    {
        cout << "Failed to open path file." << endl;
        return paths;
    }

    string line;

    while (getline(inputFile, line))
    {
        if (!line.empty())
        {
            paths.push_back(line);
        }
    }

    inputFile.close();

    return paths;
}

string PathProvider::getEnvironmentVariable(
    const string& variableName)
{
    char* value =
        getenv(variableName.c_str());

    if (value == nullptr)
    {
        return "";
    }

    return string(value);
}

string PathProvider::getDesktopDirectory()
{
    char path[MAX_PATH];

    HRESULT result = SHGetFolderPathA(
        nullptr,
        CSIDL_DESKTOPDIRECTORY,
        nullptr,
        0,
        path);

    if (result != S_OK)
    {
        return "";
    }

    return string(path);
}

string PathProvider::getDocumentsDirectory()
{
    char path[MAX_PATH];

    HRESULT result = SHGetFolderPathA(
        nullptr,
        CSIDL_MYDOCUMENTS,
        nullptr,
        0,
        path);

    if (result != S_OK)
    {
        return "";
    }

    return string(path);
}

string PathProvider::getDownloadsDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\Downloads";
}

string PathProvider::getPicturesDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\Pictures";
}

string PathProvider::getVideosDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\Videos";
}

string PathProvider::getMusicDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\Music";
}

string PathProvider::getFavoritesDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\Favorites";
}

string PathProvider::getOneDriveDirectory()
{
    return getEnvironmentVariable("OneDrive");
}

string PathProvider::getWindowsDirectory()
{
    char path[MAX_PATH];

    UINT result =
        GetWindowsDirectoryA(path, MAX_PATH);

    if (result == 0)
    {
        return "";
    }

    return string(path);
}

string PathProvider::getProgramFilesDirectory()
{
    return getEnvironmentVariable("ProgramFiles");
}

string PathProvider::getProgramFilesX86Directory()
{
    return getEnvironmentVariable("ProgramFiles(x86)");
}

string PathProvider::getProgramDataDirectory()
{
    return getEnvironmentVariable("ProgramData");
}

string PathProvider::getTempDirectory()
{
    char path[MAX_PATH];

    DWORD result =
        GetTempPathA(MAX_PATH, path);

    if (result == 0)
    {
        return "";
    }

    return string(path);
}

string PathProvider::getUserLocalTempDirectory()
{
    return getEnvironmentVariable("LOCALAPPDATA")
        + "\\Temp";
}

string PathProvider::getRoamingAppDataDirectory()
{
    return getEnvironmentVariable("APPDATA");
}

string PathProvider::getLocalAppDataDirectory()
{
    return getEnvironmentVariable("LOCALAPPDATA");
}

string PathProvider::getLocalLowAppDataDirectory()
{
    return getEnvironmentVariable("USERPROFILE")
        + "\\AppData\\LocalLow";
}

string PathProvider::getPrefetchDirectory()
{
    return getWindowsDirectory()
        + "\\Prefetch";
}

string PathProvider::getRecycleBinDirectory()
{
    return getEnvironmentVariable("SystemDrive")
        + "\\$Recycle.Bin";
}

string PathProvider::getStartupDirectory()
{
    return getEnvironmentVariable("APPDATA")
        + "\\Microsoft\\Windows\\Start Menu\\Programs\\Startup";
}

string PathProvider::getCommonStartupDirectory()
{
    return getEnvironmentVariable("ProgramData")
        + "\\Microsoft\\Windows\\Start Menu\\Programs\\Startup";
}

string PathProvider::getRecentFilesDirectory()
{
    return getEnvironmentVariable("APPDATA")
        + "\\Microsoft\\Windows\\Recent";
}
