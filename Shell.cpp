#include "Shell.h"
#include "CdCommand.h"
#include "CreativeCommands.h"
#include "ExitCommand.h"
#include "FileCommand.h"
#include "LsCommand.h"
#include "MvCommand.h"
#include "NanoCommand.h"
#include "PwdCommand.h"
#include "Wildcard.h"

Shell::Shell(bool color) : colorEnabled(color) {
    registerDefaultCommands();
}

void Shell::registerCommand(const std::shared_ptr<Command>& cmd) {
    if (cmd) {
        commands[cmd->getName()] = cmd;
    }
}

std::string Shell::getPrompt() const {
    return fs.getUsername() + "@" + fs.getHostname() + ":" + fs.getPromptPath() + "$ ";
}

void Shell::registerDefaultCommands() {
    registerCommand(std::make_shared<PwdCommand>());
    registerCommand(std::make_shared<CdCommand>());
    registerCommand(std::make_shared<LsCommand>(colorEnabled));
    registerCommand(std::make_shared<FileCommand>());
    registerCommand(std::make_shared<MvCommand>());
    registerCommand(std::make_shared<NanoCommand>());
    registerCommand(std::make_shared<ExitCommand>());
    registerCommand(std::make_shared<TreeCommand>(colorEnabled));
    registerCommand(std::make_shared<HistoryCommand>(history));
    registerCommand(std::make_shared<HelpCommand>(commands));
    registerCommand(std::make_shared<ClearCommand>());
}

std::vector<std::string> Shell::tokenize(const std::string& line) const {
    std::vector<std::string> tokens;
    std::string current;
    for (char ch : line) {
        if (ch == ' ' || ch == '\t' || ch == '\r') {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

std::string Shell::expandHome(const std::string& token) const {
    std::string homePath = "/home/" + fs.getUsername();
    if (token == "~") {
        return homePath;
    }
    if (token.size() >= 2 && token[0] == '~' && token[1] == '/') {
        return homePath + token.substr(1);
    }
    return token;
}

std::vector<std::string> Shell::expandArguments(const std::vector<std::string>& rawArgs) const {
    std::vector<std::string> result;
    for (const auto& arg : rawArgs) {
        std::string homeExpanded = expandHome(arg);
        if (WildcardExpander::hasWildcard(homeExpanded)) {
            std::vector<std::string> expanded = WildcardExpander::expand(fs, homeExpanded);
            result.insert(result.end(), expanded.begin(), expanded.end());
        } else {
            result.push_back(homeExpanded);
        }
    }
    return result;
}

void Shell::executeLine(const std::string& line,
                        std::istream& in,
                        std::ostream& out,
                        std::ostream&) {
    std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty()) {
        return;
    }

    history.push_back(line);

    const std::string& cmdName = tokens[0];
    auto it = commands.find(cmdName);
    if (it == commands.end()) {
        throw ShellError("bash: " + cmdName + ": command not found");
    }

    std::vector<std::string> rawArgs(tokens.begin() + 1, tokens.end());
    std::vector<std::string> finalArgs = expandArguments(rawArgs);
    it->second->execute(fs, finalArgs, in, out);
}

void Shell::run(std::istream& in, std::ostream& out, std::ostream& err) {
    std::string line;
    while (true) {
        out << getPrompt();
        if (!std::getline(in, line)) {
            break;
        }
        bool onlyWhitespace = true;
        for (char ch : line) {
            if (ch != ' ' && ch != '\t' && ch != '\r') {
                onlyWhitespace = false;
                break;
            }
        }
        if (onlyWhitespace) {
            continue;
        }
        try {
            executeLine(line, in, out, err);
        } catch (const ExitException&) {
            break;
        } catch (const std::exception& ex) {
            if (colorEnabled) {
                err << "\033[31m" << ex.what() << "\033[0m\n";
            } else {
                err << ex.what() << "\n";
            }
        }
    }
}

FileSystem& Shell::getFileSystem() {
    return fs;
}

const std::map<std::string, std::shared_ptr<Command>>& Shell::getCommands() const {
    return commands;
}

const std::vector<std::string>& Shell::getHistory() const {
    return history;
}
