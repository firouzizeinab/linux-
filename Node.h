#ifndef NODE_H
#define NODE_H

#include <map>
#include <memory>
#include <string>

class Directory;

// A node of the virtual file system tree. A node does NOT store its own name:
// the name is the key under which the parent directory stores it (this makes
// mv/rename trivial and prepares the project for links in later phases).
class Node {
private:
    Directory* parent;

public:
    explicit Node(Directory* parent);
    virtual ~Node() = default;

    // Looked up in the parent's children map ("" for the root).
    std::string getName() const;
    Directory* getParent() const;
    void setParent(Directory* newParent);

    virtual bool isDirectory() const = 0;
    virtual size_t getSize() const = 0;
};

class File : public Node {
private:
    std::string content;

public:
    explicit File(Directory* parent, const std::string& content = "");

    bool isDirectory() const override;
    size_t getSize() const override;

    const std::string& getContent() const;
    void setContent(const std::string& newContent);
    void appendLine(const std::string& line);
};

class Directory : public Node {
private:
    std::map<std::string, std::shared_ptr<Node>> children;

public:
    explicit Directory(Directory* parent = nullptr);

    bool isDirectory() const override;
    size_t getSize() const override;

    std::map<std::string, std::shared_ptr<Node>>& getChildren();
    const std::map<std::string, std::shared_ptr<Node>>& getChildren() const;

    bool hasChild(const std::string& childName) const;
    std::shared_ptr<Node> getChild(const std::string& childName) const;
    void addChild(const std::string& childName, const std::shared_ptr<Node>& child);
    std::shared_ptr<Node> removeChild(const std::string& childName);

    // Name under which `node` is stored in this directory ("" if absent).
    std::string nameOf(const Node* node) const;
};

#endif
