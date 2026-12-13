#include "Node.h"

Node::Node(const std::string& name, Directory* parent)
    : name(name), parent(parent) {}

void Node::setName(const std::string& newName) {
    name = newName;
}

const std::string& Node::getName() const {
    return name;
}

Directory* Node::getParent() const {
    return parent;
}

void Node::setParent(Directory* newParent) {
    parent = newParent;
}

File::File(const std::string& name, Directory* parent, const std::string& content)
    : Node(name, parent), content(content) {}

bool File::isDirectory() const {
    return false;
}

size_t File::getSize() const {
    return content.size();
}

const std::string& File::getContent() const {
    return content;
}

void File::setContent(const std::string& newContent) {
    content = newContent;
}

void File::appendLine(const std::string& line) {
    content += line + "\n";
}

Directory::Directory(const std::string& name, Directory* parent)
    : Node(name, parent) {}

bool Directory::isDirectory() const {
    return true;
}

size_t Directory::getSize() const {
    return 4096;
}

std::map<std::string, std::shared_ptr<Node>>& Directory::getChildren() {
    return children;
}

const std::map<std::string, std::shared_ptr<Node>>& Directory::getChildren() const {
    return children;
}

bool Directory::hasChild(const std::string& childName) const {
    return children.find(childName) != children.end();
}

std::shared_ptr<Node> Directory::getChild(const std::string& childName) const {
    auto it = children.find(childName);
    if (it == children.end()) {
        return nullptr;
    }
    return it->second;
}

void Directory::addChild(const std::string& childName, const std::shared_ptr<Node>& child) {
    if (child) {
        child->setName(childName);
        child->setParent(this);
        children[childName] = child;
    }
}

std::shared_ptr<Node> Directory::removeChild(const std::string& childName) {
    auto it = children.find(childName);
    if (it == children.end()) {
        return nullptr;
    }
    auto found = it->second;
    children.erase(it);
    found->setParent(nullptr);
    return found;
}
