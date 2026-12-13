#include "CdCommand.h"
#include "Command.h"
#include "CreativeCommands.h"
#include "ExitCommand.h"
#include "FileCommand.h"
#include "FileSystem.h"
#include "LsCommand.h"
#include "MvCommand.h"
#include "NanoCommand.h"
#include "Node.h"
#include "PwdCommand.h"
#include "Shell.h"
#include "Wildcard.h"
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
void runLine(Shell& shell, const std::string& line, std::string& outStr, std::string& errStr) {
    std::istringstream iss("");
    std::ostringstream oss;
    std::ostringstream ess;
    try {
        shell.executeLine(line, iss, oss, ess);
    } catch (const ExitException&) {
        throw;
    } catch (const std::exception& ex) {
        ess << ex.what() << "\n";
    }
    outStr = oss.str();
    errStr = ess.str();
}

void testNodeAndHierarchy() {
    auto root = std::make_shared<Directory>("/", nullptr);
    auto dir = std::make_shared<Directory>("docs", root.get());
    auto file = std::make_shared<File>("note.txt", dir.get(), "hello world");
    assert(root->isDirectory());
    assert(!root->isFile());
    assert(file->isFile());
    assert(!file->isDirectory());
    assert(file->getContent() == "hello world");
    assert(file->getSize() == 11);
    file->setContent("abc");
    assert(file->getSize() == 3);
}

void testPathResolutionAndWildcards() {
    Shell shell;
    std::string out, err;
    runLine(shell, "pwd", out, err);
    assert(out == "/home/ali\n");
    runLine(shell, "cd ..", out, err);
    runLine(shell, "pwd", out, err);
    assert(out == "/home\n");
    runLine(shell, "cd -", out, err);
    runLine(shell, "pwd", out, err);
    assert(out == "/home/ali\n");
    runLine(shell, "cd ~", out, err);
    runLine(shell, "pwd", out, err);
    assert(out == "/home/ali\n");

    assert(WildcardExpander::matchPattern("report1.txt", "report?.txt"));
    assert(WildcardExpander::matchPattern("main.cpp", "*.cpp"));
    assert(WildcardExpander::matchPattern("file2.txt", "file[0-9].txt"));
    assert(!WildcardExpander::matchPattern("fileA.txt", "file[0-9].txt"));
}

void testCommandsAndNanoMv() {
    Shell shell;
    std::string out, err;

    std::istringstream nanoIn("line 1\nline 2\n:wq\n");
    std::ostringstream nanoOut;
    shell.executeLine("nano hello.txt", nanoIn, nanoOut, err);

    runLine(shell, "file hello.txt", out, err);
    assert(out == "hello.txt: ASCII text\n");

    runLine(shell, "ls", out, err);
    assert(out == "hello.txt\n");

    runLine(shell, "mv hello.txt moved.txt", out, err);
    runLine(shell, "ls", out, err);
    assert(out == "moved.txt\n");

    runLine(shell, "history", out, err);
    assert(!out.empty());

    runLine(shell, "help", out, err);
    assert(out.find("pwd") != std::string::npos);
    assert(out.find("nano") != std::string::npos);
}

void testErrorsAndExit() {
    Shell shell;
    std::string out, err;
    try {
    } catch (...) {}
    bool threwShellError = false;
    try {
        std::istringstream in("");
        std::ostringstream o;
        shell.executeLine("cd /nonexistent", in, o, std::cerr);
    } catch (const ShellError&) {
        threwShellError = true;
    }
    assert(threwShellError);

    bool threwExit = false;
    try {
        std::istringstream in("");
        std::ostringstream o;
        shell.executeLine("exit", in, o, std::cerr);
    } catch (const ExitException&) {
        threwExit = true;
    }
    assert(threwExit);
}
}

int main() {
    testNodeAndHierarchy();
    testPathResolutionAndWildcards();
    testCommandsAndNanoMv();
    testErrorsAndExit();
    std::cout << "All tests passed successfully.\n";
    return 0;
}
