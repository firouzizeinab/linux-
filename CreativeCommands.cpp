#include "CreativeCommands.h"
#include <utility>
#include <vector>

namespace {
void printTreeRecursive(const std::shared_ptr<Directory>& dir,
                        const std::string& prefix,
                        bool useColor,
                        std::ostream& out) {
    std::vector<std::pair<std::string, std::shared_ptr<Node>>> items;
    for (const auto& pair : dir->getChildren()) {
        if (pair.first.empty() || pair.first[0] == '.') {
            continue;
        }
        items.push_back(pair);
    }

    for (size_t i = 0; i < items.size(); ++i) {
        bool isLast = (i + 1 == items.size());
        std::string connector = isLast ? "`-- " : "|-- ";
        std::string childPrefix = prefix + (isLast ? "    " : "|   ");
        const std::string& name = items[i].first;
        const auto& node = items[i].second;

        out << prefix << connector;
        if (useColor && node->isDirectory()) {
            out << "\033[34m" << name << "\033[0m";
        } else {
            out << name;
        }
        out << "\n";

        if (node->isDirectory()) {
            printTreeRecursive(std::static_pointer_cast<Directory>(node), childPrefix, useColor, out);
        }
    }
}
}

TreeCommand::TreeCommand(bool colorEnabled) : useColor(colorEnabled) {}

void TreeCommand::setColorEnabled(bool enabled) { useColor = enabled; }

std::string TreeCommand::getName() const { return "tree"; }

std::string TreeCommand::getDescription() const { return "display directory tree structure"; }

void TreeCommand::execute(FileSystem& fs,
                          const std::vector<std::string>& args,
                          std::istream&,
                          std::ostream& out) {
    if (args.size() > 1) {
        throw ShellError("tree: too many arguments");
    }
    std::string target = args.empty() ? "." : args[0];
    std::string reason;
    bool notDir = false;
    auto dir = fs.resolveDirectory(target, reason, notDir);
    if (!dir) {
        throw ShellError("tree: " + target + ": " + reason);
    }

    if (useColor) {
        out << "\033[34m" << target << "\033[0m\n";
    } else {
        out << target << "\n";
    }
    printTreeRecursive(dir, "", useColor, out);
}

HistoryCommand::HistoryCommand(const std::vector<std::string>& historyEntries)
    : entries(historyEntries) {}

std::string HistoryCommand::getName() const { return "history"; }

std::string HistoryCommand::getDescription() const { return "display command history"; }

void HistoryCommand::execute(FileSystem&,
                             const std::vector<std::string>& args,
                             std::istream&,
                             std::ostream& out) {
    if (!args.empty()) {
        throw ShellError("history: too many arguments");
    }
    for (size_t i = 0; i < entries.size(); ++i) {
        out << (i + 1) << "  " << entries[i] << "\n";
    }
}

HelpCommand::HelpCommand(const std::map<std::string, std::shared_ptr<Command>>& commands)
    : cmdMap(commands) {}

std::string HelpCommand::getName() const { return "help"; }

std::string HelpCommand::getDescription() const { return "list available commands and descriptions"; }

void HelpCommand::execute(FileSystem&,
                          const std::vector<std::string>& args,
                          std::istream&,
                          std::ostream& out) {
    if (!args.empty()) {
        throw ShellError("help: too many arguments");
    }
    for (const auto& pair : cmdMap) {
        out << pair.first << " - " << pair.second->getDescription() << "\n";
    }
}

ClearCommand::ClearCommand() {}

std::string ClearCommand::getName() const { return "clear"; }

std::string ClearCommand::getDescription() const { return "clear the terminal screen"; }

void ClearCommand::execute(FileSystem&,
                           const std::vector<std::string>& args,
                           std::istream&,
                           std::ostream& out) {
    if (!args.empty()) {
        throw ShellError("clear: too many arguments");
    }
    out << "\033[2J\033[H";
}
