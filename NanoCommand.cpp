#include "NanoCommand.h"
#include <string>

namespace {
std::string stripTrailingSlashesNano(const std::string& path) {
    if (path == "/") {
        return "/";
    }
    size_t end = path.size();
    while (end > 1 && path[end - 1] == '/') {
        --end;
    }
    return path.substr(0, end);
}

void splitParentAndName(const std::string& rawPath,
                        std::string& parentPath,
                        std::string& fileName) {
    std::string clean = stripTrailingSlashesNano(rawPath);
    size_t pos = clean.find_last_of('/');
    if (pos == std::string::npos) {
        parentPath = ".";
        fileName = clean;
    } else if (pos == 0) {
        parentPath = "/";
        fileName = clean.substr(1);
    } else {
        parentPath = clean.substr(0, pos);
        fileName = clean.substr(pos + 1);
    }
}
}

std::string NanoCommand::getName() const {
    return "nano";
}

std::string NanoCommand::getDescription() const {
    return "create or append to a text file";
}

void NanoCommand::execute(FileSystem& fs,
                          const std::vector<std::string>& args,
                          std::istream& in,
                          std::ostream& out) {
    if (args.empty()) {
        throw ShellError("nano: missing file operand");
    }
    if (args.size() > 1) {
        throw ShellError("nano: too many arguments");
    }

    const std::string& rawPath = args[0];
    std::string reason;
    bool notDir = false;
    auto existingNode = fs.resolveNode(rawPath, reason, notDir);

    std::shared_ptr<File> targetFile;
    std::shared_ptr<Directory> parentDir;
    std::string targetName;
    bool isNewFile = false;

    if (existingNode) {
        if (existingNode->isDirectory()) {
            throw ShellError("nano: " + rawPath + ": Is a directory");
        }
        targetFile = std::static_pointer_cast<File>(existingNode);
    } else {
        if (notDir) {
            throw ShellError("nano: " + rawPath + ": Not a directory");
        }
        std::string parentPath;
        splitParentAndName(rawPath, parentPath, targetName);
        if (targetName.empty() || targetName == "." || targetName == "..") {
            throw ShellError("nano: " + rawPath + ": Is a directory");
        }
        std::string parentReason;
        bool parentNotDir = false;
        auto parentNode = fs.resolveNode(parentPath, parentReason, parentNotDir);
        if (!parentNode) {
            throw ShellError("nano: " + rawPath + ": " + parentReason);
        }
        if (!parentNode->isDirectory()) {
            throw ShellError("nano: " + rawPath + ": Not a directory");
        }
        parentDir = std::static_pointer_cast<Directory>(parentNode);
        targetFile = std::make_shared<File>(parentDir.get(), "");
        isNewFile = true;
    }

    std::string buffer;
    std::string line;
    bool save = false;  // EOF behaves like ":q" (no save)
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line == ":wq") {
            save = true;
            break;
        }
        if (line == ":q") {
            return;
        }
        buffer += line + "\n";
    }

    if (!save) {
        return;
    }

    if (isNewFile) {
        parentDir->addChild(targetName, targetFile);
    }
    targetFile->setContent(targetFile->getContent() + buffer);
    out << "[nano] saved '" << rawPath << "' (" << targetFile->getSize() << " bytes)\n";
}
