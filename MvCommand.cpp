#include "MvCommand.h"
#include <string>
#include <vector>

namespace {
enum class OverwriteMode {
    Force,
    Interactive,
    NoClobber
};

bool isDescendantOrSelf(Directory* sourceDir, Directory* targetDir) {
    if (!sourceDir || !targetDir) {
        return false;
    }
    Directory* curr = targetDir;
    while (curr != nullptr) {
        if (curr == sourceDir) {
            return true;
        }
        curr = curr->getParent();
    }
    return false;
}

std::string stripTrailingSlashes(const std::string& path) {
    if (path == "/") {
        return "/";
    }
    size_t end = path.size();
    while (end > 1 && path[end - 1] == '/') {
        --end;
    }
    return path.substr(0, end);
}

std::string extractBaseName(const std::string& path) {
    std::string clean = stripTrailingSlashes(path);
    if (clean == "/") {
        return "/";
    }
    size_t pos = clean.find_last_of('/');
    if (pos == std::string::npos) {
        return clean;
    }
    return clean.substr(pos + 1);
}

std::string extractParentPath(const std::string& path, bool& hadSlash) {
    std::string clean = stripTrailingSlashes(path);
    if (clean == "/") {
        hadSlash = true;
        return "/";
    }
    size_t pos = clean.find_last_of('/');
    if (pos == std::string::npos) {
        hadSlash = false;
        return ".";
    }
    hadSlash = true;
    if (pos == 0) {
        return "/";
    }
    return clean.substr(0, pos);
}

std::string buildTargetPath(const std::string& destRaw,
                            bool destIsExistingDir,
                            const std::string& sourceName) {
    if (!destIsExistingDir) {
        return destRaw;
    }
    std::string cleanDest = stripTrailingSlashes(destRaw);
    if (cleanDest == "/") {
        return "/" + sourceName;
    }
    return cleanDest + "/" + sourceName;
}
}

std::string MvCommand::getName() const {
    return "mv";
}

std::string MvCommand::getDescription() const {
    return "move or rename files and directories";
}

void MvCommand::execute(FileSystem& fs,
                        const std::vector<std::string>& args,
                        std::istream& in,
                        std::ostream& out) {
    OverwriteMode mode = OverwriteMode::Force;
    bool verbose = false;
    std::vector<std::string> operands;

    for (const auto& arg : args) {
        if (arg.size() > 1 && arg[0] == '-') {
            for (size_t i = 1; i < arg.size(); ++i) {
                if (arg[i] == 'i') {
                    mode = OverwriteMode::Interactive;
                } else if (arg[i] == 'f') {
                    mode = OverwriteMode::Force;
                } else if (arg[i] == 'n') {
                    mode = OverwriteMode::NoClobber;
                } else if (arg[i] == 'v') {
                    verbose = true;
                } else {
                    throw ShellError("mv: invalid option -- '" + std::string(1, arg[i]) + "'");
                }
            }
        } else {
            operands.push_back(arg);
        }
    }

    if (operands.empty()) {
        throw ShellError("mv: missing file operand");
    }
    if (operands.size() == 1) {
        throw ShellError("mv: missing destination file operand after '" + operands[0] + "'");
    }

    const std::string& destRaw = operands.back();
    std::vector<std::string> sources(operands.begin(), operands.end() - 1);

    std::string destReason;
    bool destNotDir = false;
    auto destNode = fs.resolveNode(destRaw, destReason, destNotDir);
    bool destIsDir = (destNode != nullptr && destNode->isDirectory());

    if (sources.size() > 1 && !destIsDir) {
        throw ShellError("mv: target '" + destRaw + "' is not a directory");
    }

    for (const auto& srcRaw : sources) {
        std::string srcReason;
        bool srcNotDir = false;
        auto srcNode = fs.resolveNode(srcRaw, srcReason, srcNotDir);
        if (!srcNode) {
            throw ShellError("mv: cannot stat '" + srcRaw + "': " + srcReason);
        }

        std::string srcBase = extractBaseName(srcRaw);
        if (srcNode.get() == fs.getRoot() || srcBase == "." || srcBase == ".." || srcBase == "/") {
            throw ShellError("mv: cannot move '" + srcRaw + "' to '" + destRaw + "': Device or resource busy");
        }

        std::string targetPath = buildTargetPath(destRaw, destIsDir, srcBase);
        bool hadSlash = false;
        std::string targetParentPath = extractParentPath(targetPath, hadSlash);
        std::string newName = extractBaseName(targetPath);

        std::string parentReason;
        bool parentNotDir = false;
        auto targetParentNode = fs.resolveNode(targetParentPath, parentReason, parentNotDir);
        if (!targetParentNode) {
            throw ShellError("mv: cannot move '" + srcRaw + "' to '" + targetPath + "': " + parentReason);
        }
        if (!targetParentNode->isDirectory()) {
            throw ShellError("mv: cannot move '" + srcRaw + "' to '" + targetPath + "': Not a directory");
        }
        auto targetParentDir = std::static_pointer_cast<Directory>(targetParentNode);

        auto existingTarget = targetParentDir->getChild(newName);
        if (existingTarget && existingTarget.get() == srcNode.get()) {
            throw ShellError("mv: '" + srcRaw + "' and '" + targetPath + "' are the same file");
        }

        if (srcNode->isDirectory()) {
            auto srcDir = std::static_pointer_cast<Directory>(srcNode);
            if (isDescendantOrSelf(srcDir.get(), targetParentDir.get())) {
                throw ShellError("mv: cannot move '" + srcRaw + "' to a subdirectory of itself, '" + targetPath + "'");
            }
        }

        if (existingTarget) {
            bool srcIsDir = srcNode->isDirectory();
            bool targetIsDir = existingTarget->isDirectory();

            if (!srcIsDir && targetIsDir) {
                throw ShellError("mv: cannot overwrite directory '" + targetPath + "' with non-directory");
            }
            if (srcIsDir && !targetIsDir) {
                throw ShellError("mv: cannot overwrite non-directory '" + targetPath + "' with directory '" + srcRaw + "'");
            }
            if (srcIsDir && targetIsDir) {
                throw ShellError("mv: cannot move '" + srcRaw + "' to '" + targetPath + "': Directory not empty");
            }

            if (mode == OverwriteMode::NoClobber) {
                continue;
            }
            if (mode == OverwriteMode::Interactive) {
                out << "mv: overwrite '" << targetPath << "'? ";
                std::string answer;
                if (!std::getline(in, answer) || answer.empty() || (answer[0] != 'y' && answer[0] != 'Y')) {
                    continue;
                }
            }
            targetParentDir->removeChild(newName);
        }

        Directory* oldParent = srcNode->getParent();
        std::string oldName = srcNode->getName();
        if (oldParent) {
            oldParent->removeChild(oldName);
        }
        targetParentDir->addChild(newName, srcNode);

        if (verbose) {
            out << "renamed '" << srcRaw << "' -> '" << targetPath << "'\n";
        }
    }
}
