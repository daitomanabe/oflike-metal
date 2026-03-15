#pragma once

/// ofxSvg - SVG file loader and renderer
/// Compatible with openFrameworks ofxSvg addon API
/// Uses nanosvg for SVG parsing

#include <string>
#include <vector>
#include "../../math/ofVec2f.h"
#include "../../types/ofColor.h"

// Forward declarations for nanosvg
struct NSVGimage;
struct NSVGrasterizer;

/// Path element from an SVG
class ofxSvgPath {
public:
    std::vector<oflike::ofVec2f> points;
    oflike::ofColor fillColor;
    oflike::ofColor strokeColor;
    float strokeWidth = 1.0f;
    bool hasFill = false;
    bool hasStroke = false;
};

/// SVG document class
class ofxSvg {
public:
    ofxSvg();
    ~ofxSvg();

    /// Load SVG from file
    /// @param path Path to SVG file
    /// @return true if loaded successfully
    bool load(const std::string& path);

    /// Load SVG from string
    /// @param content SVG content as string
    /// @return true if loaded successfully
    bool loadFromString(const std::string& content);

    /// Check if SVG is loaded
    bool isLoaded() const { return loaded_; }

    /// Get SVG width
    float getWidth() const { return width_; }

    /// Get SVG height
    float getHeight() const { return height_; }

    /// Get number of paths
    size_t getNumPaths() const { return paths_.size(); }

    /// Get a path by index
    const ofxSvgPath& getPath(size_t index) const;

    /// Draw the SVG
    void draw() const;

    /// Draw at position
    void draw(float x, float y) const;

    /// Draw at position with size
    void draw(float x, float y, float width, float height) const;

    /// Clear the loaded SVG
    void clear();

private:
    void parseImage(NSVGimage* image);

    bool loaded_ = false;
    float width_ = 0.0f;
    float height_ = 0.0f;
    std::vector<ofxSvgPath> paths_;
    static ofxSvgPath emptyPath_;
};
