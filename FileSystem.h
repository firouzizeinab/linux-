#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include "Node.h"
#include <memory>
#include <string>

class FileSystem {
private:
    std::shared_ptr<Directory> root;
    Directory* currentDir;
    Directory* homeDir;
    std::string username;
    std::string hostname;

    std::shared_ptr<Directory> ensureDirectory(Directory* parent, const std::string& dirName);
    std::shared_ptr<File> ensureFile(Directory* parent, const std::string& fileName, const std::string& content);

public:
    FileSystem(const std::string& user = "ali", const std::string& host = "linux-sim");

    void setupInitialState();

    Directory* getRoot() const;
    Directory* getCurrentDir() const;
    Directory* getHomeDir() const;
    void setCurrentDir(Directory* dir);

    const std::string& getUsername() const;
    const std::string& getHostname() const;
    std::string getPromptPath() const;
};

#endif
