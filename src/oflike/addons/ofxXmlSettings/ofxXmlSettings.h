#pragma once

/// ofxXmlSettings - XML settings storage and persistence
/// Compatible with openFrameworks ofxXmlSettings addon API
/// Uses pugixml for XML parsing

#include <string>
#include <vector>
#include "pugixml.hpp"

/// XML settings class for loading/saving configuration
class ofxXmlSettings {
public:
    ofxXmlSettings() = default;
    ~ofxXmlSettings() = default;

    /// Load XML from file
    /// @param filename Path to XML file
    /// @return true if loaded successfully
    bool load(const std::string& filename) {
        currentPath_.clear();
        pugi::xml_parse_result result = doc_.load_file(filename.c_str());
        return result;
    }

    /// Save XML to file
    /// @param filename Path to save to
    /// @return true if saved successfully
    bool save(const std::string& filename) {
        return doc_.save_file(filename.c_str());
    }

    /// Clear all data
    void clear() {
        doc_.reset();
        currentPath_.clear();
    }

    /// Add a tag at current level
    /// @param name Tag name
    void addTag(const std::string& name) {
        pugi::xml_node node = getCurrentNode();
        node.append_child(name.c_str());
    }

    /// Push into a tag (navigate into it)
    /// @param name Tag name to enter
    /// @param index Which occurrence (0-based), default 0
    /// @return true if tag exists and was entered
    bool pushTag(const std::string& name, int index = 0) {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());

        // Navigate to nth occurrence
        for (int i = 0; i < index && child; ++i) {
            child = child.next_sibling(name.c_str());
        }

        if (child) {
            currentPath_.push_back(name);
            return true;
        }
        return false;
    }

    /// Pop out of current tag
    void popTag() {
        if (!currentPath_.empty()) {
            currentPath_.pop_back();
        }
    }

    /// Get integer value
    int getValue(const std::string& name, int defaultValue) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (child && child.text()) {
            return child.text().as_int(defaultValue);
        }
        return defaultValue;
    }

    /// Get float value
    float getValue(const std::string& name, float defaultValue) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (child && child.text()) {
            return child.text().as_float(defaultValue);
        }
        return defaultValue;
    }

    /// Get double value
    double getValue(const std::string& name, double defaultValue) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (child && child.text()) {
            return child.text().as_double(defaultValue);
        }
        return defaultValue;
    }

    /// Get bool value
    bool getValue(const std::string& name, bool defaultValue) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (child && child.text()) {
            return child.text().as_bool(defaultValue);
        }
        return defaultValue;
    }

    /// Get string value
    std::string getValue(const std::string& name, const std::string& defaultValue) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (child && child.text()) {
            const char* val = child.text().as_string();
            return val ? std::string(val) : defaultValue;
        }
        return defaultValue;
    }

    /// Set integer value
    void setValue(const std::string& name, int value) {
        setValueInternal(name, std::to_string(value));
    }

    /// Set float value
    void setValue(const std::string& name, float value) {
        setValueInternal(name, std::to_string(value));
    }

    /// Set double value
    void setValue(const std::string& name, double value) {
        setValueInternal(name, std::to_string(value));
    }

    /// Set bool value
    void setValue(const std::string& name, bool value) {
        setValueInternal(name, value ? "true" : "false");
    }

    /// Set string value
    void setValue(const std::string& name, const std::string& value) {
        setValueInternal(name, value);
    }

    /// Get number of tags with given name at current level
    int getNumTags(const std::string& name) const {
        pugi::xml_node node = getCurrentNode();
        int count = 0;
        for (pugi::xml_node child = node.child(name.c_str()); child; child = child.next_sibling(name.c_str())) {
            ++count;
        }
        return count;
    }

    /// Check if tag exists at current level
    bool tagExists(const std::string& name, int index = 0) const {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        for (int i = 0; i < index && child; ++i) {
            child = child.next_sibling(name.c_str());
        }
        return static_cast<bool>(child);
    }

private:
    pugi::xml_document doc_;
    std::vector<std::string> currentPath_;

    /// Get current node based on path
    pugi::xml_node getCurrentNode() const {
        pugi::xml_node node = doc_.root();
        for (const auto& tag : currentPath_) {
            node = node.child(tag.c_str());
            if (!node) return doc_.root();
        }
        return node;
    }

    /// Non-const version for modification
    pugi::xml_node getCurrentNode() {
        pugi::xml_node node = doc_.root();
        for (const auto& tag : currentPath_) {
            node = node.child(tag.c_str());
            if (!node) return doc_.root();
        }
        return node;
    }

    /// Internal set value helper
    void setValueInternal(const std::string& name, const std::string& value) {
        pugi::xml_node node = getCurrentNode();
        pugi::xml_node child = node.child(name.c_str());
        if (!child) {
            child = node.append_child(name.c_str());
        }
        child.text().set(value.c_str());
    }
};
