#include "Node.h"

Node::Node(Directory* parent) : parent(parent) {}

std::string Node::getName() const {
    return parent ? parent->nameOf(this) : std::string();
}

Directory* Node::getParent() const {
    return parent;
}

void Node::setParent(Directory* newParent) {
    parent = newParent;
}

File::File(Directory* parent, const std::string& content)
    : Node(parent), content(content) {}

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

Directory::Directory(Directory* parent) : Node(parent) {}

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

std::string Directory::nameOf(const Node* node) const {
    for (const auto& pair : children) {
        if (pair.second.get() == node) {
            return pair.first;
        }
    }
    return std::string();
}
