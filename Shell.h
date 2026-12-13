#ifndef SHELL_H
#define SHELL_H

#include "Command.h"
#include "FileSystem.h"
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

class Shell {
private:
    FileSystem fs;
    std::map<std::string, std::shared_ptr<Command>> commands;

    void registerDefaultCommands();
    std::vector<std::string> tokenize(const std::string& line) const;
    std::string expandHome(const std::string& token) const;
    std::vector<std::string> expandArguments(const std::vector<std::string>& rawArgs) const;

public:
    Shell();
    void registerCommand(const std::shared_ptr<Command>& cmd);
    void executeLine(const std::string& line, std::istream& in, std::ostream& out, std::ostream& err);
    void run(std::istream& in, std::ostream& out, std::ostream& err);
    FileSystem& getFileSystem();
    const std::map<std::string, std::shared_ptr<Command>>& getCommands() const;
};

#endif
