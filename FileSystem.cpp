#include "FileSystem.h"
#include <vector>

FileSystem::FileSystem(const std::string& user, const std::string& host)
    : username(user), hostname(host) {
    root = std::make_shared<Directory>("", nullptr);
    currentDir = root.get();
    homeDir = root.get();
    setupInitialState();
}

std::shared_ptr<Directory> FileSystem::ensureDirectory(Directory* parent, const std::string& dirName) {
    auto existing = parent->getChild(dirName);
    if (existing && existing->isDirectory()) {
        return std::static_pointer_cast<Directory>(existing);
    }
    auto dir = std::make_shared<Directory>(dirName, parent);
    parent->addChild(dirName, dir);
    return dir;
}

std::shared_ptr<File> FileSystem::ensureFile(Directory* parent, const std::string& fileName, const std::string& content) {
    auto existing = parent->getChild(fileName);
    if (existing && !existing->isDirectory()) {
        auto file = std::static_pointer_cast<File>(existing);
        file->setContent(content);
        return file;
    }
    auto file = std::make_shared<File>(fileName, parent, content);
    parent->addChild(fileName, file);
    return file;
}

void FileSystem::setupInitialState() {
    root = std::make_shared<Directory>("", nullptr);

    auto binDir = ensureDirectory(root.get(), "bin");
    auto etcDir = ensureDirectory(root.get(), "etc");
    auto homeRoot = ensureDirectory(root.get(), "home");
    auto tmpDir = ensureDirectory(root.get(), "tmp");
    auto usrDir = ensureDirectory(root.get(), "usr");
    auto varDir = ensureDirectory(root.get(), "var");

    (void)binDir;
    (void)tmpDir;
    ensureDirectory(usrDir.get(), "bin");
    ensureDirectory(varDir.get(), "log");

    ensureFile(etcDir.get(), "passwd", "ali:x:1000:1000\nroot:x:0:0\n");
    ensureFile(etcDir.get(), "hosts", "127.0.0.1 localhost\n");
    ensureFile(etcDir.get(), "fstab", "/dev/sda1 / ext4 defaults 0 1\n");

    auto aliDir = ensureDirectory(homeRoot.get(), "ali");
    auto miladDir = ensureDirectory(homeRoot.get(), "milad");
    auto rezaDir = ensureDirectory(homeRoot.get(), "reza");
    auto rootUserDir = ensureDirectory(homeRoot.get(), "root");

    ensureDirectory(miladDir.get(), "Downloads");
    ensureDirectory(rezaDir.get(), "Downloads");
    ensureDirectory(rootUserDir.get(), "Downloads");

    homeDir = aliDir.get();
    currentDir = aliDir.get();

    ensureFile(aliDir.get(), ".bashrc", "# bashrc\n");
    ensureDirectory(aliDir.get(), "Desktop");
    auto docsDir = ensureDirectory(aliDir.get(), "Documents");
    ensureDirectory(aliDir.get(), "Downloads");
    ensureDirectory(aliDir.get(), "Pictures");
    auto labDir = ensureDirectory(aliDir.get(), "lab");

    ensureFile(docsDir.get(), "notes.txt", "line 1\nline 2\nline 3\n");
    ensureFile(docsDir.get(), "students.csv", "Name, Age, City\nAli, 20, Tehran\nSara, 22, Shiraz\nAmir, 19, Tabriz\n");
    ensureFile(docsDir.get(), "main.cpp", "int main() {\nreturn 0;\n}\n");

    ensureFile(labDir.get(), ".hidden", "");
    ensureFile(labDir.get(), "Zed.txt", "");
    ensureFile(labDir.get(), "a.txt", "");
    ensureFile(labDir.get(), "ad12.py", "");
    ensureFile(labDir.get(), "b.txt", "");
    ensureFile(labDir.get(), "bg9x.py", "");
    ensureFile(labDir.get(), "main.cpp", "");
    ensureFile(labDir.get(), "name01.txt", "");
    ensureFile(labDir.get(), "name02.py", "");
    ensureFile(labDir.get(), "nameab.py", "");
    ensureFile(labDir.get(), "notes.txt", "");

    auto srcDir = ensureDirectory(labDir.get(), "src");
    ensureFile(srcDir.get(), "x.py", "");
}

