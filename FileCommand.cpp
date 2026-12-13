#include "FileCommand.h"
#include <string>
#include <vector>

namespace {
bool endsWith(const std::string& str, const std::string& suffix) {
    if (str.size() < suffix.size()) {
        return false;
    }
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string detectFileType(const std::string& name, const std::shared_ptr<Node>& node) {
    if (node->isDirectory()) {
        return "directory";
    }
    if (node->getSize() == 0) {
        return "empty";
    }
    if (endsWith(name, ".cpp") || endsWith(name, ".h")) {
        return "C++ source, ASCII text";
    }
    return "ASCII text";
}
}

std::string FileCommand::getName() const {
    return "file";
}

std::string FileCommand::getDescription() const {
    return "determine file type";
}

void FileCommand::execute(FileSystem& fs,
                          const std::vector<std::string>& args,
                          std::istream&,
                          std::ostream& out) {
    if (args.empty()) {
        throw ShellError("file: missing operand");
    }

    std::vector<std::string> linesToPrint;
    linesToPrint.reserve(args.size());

    for (const auto& path : args) {
        std::string reason;
        bool notDir = false;
        auto node = fs.resolveNode(path, reason, notDir);
        if (!node) {
            throw ShellError("file: cannot open '" + path + "' (" + reason + ")");
        }
        std::string typeStr = detectFileType(node->getName(), node);
        linesToPrint.push_back(path + ": " + typeStr);
    }

    for (const auto& line : linesToPrint) {
        out << line << "\n";
    }
}
