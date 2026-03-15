#pragma once

/// ofxGui - GUI panel for controlling parameters
/// Stub implementation - parameters work but no visual rendering
/// Compatible with openFrameworks ofxGui addon API

#include <string>
#include <functional>
#include "../../types/ofColor.h"

/// ofxGuiGroup - Collapsible group of controls
class ofxGuiGroup {
public:
    ofxGuiGroup() = default;
    ~ofxGuiGroup() = default;

    /// Setup the group with a name
    void setup(const std::string& name = "Group") {
        name_ = name;
    }

    /// Set the group name
    void setName(const std::string& name) {
        name_ = name;
    }

    /// Add a float slider
    void addSlider(const std::string& name, float& value, float min, float max) {
        (void)name; (void)value; (void)min; (void)max;
    }

    /// Add an int slider
    void addSlider(const std::string& name, int& value, int min, int max) {
        (void)name; (void)value; (void)min; (void)max;
    }

    /// Add a toggle
    void addToggle(const std::string& name, bool& value) {
        (void)name; (void)value;
    }

    /// Add a color picker
    void addColor(const std::string& name, oflike::ofColor& value) {
        (void)name; (void)value;
    }

    /// Add a button with callback
    void addButton(const std::string& name, std::function<void()> callback) {
        (void)name; (void)callback;
    }

    const std::string& getName() const { return name_; }

private:
    std::string name_;
};

/// ofxPanel - Main GUI container
class ofxPanel {
public:
    ofxPanel() = default;
    ~ofxPanel() = default;

    /// Setup the panel with a title
    void setup(const std::string& name = "Panel") {
        name_ = name;
    }

    /// Add a float slider (uses reference, so changes reflect in original)
    void addSlider(const std::string& name, float& value, float min, float max) {
        (void)name; (void)value; (void)min; (void)max;
        // Stub - in full implementation would create GUI element
    }

    /// Add an int slider
    void addSlider(const std::string& name, int& value, int min, int max) {
        (void)name; (void)value; (void)min; (void)max;
        // Stub
    }

    /// Add a toggle/checkbox
    void addToggle(const std::string& name, bool& value) {
        (void)name; (void)value;
        // Stub
    }

    /// Add a color picker
    void addColor(const std::string& name, oflike::ofColor& value) {
        (void)name; (void)value;
        // Stub
    }

    /// Add a button with callback
    void addButton(const std::string& name, std::function<void()> callback) {
        (void)name; (void)callback;
        // Stub - in full impl would trigger callback on click
    }

    /// Add a label (read-only text)
    void addLabel(const std::string& name, std::string& value) {
        (void)name; (void)value;
        // Stub
    }

    /// Add a group to the panel
    void add(ofxGuiGroup& group) {
        (void)group;
        // Stub - groups would be stored and rendered
    }

    /// Draw the panel (stub - does nothing for now)
    void draw() {
        // In full implementation, would render GUI
        // For now, the GUI should be done in SwiftUI
    }

    /// Get the panel name
    const std::string& getName() const { return name_; }

private:
    std::string name_;
};

// Convenience alias
using ofColor = oflike::ofColor;
