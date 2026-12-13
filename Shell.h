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
    std::vector<std::string> history;
    bool colorEnabled;

    void registerDefaultCommands();
    std::vector<std::string> tokenize(const std::string& line) const;
    std::string expandHome(const std::string& token) const;
    std::vector<std::string> expandArguments(const std::vector<std::string>& rawArgs) const;

public:
    explicit Shell(bool color = false);
    void registerCommand(const std::shared_ptr<Command>& cmd);
    std::string getPrompt() const;
    void executeLine(const std::string& line, std::istream& in, std::ostream& out, std::ostream& err);
    void run(std::istream& in, std::ostream& out, std::ostream& err);
    FileSystem& getFileSystem();
    const std::map<std::string, std::shared_ptr<Command>>& getCommands() const;
    const std::vector<std::string>& getHistory() const;
};

#endif
