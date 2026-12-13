#include "CdCommand.h"

std::string CdCommand::getName() const {
    return "cd";
}

std::string CdCommand::getDescription() const {
    return "change the shell working directory";
}

void CdCommand::execute(FileSystem& fs,
                        const std::vector<std::string>& args,
                        std::istream&,
                        std::ostream&) {
    if (args.size() > 1) {
        throw ShellError("cd: too many arguments");
    }

    if (args.empty()) {
        fs.setCurrentDir(fs.getHomeDir());
        return;
    }

    const std::string& targetPath = args[0];
    std::string reason;
    bool notDir = false;
    auto dir = fs.resolveDirectory(targetPath, reason, notDir);
    if (!dir) {
        throw ShellError("cd: " + targetPath + ": " + reason);
    }

    fs.setCurrentDir(dir.get());
}
