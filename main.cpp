#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <stack>
#include <functional>

// Helper function to remove whitespace and control characters
static inline std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

// Tag class
class Tag {
public:
    std::string name;
    std::unordered_map<std::string, std::string> attributes;
    std::vector<std::shared_ptr<Tag>> children;
    std::weak_ptr<Tag> parent;

    explicit Tag(std::string tagName) : name(std::move(tagName)) {}

    void addAttribute(const std::string& key, const std::string& value) {
        attributes[key] = value;
    }

    void addChild(const std::shared_ptr<Tag>& child) {
        children.push_back(child);
    }

    std::shared_ptr<Tag> findChild(const std::string& childName) const {
        for (auto& child : children) {
            if (child->name == childName) return child;
        }
        return nullptr;
    }
};

// ZGML Parser
class ZGMLParser {
private:
    std::shared_ptr<Tag> root;

public:
    void parse(const std::vector<std::string>& lines) {
        std::stack<std::shared_ptr<Tag>> tagStack;

        for (const auto& line : lines) {
            if (line.substr(0, 2) == "</") {
                if (!tagStack.empty()) tagStack.pop(); // closing tag
            } else {
                auto tag = parseTag(line);

                if (!tagStack.empty()) {
                    tag->parent = tagStack.top();
                    tagStack.top()->addChild(tag);
                } else {
                    root = tag; // first tag is root
                }

                tagStack.push(tag);
            }
        }
    }

    std::string query(const std::string& q) const {
        auto splitResult = splitQuery(q);
        std::vector<std::string> tagPath = splitResult.first;
        std::string attr = splitResult.second;
        auto tag = findTag(tagPath);
        if (!tag) return "Not Found!";
        auto it = tag->attributes.find(attr);
        return (it != tag->attributes.end()) ? it->second : "Not Found!";
    }

    std::shared_ptr<Tag> getRoot() const {
        return root;
    }

private:
    std::shared_ptr<Tag> parseTag(const std::string& line) {
        std::string trimmed = line;
        trimmed.erase(0, trimmed.find('<') + 1);             // remove '<'
        trimmed.erase(trimmed.find_last_of('>'));            // remove '>'

        std::istringstream iss(trimmed);
        std::string tagName;
        iss >> tagName;
        auto newTag = std::make_shared<Tag>(trim(tagName));

        std::string attrName, eq, attrValue;
        while (iss >> attrName) {
            iss >> eq >> attrValue;
            attrName = trim(attrName);
            attrValue = trim(attrValue);

            if (!attrValue.empty() && attrValue.front() == '"' && attrValue.back() == '"') {
                attrValue = attrValue.substr(1, attrValue.size() - 2);
            }
            newTag->addAttribute(attrName, attrValue);
        }

        return newTag;
    }

    std::pair<std::vector<std::string>, std::string> splitQuery(const std::string& q) const {
        auto pos = q.find('~');
        std::string path = trim(q.substr(0, pos));
        std::string attr = trim(q.substr(pos + 1));

        std::vector<std::string> tags;
        std::istringstream ss(path);
        std::string token;
        while (std::getline(ss, token, '.')) tags.push_back(trim(token));

        return {tags, attr};
    }

    std::shared_ptr<Tag> findTag(const std::vector<std::string>& path) const {
        if (!root || path.empty()) return nullptr;
        std::shared_ptr<Tag> current = root;
        size_t idx = 0;

        // Match root first
        if (current->name == path[0]) {
            idx = 1;
        } else {
            return nullptr;
        }

        for (; idx < path.size(); ++idx) {
            current = current->findChild(path[idx]);
            if (!current) return nullptr;
        }
        return current;
    }
};

// MAIN
int main() {
    std::ifstream input("data.zgml");
    if (!input) {
        std::cerr << "Can't open file" << std::endl;
        return 1;
    }

    int N, Q;
    std::string line;

    // Read N and Q
    if (std::getline(input, line)) {
        std::istringstream iss(line);
        iss >> N >> Q;
    } else {
        std::cerr << "Failed to read first line" << std::endl;
        return 1;
    }

    // Read ZGML lines
    std::vector<std::string> zgmlLines;
    for (int i = 0; i < N; ++i) {
        if (std::getline(input, line)) zgmlLines.push_back(line);
    }

    // Read queries
    std::vector<std::string> queries;
    for (int i = 0; i < Q; ++i) {
        if (std::getline(input, line)) queries.push_back(line);
    }
    input.close();

    // Parse ZGML
    ZGMLParser parser;
    parser.parse(zgmlLines);

    // Run queries
    std::cout << "\nResults:\n";
    for (const auto& q : queries) {
        std::cout << parser.query(q) << std::endl;
    }

    return 0;
}
