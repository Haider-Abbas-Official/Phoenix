// PathProvider.h

//#ifndef PATHPROVIDER_H
//#define PATHPROVIDER_H

#pragma once

#include <string>
#include <vector>

class PathProvider
{
public:

    // Scan presets
    static std::vector<std::string> getQuickScanPaths();
    static std::vector<std::string> getFullScanPaths();

    // Junk cleaner presets
    static std::vector<std::string> getJunkCleanerPaths();

    // Config loading
    static std::vector<std::string> loadPathsFromTextFile(const std::string& filePath);

private:

    // User folders
    static std::string getDesktopDirectory();
    static std::string getDocumentsDirectory();
    static std::string getDownloadsDirectory();
    static std::string getPicturesDirectory();
    static std::string getVideosDirectory();
    static std::string getMusicDirectory();
    static std::string getFavoritesDirectory();
    static std::string getOneDriveDirectory();

    // Windows/System folders
    static std::string getWindowsDirectory();
    static std::string getProgramFilesDirectory();
    static std::string getProgramFilesX86Directory();
    static std::string getProgramDataDirectory();

    // Temp/AppData folders
    static std::string getTempDirectory();
    static std::string getUserLocalTempDirectory();
    static std::string getRoamingAppDataDirectory();
    static std::string getLocalAppDataDirectory();
    static std::string getLocalLowAppDataDirectory();

    // Special folders
    static std::string getPrefetchDirectory();
    static std::string getRecycleBinDirectory();
    static std::string getStartupDirectory();
    static std::string getCommonStartupDirectory();
    static std::string getRecentFilesDirectory();

    // Generic helper
    static std::string getEnvironmentVariable(
        const std::string& variableName);
};
