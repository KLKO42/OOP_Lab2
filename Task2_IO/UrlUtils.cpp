#include "Crawler.h"
#include <algorithm>
#include <sstream>
#include <cctype>

std::string UrlNormalizer::normalize(const std::string& url) {
    if (url.empty()) return "";

    std::string result = url;
    size_t hashPos = result.find('#');
    if (hashPos != std::string::npos) {
        result = result.substr(0, hashPos);
    }

    size_t schemeEnd = result.find("://");
    if (schemeEnd != std::string::npos) {
        std::transform(result.begin(), result.begin() + schemeEnd, result.begin(), ::tolower);

        size_t hostStart = schemeEnd + 3;
        size_t hostEnd = result.find('/', hostStart);
        if (hostEnd == std::string::npos) hostEnd = result.length();

        std::transform(result.begin() + hostStart, result.begin() + hostEnd, result.begin() + hostStart, ::tolower);
    }
    return result;
}

bool UrlNormalizer::sameSite(const std::string& base, const std::string& target) {
    auto getHost = [](const std::string& url) -> std::string {
        size_t schemeEnd = url.find("://");
        if (schemeEnd == std::string::npos) return "";
        size_t hostStart = schemeEnd + 3;
        size_t hostEnd = url.find('/', hostStart);
        if (hostEnd == std::string::npos) return url.substr(hostStart);
        return url.substr(hostStart, hostEnd - hostStart);
        };
    return getHost(base) == getHost(target);
}