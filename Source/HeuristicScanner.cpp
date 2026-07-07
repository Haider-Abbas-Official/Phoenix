#include "HeuristicScanner.h"

#include <filesystem>
#include <fstream>
#include <algorithm>

using namespace std;

namespace fs = std::filesystem;

// =====================================================
// MAIN ANALYSIS
// =====================================================

HeuristicResult HeuristicScanner::analyzeFile(
    const string& filePath)
{
    HeuristicResult result;

    try
    {
        // ---------------------------------
        // Verify file
        // ---------------------------------

        if (!fs::exists(filePath))
        {
            return result;
        }

        if (!fs::is_regular_file(filePath))
        {
            return result;
        }

        // ---------------------------------
        // File size
        // ---------------------------------

        uintmax_t size = 0;

        try
        {
            size = fs::file_size(filePath);
        }
        catch (...)
        {
            return result;
        }

        // Skip giant files
        if (size > 50 * 1024 * 1024)
        {
            result.triggeredRules.push_back(
                "File too large for heuristic scan");

            return result;
        }

        fs::path path(filePath);

        string extension =
            path.extension().string();

        string filename =
            path.filename().string();

        // ---------------------------------
        // Suspicious extension
        // ---------------------------------

        if (hasSuspiciousExtension(extension))
        {
            result.score += 25;

            result.triggeredRules.push_back(
                "Suspicious executable/script extension");
        }

        // ---------------------------------
        // Double extension
        // ---------------------------------

        if (hasDoubleExtension(filename))
        {
            result.score += 35;

            result.triggeredRules.push_back(
                "Double extension detected");
        }

        // ---------------------------------
        // Read small chunk only
        // ---------------------------------

        string content =
            readPartialFile(filePath);

        // ---------------------------------
        // Keyword scan
        // ---------------------------------

        if (!content.empty())
        {
            containsSuspiciousKeywords(
                content,
                result.triggeredRules,
                result.score);

            containsPackedIndicators(
                content,
                result.triggeredRules,
                result.score);
        }

        // ---------------------------------
        // Small executable heuristic
        // ---------------------------------

        if (extension == ".exe" &&
            size < 15000)
        {
            result.score += 20;

            result.triggeredRules.push_back(
                "Very small executable");
        }

        // ---------------------------------
        // Clamp score
        // ---------------------------------

        result.score =
            min(result.score, 100);

        // ---------------------------------
        // Classification
        // ---------------------------------

        if (result.score >= 50)
        {
            result.suspicious = true;
        }
    }
    catch (...)
    {
        return result;
    }

    return result;
}

// =====================================================
// SUSPICIOUS EXTENSIONS
// =====================================================

bool HeuristicScanner::hasSuspiciousExtension(
    const string& extension)
{
    static const vector<string> suspicious =
    {
        ".exe",
        ".scr",
        ".bat",
        ".cmd",
        ".ps1",
        ".vbs",
        ".js",
        ".msi",
        ".com",
        ".cpl"
    };

    return find(
        suspicious.begin(),
        suspicious.end(),
        extension)
        != suspicious.end();
}

// =====================================================
// DOUBLE EXTENSION
// =====================================================

bool HeuristicScanner::hasDoubleExtension(
    const string& fileName)
{
    size_t firstDot =
        fileName.find('.');

    if (firstDot == string::npos)
    {
        return false;
    }

    size_t secondDot =
        fileName.find('.', firstDot + 1);

    if (secondDot == string::npos)
    {
        return false;
    }

    string lastExt =
        fileName.substr(secondDot);

    static const vector<string> executableExts =
    {
        ".exe",
        ".scr",
        ".bat",
        ".cmd",
        ".js",
        ".vbs",
        ".ps1"
    };

    return find(
        executableExts.begin(),
        executableExts.end(),
        lastExt)
        != executableExts.end();
}

// =====================================================
// KEYWORD SCAN
// =====================================================

void HeuristicScanner::containsSuspiciousKeywords(
    const string& content,
    vector<string>& rulesTriggered,
    int& score)
{
    static const vector<string> keywords =
    {
        "powershell",
        "cmd.exe",
        "CreateRemoteThread",
        "VirtualAlloc",
        "WriteProcessMemory",
        "SetWindowsHookEx",
        "keylogger",
        "reg add"
    };

    for (const auto& keyword : keywords)
    {
        if (content.find(keyword) != string::npos)
        {
            score += 15;

            rulesTriggered.push_back(
                "Suspicious keyword: " + keyword);
        }
    }
}

// =====================================================
// PACKED INDICATORS
// =====================================================

bool HeuristicScanner::containsPackedIndicators(
    const string& content,
    vector<string>& rulesTriggered,
    int& score)
{
    bool found = false;

    if (content.find("UPX") != string::npos)
    {
        score += 20;

        rulesTriggered.push_back(
            "Packed executable indicator (UPX)");

        found = true;
    }

    return found;
}

// =====================================================
// FAST SAFE FILE READ
// =====================================================

string HeuristicScanner::readPartialFile(
    const string& filePath,
    size_t maxBytes)
{
    constexpr size_t DEFAULT_BYTES = 8192;

    if (maxBytes == 0)
    {
        maxBytes = DEFAULT_BYTES;
    }

    ifstream file(filePath, ios::binary);

    if (!file.is_open())
    {
        return "";
    }

    string data(maxBytes, '\0');

    file.read(data.data(), maxBytes);

    data.resize(file.gcount());

    return data;
}