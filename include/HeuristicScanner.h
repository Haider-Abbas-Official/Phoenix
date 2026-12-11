#pragma once

#include <string>
#include <vector>

struct HeuristicResult
{
    bool suspicious = false;
    int score = 0;

    std::vector<std::string> triggeredRules;
};

class HeuristicScanner
{
public:

    HeuristicResult analyzeFile(
        const std::string& filePath);

private:

    bool hasSuspiciousExtension(
        const std::string& extension);

    bool hasDoubleExtension(
        const std::string& fileName);

    void containsSuspiciousKeywords(
        const std::string& content,
        std::vector<std::string>& rulesTriggered,
        int& score);

    bool containsPackedIndicators(
        const std::string& content,
        std::vector<std::string>& rulesTriggered,
        int& score);

    std::string readPartialFile(
        const std::string& filePath,
        size_t maxBytes = 8192);
};