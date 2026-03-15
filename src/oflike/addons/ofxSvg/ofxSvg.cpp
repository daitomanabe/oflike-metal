#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#include "ofxSvg.h"
#include "../../graphics/ofGraphics.h"
#include <cstring>
#include <fstream>
#include <sstream>

ofxSvgPath ofxSvg::emptyPath_;

ofxSvg::ofxSvg() = default;

ofxSvg::~ofxSvg() {
    clear();
}

bool ofxSvg::load(const std::string& path) {
    clear();

    // Load and parse SVG file
    NSVGimage* image = nsvgParseFromFile(path.c_str(), "px", 96.0f);
    if (!image) {
        return false;
    }

    parseImage(image);
    nsvgDelete(image);

    loaded_ = true;
    return true;
}

bool ofxSvg::loadFromString(const std::string& content) {
    clear();

    // nsvgParse modifies the string, so we need a copy
    std::vector<char> buffer(content.begin(), content.end());
    buffer.push_back('\0');

    NSVGimage* image = nsvgParse(buffer.data(), "px", 96.0f);
    if (!image) {
        return false;
    }

    parseImage(image);
    nsvgDelete(image);

    loaded_ = true;
    return true;
}

void ofxSvg::parseImage(NSVGimage* image) {
    width_ = image->width;
    height_ = image->height;

    // Parse each shape
    for (NSVGshape* shape = image->shapes; shape != nullptr; shape = shape->next) {
        // Parse each path in the shape
        for (NSVGpath* path = shape->paths; path != nullptr; path = path->next) {
            ofxSvgPath svgPath;

            // Extract fill color
            if (shape->fill.type != NSVG_PAINT_NONE) {
                unsigned int color = shape->fill.color;
                svgPath.fillColor.r = (color >> 0) & 0xFF;
                svgPath.fillColor.g = (color >> 8) & 0xFF;
                svgPath.fillColor.b = (color >> 16) & 0xFF;
                svgPath.fillColor.a = (unsigned char)(shape->opacity * 255.0f);
                svgPath.hasFill = true;
            }

            // Extract stroke color
            if (shape->stroke.type != NSVG_PAINT_NONE) {
                unsigned int color = shape->stroke.color;
                svgPath.strokeColor.r = (color >> 0) & 0xFF;
                svgPath.strokeColor.g = (color >> 8) & 0xFF;
                svgPath.strokeColor.b = (color >> 16) & 0xFF;
                svgPath.strokeColor.a = (unsigned char)(shape->opacity * 255.0f);
                svgPath.hasStroke = true;
                svgPath.strokeWidth = shape->strokeWidth;
            }

            // Extract points (cubic bezier converted to line segments)
            // nanosvg stores paths as cubic bezier segments:
            // p0, c0, c1, p1 for each segment
            for (int i = 0; i < path->npts - 1; i += 3) {
                float* p = &path->pts[i * 2];

                // Start point
                if (i == 0) {
                    svgPath.points.push_back(oflike::ofVec2f(p[0], p[1]));
                }

                // Simple linearization: just use control points for now
                // A proper implementation would tessellate the bezier curves
                float p0x = p[0], p0y = p[1];
                float c0x = p[2], c0y = p[3];
                float c1x = p[4], c1y = p[5];
                float p1x = p[6], p1y = p[7];

                // Add intermediate points along bezier
                const int segments = 10;
                for (int j = 1; j <= segments; ++j) {
                    float t = (float)j / segments;
                    float t2 = t * t;
                    float t3 = t2 * t;
                    float mt = 1.0f - t;
                    float mt2 = mt * mt;
                    float mt3 = mt2 * mt;

                    float x = mt3 * p0x + 3.0f * mt2 * t * c0x +
                              3.0f * mt * t2 * c1x + t3 * p1x;
                    float y = mt3 * p0y + 3.0f * mt2 * t * c0y +
                              3.0f * mt * t2 * c1y + t3 * p1y;

                    svgPath.points.push_back(oflike::ofVec2f(x, y));
                }
            }

            if (!svgPath.points.empty()) {
                paths_.push_back(svgPath);
            }
        }
    }
}

const ofxSvgPath& ofxSvg::getPath(size_t index) const {
    if (index < paths_.size()) {
        return paths_[index];
    }
    return emptyPath_;
}

void ofxSvg::draw() const {
    draw(0, 0);
}

void ofxSvg::draw(float x, float y) const {
    if (!loaded_) return;

    ofPushMatrix();
    ofTranslate(x, y);

    for (const auto& path : paths_) {
        if (path.points.size() < 2) continue;

        // Draw fill
        if (path.hasFill && path.points.size() >= 3) {
            ofSetColor(path.fillColor.r, path.fillColor.g,
                      path.fillColor.b, path.fillColor.a);
            // Draw as triangle fan (simple polygon fill)
            oflike::ofVec2f center(0, 0);
            for (const auto& pt : path.points) {
                center.x += pt.x;
                center.y += pt.y;
            }
            center.x /= path.points.size();
            center.y /= path.points.size();

            for (size_t i = 0; i < path.points.size(); ++i) {
                size_t next = (i + 1) % path.points.size();
                ofDrawTriangle(center.x, center.y,
                              path.points[i].x, path.points[i].y,
                              path.points[next].x, path.points[next].y);
            }
        }

        // Draw stroke
        if (path.hasStroke) {
            ofSetColor(path.strokeColor.r, path.strokeColor.g,
                      path.strokeColor.b, path.strokeColor.a);
            ofSetLineWidth(path.strokeWidth);
            for (size_t i = 0; i < path.points.size() - 1; ++i) {
                ofDrawLine(path.points[i].x, path.points[i].y,
                          path.points[i + 1].x, path.points[i + 1].y);
            }
        }
    }

    ofPopMatrix();
}

void ofxSvg::draw(float x, float y, float width, float height) const {
    if (!loaded_ || width_ == 0 || height_ == 0) return;

    float scaleX = width / width_;
    float scaleY = height / height_;

    ofPushMatrix();
    ofTranslate(x, y);
    ofScale(scaleX, scaleY);
    draw(0, 0);
    ofPopMatrix();
}

void ofxSvg::clear() {
    paths_.clear();
    loaded_ = false;
    width_ = 0.0f;
    height_ = 0.0f;
}
