#ifndef WILDCARD_H
#define WILDCARD_H

#include "FileSystem.h"
#include <string>
#include <vector>

class WildcardExpander {
public:
    static bool hasWildcard(const std::string& token);
    static bool matchPattern(const std::string& pattern, const std::string& text);
    static std::vector<std::string> expand(const FileSystem& fs, const std::string& token);
};

#endif
