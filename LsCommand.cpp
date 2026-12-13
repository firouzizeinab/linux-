#include "LsCommand.h"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace {
bool isHiddenName(const std::string& name) {
    return !name.empty() && name[0] == '.';
}

std::string formatEntry(const std::string& displayName,
                        const std::shared_ptr<Node>& node,
                        bool longFormat,
                        bool useColor) {
    std::string shownName = displayName;
    if (useColor && node->isDirectory()) {
        shownName = "\033[34m" + displayName + "\033[0m";
    }
    if (!longFormat) {
        return shownName;
    }
    char typeChar = node->isDirectory() ? 'd' : '-';
    std::ostringstream oss;
    oss << typeChar << ' ' << std::setw(6) << node->getSize() << ' ' << shownName;
    return oss.str();
}
}

LsCommand::LsCommand(bool colorEnabled) : useColor(colorEnabled) {}

void LsCommand::setColorEnabled(bool enabled) { useColor = enabled; }

std::string LsCommand::getName() const {
    return "ls";
}

std::string LsCommand::getDescription() const {
    return "list directory contents";
}

void LsCommand::execute(FileSystem& fs,
                        const std::vector<std::string>& args,
                        std::istream&,
                        std::ostream& out) {
    bool longFormat = false;
    bool showAll = false;
    bool reverse = false;
    std::vector<std::string> paths;

    for (const auto& arg : args) {
        if (arg.size() > 1 && arg[0] == '-') {
            for (size_t i = 1; i < arg.size(); ++i) {
                if (arg[i] == 'l') {
                    longFormat = true;
                } else if (arg[i] == 'a') {
                    showAll = true;
                } else if (arg[i] == 'r') {
                    reverse = true;  // creative option: reverse order
                } else {
                    throw ShellError("ls: invalid option -- '" + std::string(1, arg[i]) + "'");
                }
            }
        } else {
            paths.push_back(arg);
        }
    }

    if (paths.empty()) {
        paths.push_back(".");
    }

    struct ResolvedTarget {
        std::string rawPath;
        std::shared_ptr<Node> node;
    };
    std::vector<ResolvedTarget> resolved;
    resolved.reserve(paths.size());

    for (const auto& p : paths) {
        std::string reason;
        bool notDir = false;
        auto node = fs.resolveNode(p, reason, notDir);
        if (!node) {
            throw ShellError("ls: cannot access '" + p + "': " + reason);
        }
        resolved.push_back({p, node});
    }

    bool multipleTargets = (paths.size() > 1);
    bool printedAnything = false;

    for (const auto& item : resolved) {
        if (!item.node->isDirectory()) {
            out << formatEntry(item.rawPath, item.node, longFormat, useColor) << "\n";
            printedAnything = true;
        }
    }

    for (const auto& item : resolved) {
        if (item.node->isDirectory()) {
            if (multipleTargets) {
                if (printedAnything) {
                    out << "\n";
                }
                out << item.rawPath << ":\n";
                printedAnything = true;
            }
            auto dir = std::static_pointer_cast<Directory>(item.node);
            if (showAll) {
                out << formatEntry(".", item.node, longFormat, useColor) << "\n";
                out << formatEntry("..", item.node, longFormat, useColor) << "\n";
                printedAnything = true;
            }
            std::vector<std::pair<std::string, std::shared_ptr<Node>>> entries(
                dir->getChildren().begin(), dir->getChildren().end());
            if (reverse) {
                std::reverse(entries.begin(), entries.end());
            }
            for (const auto& pair : entries) {
                if (!showAll && isHiddenName(pair.first)) {
                    continue;
                }
                out << formatEntry(pair.first, pair.second, longFormat, useColor) << "\n";
                printedAnything = true;
            }
        }
    }
}
