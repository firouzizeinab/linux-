#include "Wildcard.h"
#include <algorithm>
#include <set>

namespace {
bool matchCharClass(const std::string& classContent, char ch) {
    if (classContent.empty()) {
        return false;
    }
    bool negated = false;
    size_t idx = 0;
    if (classContent[0] == '!') {
        negated = true;
        idx = 1;
    }
    bool matched = false;
    while (idx < classContent.size()) {
        if (idx + 2 < classContent.size() && classContent[idx + 1] == '-') {
            char startChar = classContent[idx];
            char endChar = classContent[idx + 2];
            unsigned char uc = static_cast<unsigned char>(ch);
            unsigned char uStart = static_cast<unsigned char>(startChar);
            unsigned char uEnd = static_cast<unsigned char>(endChar);
            if (uStart <= uEnd) {
                if (uc >= uStart && uc <= uEnd) {
                    matched = true;
                }
            } else {
                if (uc >= uEnd && uc <= uStart) {
                    matched = true;
                }
            }
            idx += 3;
        } else {
            if (ch == classContent[idx]) {
                matched = true;
            }
            idx += 1;
        }
    }
    return negated ? !matched : matched;
}

bool matchImpl(const std::string& p, size_t pi, const std::string& t, size_t ti) {
    if (pi == p.size()) {
        return ti == t.size();
    }
    if (p[pi] == '*') {
        if (matchImpl(p, pi + 1, t, ti)) {
            return true;
        }
        if (ti < t.size() && matchImpl(p, pi, t, ti + 1)) {
            return true;
        }
        return false;
    }
    if (ti == t.size()) {
        return false;
    }
    if (p[pi] == '?') {
        return matchImpl(p, pi + 1, t, ti + 1);
    }
    if (p[pi] == '[') {
        size_t closePos = p.find(']', pi + 1);
        if (closePos != std::string::npos) {
            std::string inside = p.substr(pi + 1, closePos - pi - 1);
            if (matchCharClass(inside, t[ti])) {
                return matchImpl(p, closePos + 1, t, ti + 1);
            }
            return false;
        }
        return p[pi] == t[ti] && matchImpl(p, pi + 1, t, ti + 1);
    }
    return p[pi] == t[ti] && matchImpl(p, pi + 1, t, ti + 1);
}
}

bool WildcardExpander::hasWildcard(const std::string& token) {
    if (token.find('*') != std::string::npos || token.find('?') != std::string::npos) {
        return true;
    }
    size_t openPos = token.find('[');
    if (openPos != std::string::npos && token.find(']', openPos + 1) != std::string::npos) {
        return true;
    }
    return false;
}

bool WildcardExpander::matchPattern(const std::string& pattern, const std::string& text) {
    if (text.empty()) {
        return false;
    }
    if (text[0] == '.' && (pattern.empty() || pattern[0] != '.')) {
        return false;
    }
    return matchImpl(pattern, 0, text, 0);
}

std::vector<std::string> WildcardExpander::expand(const FileSystem& fs, const std::string& token) {
    if (!hasWildcard(token)) {
        return {token};
    }

    size_t slashPos = token.find_last_of('/');
    std::string dirPart;
    std::string prefix;
    std::string pattern;

    if (slashPos == std::string::npos) {
        dirPart = ".";
        prefix = "";
        pattern = token;
    } else {
        dirPart = (slashPos == 0) ? "/" : token.substr(0, slashPos);
        prefix = token.substr(0, slashPos + 1);
        pattern = token.substr(slashPos + 1);
    }

    if (!hasWildcard(pattern)) {
        return {token};
    }

    std::string reason;
    bool notDir = false;
    auto dirNode = fs.resolveDirectory(dirPart, reason, notDir);
    if (!dirNode) {
        return {token};
    }

    std::set<std::string> matchedSet;
    for (const auto& pair : dirNode->getChildren()) {
        const std::string& childName = pair.first;
        if (childName == "." || childName == "..") {
            continue;
        }
        if (matchPattern(pattern, childName)) {
            matchedSet.insert(prefix + childName);
        }
    }

    if (matchedSet.empty()) {
        return {token};
    }

    return std::vector<std::string>(matchedSet.begin(), matchedSet.end());
}
