#ifndef CREATIVE_COMMANDS_H
#define CREATIVE_COMMANDS_H

#include "Command.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

class TreeCommand : public Command {
private:
    bool useColor;

public:
    explicit TreeCommand(bool colorEnabled = false);
    void setColorEnabled(bool enabled);
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

class HistoryCommand : public Command {
private:
    const std::vector<std::string>& entries;

public:
    explicit HistoryCommand(const std::vector<std::string>& historyEntries);
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

class HelpCommand : public Command {
private:
    const std::map<std::string, std::shared_ptr<Command>>& cmdMap;

public:
    explicit HelpCommand(const std::map<std::string, std::shared_ptr<Command>>& commands);
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

class ClearCommand : public Command {
public:
    std::string getName() const override;
    std::string getDescription() const override;
    void execute(FileSystem& fs,
                 const std::vector<std::string>& args,
                 std::istream& in,
                 std::ostream& out) override;
};

#endif
