// Automated tests for the Linux simulator (phase 1).
// Build & run:  make test
#include "Shell.h"
#include "Wildcard.h"
#include "ExitCommand.h"
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int failures = 0;
int checks = 0;

#define CHECK_EQ(actual, expected)                                                        \
    do {                                                                                  \
        ++checks;                                                                         \
        const std::string a_ = (actual);                                                  \
        const std::string e_ = (expected);                                                \
        if (a_ != e_) {                                                                   \
            ++failures;                                                                   \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << "\n    expected: ["   \
                      << e_ << "]\n    actual:   [" << a_ << "]\n";                       \
        }                                                                                 \
    } while (0)

#define CHECK(cond)                                                                       \
    do {                                                                                  \
        ++checks;                                                                         \
        if (!(cond)) {                                                                    \
            ++failures;                                                                   \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n";     \
        }                                                                                 \
    } while (0)

struct Result {
    std::string out;
    std::string err;  // message of the thrown ShellError ("" if none)
};

// Runs one command line the same way Shell::run does, but captures output.
Result run(Shell& shell, const std::string& line, const std::string& input = "") {
    std::istringstream in(input);
    std::ostringstream out, err;
    Result r;
    try {
        shell.executeLine(line, in, out, err);
    } catch (const ShellError& e) {
        r.err = e.what();
    }
    r.out = out.str();
    return r;
}

// ---------------------------------------------------------------- tests

void testNodeTreeAndMoveDoesNotCopy() {
    Directory root;
    auto dir = std::make_shared<Directory>(&root);
    root.addChild("docs", dir);
    auto file = std::make_shared<File>(dir.get(), "hello world");
    dir->addChild("note.txt", file);

    CHECK(root.isDirectory());
    CHECK(!file->isDirectory());
    CHECK(file->getSize() == 11);
    CHECK(dir->getSize() == 4096);
    CHECK_EQ(file->getName(), "note.txt");   // name comes from the parent's map
    CHECK(file->getParent() == dir.get());

    Shell shell;
    std::string reason;
    bool notDir = false;
    Node* before = shell.getFileSystem().resolveNode("/home/ali/Documents/notes.txt", reason, notDir).get();
    run(shell, "mv Documents/notes.txt lab/renamed.txt");
    auto after = shell.getFileSystem().resolveNode("/home/ali/lab/renamed.txt", reason, notDir);
    CHECK(after.get() == before);  // the very same node, not a copy
    CHECK_EQ(after->getName(), "renamed.txt");
}

void testInitialStateAndPrompt() {
    Shell shell;
    CHECK_EQ(shell.getPrompt(), "ali@linux-sim:~$ ");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali\n");
    CHECK_EQ(run(shell, "ls -l Documents").out,
             "-     29 main.cpp\n-     21 notes.txt\n-     58 students.csv\n");
    CHECK_EQ(run(shell, "ls -l /etc").out,
             "-     30 fstab\n-     20 hosts\n-     27 passwd\n");
    CHECK_EQ(run(shell, "ls /root").out, "Downloads\n");
    CHECK_EQ(run(shell, "ls").out, "Desktop\nDocuments\nDownloads\nPictures\nlab\n");
}

void testPromptFollowsDirectory() {
    Shell shell;
    run(shell, "cd Documents");
    CHECK_EQ(shell.getPrompt(), "ali@linux-sim:~/Documents$ ");
    run(shell, "cd /etc");
    CHECK_EQ(shell.getPrompt(), "ali@linux-sim:/etc$ ");
    run(shell, "cd /");
    CHECK_EQ(shell.getPrompt(), "ali@linux-sim:/$ ");
}

void testPwdAndCd() {
    Shell shell;
    run(shell, "cd Documents");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali/Documents\n");
    run(shell, "cd ..");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali\n");
    run(shell, "cd ../../..");
    CHECK_EQ(run(shell, "pwd").out, "/\n");
    run(shell, "cd ..");  // parent of root is root
    CHECK_EQ(run(shell, "pwd").out, "/\n");
    run(shell, "cd ~/Desktop");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali/Desktop\n");
    run(shell, "cd .");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali/Desktop\n");
    run(shell, "cd");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali\n");
    run(shell, "cd /home/ali/lab/src/");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali/lab/src\n");
    run(shell, "cd ~");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali\n");
}

void testPwdAndCdErrors() {
    Shell shell;
    CHECK_EQ(run(shell, "pwd x").err, "pwd: too many arguments");
    CHECK_EQ(run(shell, "cd nope").err, "cd: nope: No such file or directory");
    CHECK_EQ(run(shell, "cd Documents/notes.txt").err, "cd: Documents/notes.txt: Not a directory");
    CHECK_EQ(run(shell, "cd Documents/notes.txt/x").err, "cd: Documents/notes.txt/x: Not a directory");
    CHECK_EQ(run(shell, "cd a b").err, "cd: too many arguments");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali\n");  // failed cd does not move
}

void testLsOptionsAndErrors() {
    Shell shell;
    CHECK_EQ(run(shell, "ls -a").out,
             ".\n..\n.bashrc\nDesktop\nDocuments\nDownloads\nPictures\nlab\n");
    CHECK_EQ(run(shell, "ls -la Documents").out,
             "d   4096 .\nd   4096 ..\n-     29 main.cpp\n-     21 notes.txt\n-     58 students.csv\n");
    CHECK_EQ(run(shell, "ls -l -a Desktop").out, "d   4096 .\nd   4096 ..\n");
    CHECK_EQ(run(shell, "ls Desktop").out, "");  // empty directory
    CHECK_EQ(run(shell, "ls Documents/main.cpp").out, "Documents/main.cpp\n");
    CHECK_EQ(run(shell, "ls -x").err, "ls: invalid option -- 'x'");
    CHECK_EQ(run(shell, "ls nope").err, "ls: cannot access 'nope': No such file or directory");
    CHECK_EQ(run(shell, "ls Documents/notes.txt/x").err,
             "ls: cannot access 'Documents/notes.txt/x': Not a directory");
}

void testLsMultipleArguments() {
    Shell shell;
    CHECK_EQ(run(shell, "ls -l lab/src /etc/hosts").out,
             "-     20 /etc/hosts\n\nlab/src:\n-      0 x.py\n");
    // an invalid operand suppresses all output
    Result r = run(shell, "ls Documents nope");
    CHECK_EQ(r.out, "");
    CHECK_EQ(r.err, "ls: cannot access 'nope': No such file or directory");
    // two directories: headings, blank line between
    CHECK_EQ(run(shell, "ls Desktop lab/src").out, "Desktop:\n\nlab/src:\nx.py\n");
}

void testFileCommand() {
    Shell shell;
    CHECK_EQ(run(shell, "file Documents Documents/main.cpp Documents/students.csv lab/a.txt").out,
             "Documents: directory\nDocuments/main.cpp: C++ source, ASCII text\n"
             "Documents/students.csv: ASCII text\nlab/a.txt: empty\n");
    CHECK_EQ(run(shell, "file").err, "file: missing operand");
    CHECK_EQ(run(shell, "file nope").err, "file: cannot open 'nope' (No such file or directory)");
    CHECK_EQ(run(shell, "file Documents/notes.txt/x").err,
             "file: cannot open 'Documents/notes.txt/x' (Not a directory)");
    Result r = run(shell, "file Documents nope");
    CHECK_EQ(r.out, "");  // errors are detected before any output
}

void testWildcardMatching() {
    CHECK(WildcardExpander::matchPattern("*.cpp", "main.cpp"));
    CHECK(WildcardExpander::matchPattern("name??.*", "name01.txt"));
    CHECK(WildcardExpander::matchPattern("[abc][defg]??.py", "ad12.py"));
    CHECK(!WildcardExpander::matchPattern("[abc][defg]??.py", "name02.py"));
    CHECK(WildcardExpander::matchPattern("[!a]*", "b.txt"));
    CHECK(!WildcardExpander::matchPattern("[!a]*", "a.txt"));
    CHECK(!WildcardExpander::matchPattern("*", ".hidden"));   // hidden needs leading '.'
    CHECK(WildcardExpander::matchPattern(".*", ".hidden"));
}

void testWildcardExpansionInShell() {
    Shell shell;
    run(shell, "cd lab");
    CHECK_EQ(run(shell, "ls *.txt").out, "Zed.txt\na.txt\nb.txt\nname01.txt\nnotes.txt\n");
    CHECK_EQ(run(shell, "ls name??.*").out, "name01.txt\nname02.py\nnameab.py\n");
    CHECK_EQ(run(shell, "ls [abc][defg]??.py").out, "ad12.py\nbg9x.py\n");
    CHECK_EQ(run(shell, "ls .*").out, ".hidden\n");
    CHECK_EQ(run(shell, "ls src/*.py").out, "src/x.py\n");
    CHECK_EQ(run(shell, "ls *.xyz").err, "ls: cannot access '*.xyz': No such file or directory");
    // `ls *` lists files first, then the src directory with a heading
    CHECK_EQ(run(shell, "ls *").out,
             "Zed.txt\na.txt\nad12.py\nb.txt\nbg9x.py\nmain.cpp\nname01.txt\nname02.py\n"
             "nameab.py\nnotes.txt\n\nsrc:\nx.py\n");
    run(shell, "cd ~/Documents");
    run(shell, "mv ../lab/*.py .");
    CHECK_EQ(run(shell, "ls *.py").out, "ad12.py\nbg9x.py\nname02.py\nnameab.py\n");
}

void testMvRenameMoveAndVerbose() {
    Shell shell;
    CHECK_EQ(run(shell, "mv -v Documents/students.csv lab/s.csv").out,
             "renamed 'Documents/students.csv' -> 'lab/s.csv'\n");
    CHECK_EQ(run(shell, "ls lab/s.csv").out, "lab/s.csv\n");
    run(shell, "mv Documents/notes.txt Pictures");
    CHECK_EQ(run(shell, "ls Pictures").out, "notes.txt\n");
    run(shell, "mv Pictures Desktop");   // directory moved into directory
    CHECK_EQ(run(shell, "ls Desktop/Pictures").out, "notes.txt\n");
    run(shell, "mv Documents/main.cpp lab/src/m.cpp");
    CHECK_EQ(run(shell, "ls -l lab/src").out, "-     29 m.cpp\n-      0 x.py\n");
    // several sources into a directory
    run(shell, "mv lab/a.txt lab/b.txt Downloads");
    CHECK_EQ(run(shell, "ls Downloads").out, "a.txt\nb.txt\n");
}

void testMvErrors() {
    Shell shell;
    CHECK_EQ(run(shell, "mv").err, "mv: missing file operand");
    CHECK_EQ(run(shell, "mv a").err, "mv: missing destination file operand after 'a'");
    CHECK_EQ(run(shell, "mv Documents/students.csv Pictures").err, "");
    CHECK_EQ(run(shell, "mv Documents/students.csv Pictures").err,
             "mv: cannot stat 'Documents/students.csv': No such file or directory");
    CHECK_EQ(run(shell, "mv lab lab/src/z").err,
             "mv: cannot move 'lab' to a subdirectory of itself, 'lab/src/z'");
    CHECK_EQ(run(shell, "mv lab/a.txt lab/b.txt Documents/main.cpp").err,
             "mv: target 'Documents/main.cpp' is not a directory");
    CHECK_EQ(run(shell, "mv . Pictures").err,
             "mv: cannot move '.' to 'Pictures': Device or resource busy");
    CHECK_EQ(run(shell, "mv / Pictures").err,
             "mv: cannot move '/' to 'Pictures': Device or resource busy");
    CHECK_EQ(run(shell, "mv Documents/main.cpp nope/x").err,
             "mv: cannot move 'Documents/main.cpp' to 'nope/x': No such file or directory");
    CHECK_EQ(run(shell, "mv Documents/main.cpp Documents/main.cpp").err,
             "mv: 'Documents/main.cpp' and 'Documents/main.cpp' are the same file");
    CHECK_EQ(run(shell, "mv Documents lab/notes.txt").err,
             "mv: cannot overwrite non-directory 'lab/notes.txt' with directory 'Documents'");
    CHECK_EQ(run(shell, "mv /home/reza/Downloads /home/milad").err,
             "mv: cannot move '/home/reza/Downloads' to '/home/milad/Downloads': Directory not empty");
    CHECK_EQ(run(shell, "mv Documents/notes.txt Documents").err,
             "mv: 'Documents/notes.txt' and 'Documents/notes.txt' are the same file");
}

void testMvOverwriteModes() {
    Shell shell;
    // default: overwrite silently
    run(shell, "mv lab/a.txt lab/b.txt");
    CHECK_EQ(run(shell, "ls lab/a.txt").err, "ls: cannot access 'lab/a.txt': No such file or directory");
    // -n: skip silently
    run(shell, "mv Documents/notes.txt lab/notes.txt");  // overwrites empty one
    CHECK_EQ(run(shell, "ls -l lab/notes.txt").out, "-     21 lab/notes.txt\n");
    CHECK_EQ(run(shell, "mv -n Documents/main.cpp lab/main.cpp").out, "");
    CHECK_EQ(run(shell, "ls -l lab/main.cpp Documents/main.cpp").out,
             "-      0 lab/main.cpp\n-     29 Documents/main.cpp\n");
    // -i: answer n then y
    Result r = run(shell, "mv -i Documents/main.cpp lab/main.cpp", "n\n");
    CHECK_EQ(r.out, "mv: overwrite 'lab/main.cpp'? ");
    CHECK_EQ(run(shell, "ls -l Documents/main.cpp").out, "-     29 Documents/main.cpp\n");
    run(shell, "mv -i Documents/main.cpp lab/main.cpp", "y\n");
    CHECK_EQ(run(shell, "ls -l lab/main.cpp").out, "-     29 lab/main.cpp\n");
    // last of -i/-f/-n wins
    run(shell, "mv -n -f lab/notes.txt lab/Zed.txt");
    CHECK_EQ(run(shell, "ls -l lab/Zed.txt").out, "-     21 lab/Zed.txt\n");
}

void testNano() {
    Shell shell;
    Result r = run(shell, "nano hello.txt", "Hello\nWorld\n:wq\n");
    CHECK_EQ(r.out, "[nano] saved 'hello.txt' (12 bytes)\n");
    CHECK_EQ(run(shell, "ls -l hello.txt").out, "-     12 hello.txt\n");
    // appending to an existing file
    r = run(shell, "nano hello.txt", "!\n:wq\n");
    CHECK_EQ(r.out, "[nano] saved 'hello.txt' (14 bytes)\n");
    // :q and EOF do not save
    r = run(shell, "nano ignored.txt", "text\n:q\n");
    CHECK_EQ(r.out, "");
    CHECK(!run(shell, "ls ignored.txt").err.empty());
    r = run(shell, "nano ignored2.txt", "text\n");
    CHECK(!run(shell, "ls ignored2.txt").err.empty());
    // errors
    CHECK_EQ(run(shell, "nano Documents").err, "nano: Documents: Is a directory");
    CHECK_EQ(run(shell, "nano nope/x.txt").err, "nano: nope/x.txt: No such file or directory");
    CHECK_EQ(run(shell, "nano Documents/notes.txt/x").err, "nano: Documents/notes.txt/x: Not a directory");
    CHECK_EQ(run(shell, "nano").err, "nano: missing file operand");
    CHECK_EQ(run(shell, "nano a b").err, "nano: too many arguments");
}

void testShellErrorsAndExit() {
    Shell shell;
    CHECK_EQ(run(shell, "foo").err, "bash: foo: command not found");
    CHECK_EQ(run(shell, "   ").err, "");   // blank line is ignored
    CHECK_EQ(run(shell, "exit 1").err, "exit: too many arguments");
    bool exited = false;
    try {
        std::istringstream in;
        std::ostringstream out, err;
        shell.executeLine("exit", in, out, err);
    } catch (const ExitException&) {
        exited = true;
    }
    CHECK(exited);
    // `run` loop: error is reported on err stream, prompt printed again, exit is silent
    std::istringstream in("foo\npwd\nexit\n");
    std::ostringstream out, err;
    Shell loop;
    loop.run(in, out, err);
    CHECK_EQ(err.str(), "bash: foo: command not found\n");
    CHECK_EQ(out.str(),
             "ali@linux-sim:~$ ali@linux-sim:~$ /home/ali\nali@linux-sim:~$ ");
}

void testTildeExpansion() {
    Shell shell;
    CHECK_EQ(run(shell, "ls ~/lab/src").out, "x.py\n");
    run(shell, "cd /");
    CHECK_EQ(run(shell, "ls ~/Desktop").out, "");
    CHECK_EQ(run(shell, "cd ~/Documents").err, "");
    CHECK_EQ(run(shell, "pwd").out, "/home/ali/Documents\n");
}

// ---- creative features

void testCreativeLsReverse() {
    Shell shell;
    CHECK_EQ(run(shell, "ls -r").out, "lab\nPictures\nDownloads\nDocuments\nDesktop\n");
}

void testCreativeTree() {
    Shell shell;
    CHECK_EQ(run(shell, "tree lab/src").out, "lab/src\n`-- x.py\n");
    CHECK_EQ(run(shell, "tree Documents").out,
             "Documents\n|-- main.cpp\n|-- notes.txt\n`-- students.csv\n");
    CHECK_EQ(run(shell, "tree nope").err, "tree: nope: No such file or directory");
}

void testCreativeHistoryHelpClear() {
    Shell shell;
    run(shell, "pwd");
    run(shell, "ls");
    CHECK_EQ(run(shell, "history").out, "1  pwd\n2  ls\n3  history\n");
    std::string help = run(shell, "help").out;
    CHECK(help.find("pwd - ") != std::string::npos);
    CHECK(help.find("mv - ") != std::string::npos);
    CHECK_EQ(run(shell, "clear").out, "\033[2J\033[H");
}

void testCreativeColorIsOptIn() {
    Shell plain;
    CHECK(run(plain, "ls").out.find("\033[") == std::string::npos);
    Shell color(true);
    CHECK(run(color, "ls").out.find("\033[34mDesktop") != std::string::npos);
}

}  // namespace

int main() {
    struct T { const char* name; void (*fn)(); };
    const std::vector<T> tests = {
        {"node tree / mv does not copy", testNodeTreeAndMoveDoesNotCopy},
        {"initial state & prompt", testInitialStateAndPrompt},
        {"prompt follows directory", testPromptFollowsDirectory},
        {"pwd and cd", testPwdAndCd},
        {"pwd/cd errors", testPwdAndCdErrors},
        {"ls options and errors", testLsOptionsAndErrors},
        {"ls multiple arguments", testLsMultipleArguments},
        {"file command", testFileCommand},
        {"wildcard matching", testWildcardMatching},
        {"wildcard expansion in shell", testWildcardExpansionInShell},
        {"mv rename/move/verbose", testMvRenameMoveAndVerbose},
        {"mv errors", testMvErrors},
        {"mv overwrite modes", testMvOverwriteModes},
        {"nano", testNano},
        {"shell errors and exit", testShellErrorsAndExit},
        {"tilde expansion", testTildeExpansion},
        {"creative: ls -r", testCreativeLsReverse},
        {"creative: tree", testCreativeTree},
        {"creative: history/help/clear", testCreativeHistoryHelpClear},
        {"creative: color is opt-in", testCreativeColorIsOptIn},
    };
    for (const auto& t : tests) {
        int before = failures;
        t.fn();
        std::cout << (failures == before ? "[PASS] " : "[FAIL] ") << t.name << "\n";
    }
    std::cout << tests.size() << " tests, " << checks << " checks, " << failures << " failed\n";
    return failures == 0 ? 0 : 1;
}