Directory* FileSystem::getRoot() const {
    return root.get();
}

Directory* FileSystem::getCurrentDir() const {
    return currentDir;
}

Directory* FileSystem::getHomeDir() const {
    return homeDir;
}

void FileSystem::setCurrentDir(Directory* dir) {
    if (dir) {
        currentDir = dir;
    }
}

const std::string& FileSystem::getUsername() const {
    return username;
}

const std::string& FileSystem::getHostname() const {
    return hostname;
}

std::string FileSystem::getPromptPath() const {
    if (currentDir == homeDir) {
        return "~";
    }
    if (currentDir == root.get()) {
        return "/";
    }

    std::string fullPath = getAbsolutePath(currentDir);
    std::string homePath = "/home/" + username;
    if (currentDir != homeDir && fullPath.rfind(homePath + "/", 0) == 0) {
        return "~" + fullPath.substr(homePath.size());
    }
    return fullPath;
}

std::string FileSystem::getAbsolutePath(Directory* dir) const {
    if (!dir || dir == root.get()) {
        return "/";
    }

    std::string path;
    Directory* curr = dir;
    while (curr != nullptr && curr != root.get()) {
        Directory* parent = curr->getParent();
        if (!parent) {
            break;
        }
        auto child = parent->getChild(curr->getName());
        std::string segment = child ? child->getName() : curr->getName();
        path = "/" + segment + path;
        curr = parent;
    }
    return path.empty() ? "/" : path;
}

std::shared_ptr<Node> FileSystem::resolveNode(const std::string& path,
                                              std::string& outErrorReason,
                                              bool& outNotDir) const {
    outErrorReason.clear();
    outNotDir = false;

    Directory* curr = (!path.empty() && path[0] == '/') ? root.get() : currentDir;
    if (!curr) {
        curr = root.get();
    }

    std::vector<std::string> parts;
    std::string token;
    for (size_t i = 0; i <= path.size(); ++i) {
        if (i == path.size() || path[i] == '/') {
            if (!token.empty() && token != ".") {
                parts.push_back(token);
            }
            token.clear();
        } else {
            token.push_back(path[i]);
        }
    }

    if (parts.empty()) {
        if (curr == root.get()) {
            return root;
        }
        Directory* parent = curr->getParent();
        if (parent) {
            auto found = parent->getChild(curr->getName());
            if (found) {
                return found;
            }
        }
        return root;
    }

    for (size_t i = 0; i < parts.size(); ++i) {
        const std::string& part = parts[i];
        bool isLast = (i + 1 == parts.size());

        if (part == "..") {
            if (curr != root.get() && curr->getParent() != nullptr) {
                curr = curr->getParent();
            }
            if (isLast) {
                if (curr == root.get()) {
                    return root;
                }
                Directory* parent = curr->getParent();
                if (parent) {
                    auto found = parent->getChild(curr->getName());
                    if (found) {
                        return found;
                    }
                }
                return root;
            }
            continue;
        }

        auto child = curr->getChild(part);
        if (!child) {
            outErrorReason = "No such file or directory";
            return nullptr;
        }

        if (isLast) {
            return child;
        }

        if (!child->isDirectory()) {
            outErrorReason = "Not a directory";
            outNotDir = true;
            return nullptr;
        }

        curr = std::static_pointer_cast<Directory>(child).get();
    }

    return nullptr;
}

std::shared_ptr<Directory> FileSystem::resolveDirectory(const std::string& path,
                                                        std::string& outErrorReason,
                                                        bool& outNotDir) const {
    auto node = resolveNode(path, outErrorReason, outNotDir);
    if (!node) {
        return nullptr;
    }
    if (!node->isDirectory()) {
        outErrorReason = "Not a directory";
        outNotDir = true;
        return nullptr;
    }
    return std::static_pointer_cast<Directory>(node);
}
