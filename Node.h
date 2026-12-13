#ifndef NODE_H
#define NODE_H

#include <map>
#include <memory>
#include <string>

class Directory;

class Node {
private:
    std::string name;
    Directory* parent;

protected:
    void setName(const std::string& newName);
    friend class Directory;

public:
    Node(const std::string& name, Directory* parent);
    virtual ~Node() = default;

    const std::string& getName() const;
    Directory* getParent() const;
    void setParent(Directory* newParent);

    virtual bool isDirectory() const = 0;
    virtual size_t getSize() const = 0;
};

class File : public Node {
private:
    std::string content;

public:
    File(const std::string& name, Directory* parent, const std::string& content = "");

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
    explicit Directory(const std::string& name, Directory* parent = nullptr);

    bool isDirectory() const override;
    size_t getSize() const override;

    std::map<std::string, std::shared_ptr<Node>>& getChildren();
    const std::map<std::string, std::shared_ptr<Node>>& getChildren() const;

    bool hasChild(const std::string& childName) const;
    std::shared_ptr<Node> getChild(const std::string& childName) const;
    void addChild(const std::string& childName, const std::shared_ptr<Node>& child);
    std::shared_ptr<Node> removeChild(const std::string& childName);
};

#endif
