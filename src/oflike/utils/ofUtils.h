#pragma once

#include <string>
#include <vector>

/// openFrameworks-compatible utility functions
/// Provides time, system, and other utility functions
///
/// Phase 2.4: Time functions
/// - ofGetElapsedTimef() - elapsed time in seconds
/// - ofGetElapsedTimeMillis() - elapsed time in milliseconds
/// - ofGetFrameNum() - current frame number
/// - ofGetFrameRate() - current frame rate (FPS)
/// - ofSetFrameRate() - set target frame rate

// MARK: - Time Functions

/// Get elapsed time since app started (seconds, float precision)
/// @return Elapsed time in seconds
float ofGetElapsedTimef();

/// Get elapsed time since app started (milliseconds)
/// @return Elapsed time in milliseconds
unsigned long long ofGetElapsedTimeMillis();

/// Get the number of frames rendered since app started
/// @return Current frame number
unsigned long long ofGetFrameNum();

/// Get current frame rate (frames per second)
/// @return Current FPS
float ofGetFrameRate();

/// Get time elapsed since last frame (in seconds)
/// Useful for frame-rate independent animations
/// @return Time since last frame in seconds
float ofGetLastFrameTime();

/// Set target frame rate
/// @param targetRate Target frames per second (0 = unlimited)
void ofSetFrameRate(float targetRate);

// MARK: - Image Loading Functions

// Forward declarations
namespace oflike {
    template<typename PixelType> class ofPixels_;
    using ofPixels = ofPixels_<uint8_t>;
    using ofShortPixels = ofPixels_<uint16_t>;
    using ofFloatPixels = ofPixels_<float>;
    class ofTexture;
}

using oflike::ofPixels;
using oflike::ofShortPixels;
using oflike::ofFloatPixels;
using oflike::ofTexture;

/// Load image from file into ofPixels
/// Uses ImageIO framework (CGImageSource) for loading
/// Supports PNG, JPG, GIF, BMP, TIFF, and more
/// @param pixels Target ofPixels object to load into
/// @param path Path to image file (absolute or relative)
/// @return true if successful, false otherwise
bool ofLoadImage(ofPixels& pixels, const std::string& path);

/// Load image from file into ofPixels (16-bit)
/// @param pixels Target ofShortPixels object to load into
/// @param path Path to image file
/// @return true if successful, false otherwise
bool ofLoadImage(ofShortPixels& pixels, const std::string& path);

/// Load image from file into ofPixels (float)
/// @param pixels Target ofFloatPixels object to load into
/// @param path Path to image file
/// @return true if successful, false otherwise
bool ofLoadImage(ofFloatPixels& pixels, const std::string& path);

/// Load image from file directly into ofTexture (GPU)
/// Uses MTKTextureLoader for direct GPU upload (fastest path)
/// Falls back to ImageIO if MTKTextureLoader fails
/// Preferred method for images that will only be rendered
/// @param texture Target ofTexture object to load into
/// @param path Path to image file
/// @return true if successful, false otherwise
bool ofLoadImage(ofTexture& texture, const std::string& path);

// MARK: - Image Saving Functions

/// Save ofPixels to image file
/// Uses CGImageDestination for saving
/// Supported formats: PNG, JPG, TIFF (determined by file extension)
/// @param pixels Source ofPixels object to save
/// @param path Path to save image file (extension determines format)
/// @param quality JPEG quality 0.0-1.0 (default 0.9), ignored for PNG/TIFF
/// @return true if successful, false otherwise
bool ofSaveImage(const ofPixels& pixels, const std::string& path, float quality = 0.9f);

/// Save ofShortPixels to image file (16-bit)
/// @param pixels Source ofShortPixels object to save
/// @param path Path to save image file
/// @param quality JPEG quality 0.0-1.0, ignored for PNG/TIFF
/// @return true if successful, false otherwise
bool ofSaveImage(const ofShortPixels& pixels, const std::string& path, float quality = 0.9f);

/// Save ofFloatPixels to image file (float)
/// @param pixels Source ofFloatPixels object to save
/// @param path Path to save image file
/// @param quality JPEG quality 0.0-1.0, ignored for PNG/TIFF
/// @return true if successful, false otherwise
bool ofSaveImage(const ofFloatPixels& pixels, const std::string& path, float quality = 0.9f);

// MARK: - Keyboard State Functions

/// Check if a specific key is currently pressed
/// @param key Key character or key code to check
/// @return true if the key is currently pressed, false otherwise
bool ofGetKeyPressed(int key);

// MARK: - Mouse State Functions (Phase 13.5)

/// Get current mouse x position (in pixels)
/// @return Current mouse x position
int ofGetMouseX();

/// Get current mouse y position (in pixels)
/// @return Current mouse y position
int ofGetMouseY();

/// Get previous mouse x position before last event (in pixels)
/// @return Previous mouse x position
int ofGetPreviousMouseX();

/// Get previous mouse y position before last event (in pixels)
/// @return Previous mouse y position
int ofGetPreviousMouseY();

/// Check if a mouse button is currently pressed
/// @param button Mouse button index (0=left, 1=right, 2=middle)
/// @return true if the button is pressed, false otherwise
bool ofGetMousePressed(int button = 0);

// MARK: - Window Functions (Phase 14.1)

/// Get window width in pixels
/// Alias for ofGetWindowWidth()
/// @return Current window width
int ofGetWidth();

/// Get window height in pixels
/// Alias for ofGetWindowHeight()
/// @return Current window height
int ofGetHeight();

/// Get window width in pixels
/// @return Current window width
int ofGetWindowWidth();

/// Get window height in pixels
/// @return Current window height
int ofGetWindowHeight();

/// Set window size
/// @param width New window width in pixels
/// @param height New window height in pixels
void ofSetWindowShape(int width, int height);

/// Set window position on screen
/// @param x New window x position in screen coordinates
/// @param y New window y position in screen coordinates
void ofSetWindowPosition(int x, int y);

/// Set window title
/// @param title New window title string
void ofSetWindowTitle(const std::string& title);

/// Set fullscreen mode
/// @param fullscreen true to enter fullscreen, false to exit fullscreen
void ofSetFullscreen(bool fullscreen);

/// Toggle fullscreen mode (on/off)
/// If currently in fullscreen, exits fullscreen
/// If currently in windowed mode, enters fullscreen
void ofToggleFullscreen();

/// Get main screen width in pixels
/// Returns the width of the main display screen (not the window)
/// @return Main screen width in pixels
int ofGetScreenWidth();

/// Get main screen height in pixels
/// Returns the height of the main display screen (not the window)
/// @return Main screen height in pixels
int ofGetScreenHeight();

// MARK: - Cursor Functions (Phase 14.2)

/// Hide the mouse cursor
/// The cursor will be hidden until ofShowCursor() is called
void ofHideCursor();

/// Show the mouse cursor
/// Makes the cursor visible if it was previously hidden with ofHideCursor()
void ofShowCursor();

// MARK: - String Utility Functions (Phase 15.1)

/// Convert value to string
/// Template function that converts numbers, booleans, and other types to strings
/// @param value Value to convert to string
/// @return String representation of the value
template<typename T>
std::string ofToString(const T& value);

/// Convert value to string with precision control (for floating-point types)
/// @param value Value to convert to string
/// @param precision Number of decimal places (for floating-point types)
/// @return String representation with specified precision
template<typename T>
std::string ofToString(const T& value, int precision);

/// Convert value to string with width and fill character
/// @param value Value to convert to string
/// @param width Minimum width of the output string
/// @param fill Fill character for padding
/// @return String representation with specified width and padding
template<typename T>
std::string ofToString(const T& value, int width, char fill);

/// Convert string to integer
/// Converts string to int, returns 0 if conversion fails
/// @param str String to convert
/// @return Converted integer value, or 0 if conversion fails
int ofToInt(const std::string& str);

/// Convert string to float
/// Converts string to float, returns 0.0f if conversion fails
/// @param str String to convert
/// @return Converted float value, or 0.0f if conversion fails
float ofToFloat(const std::string& str);

/// Convert string to boolean
/// Interprets "true", "1", "yes" as true (case-insensitive)
/// All other values (including "false", "0", "no", empty string) as false
/// @param str String to convert
/// @return Converted boolean value
bool ofToBool(const std::string& str);

/// Convert integer to hexadecimal string (lowercase)
/// Converts signed or unsigned integers to hex string representation
/// @param value Integer value to convert to hex
/// @return Hexadecimal string (lowercase, no "0x" prefix)
std::string ofToHex(int value);

/// Convert string to hexadecimal string (byte-by-byte)
/// Converts each byte of the string to 2-character hex representation
/// @param value String to convert to hex
/// @return Hexadecimal string (lowercase, no "0x" prefix)
std::string ofToHex(const std::string& value);

/// Convert hexadecimal string to integer
/// Parses hex string (with or without "0x" prefix) to integer
/// Returns 0 if conversion fails
/// @param hexString Hexadecimal string to convert (e.g., "1A2B" or "0x1A2B")
/// @return Converted integer value, or 0 if conversion fails
int ofHexToInt(const std::string& hexString);

/// Split string by delimiter into vector of strings
/// Optionally ignore empty strings and trim whitespace
/// @param source Source string to split
/// @param delimiter Delimiter string to split by
/// @param ignoreEmpty If true, exclude empty strings from result (default: false)
/// @param trim If true, trim whitespace from each element (default: false)
/// @return Vector of split strings
std::vector<std::string> ofSplitString(const std::string& source,
                                        const std::string& delimiter,
                                        bool ignoreEmpty = false,
                                        bool trim = false);

/// Join vector of strings with delimiter
/// @param stringElements Vector of strings to join
/// @param delimiter Delimiter string to insert between elements
/// @return Joined string
std::string ofJoinString(const std::vector<std::string>& stringElements,
                         const std::string& delimiter);

/// Convert string to lowercase
/// Converts all uppercase characters in the string to lowercase
/// @param src Source string to convert
/// @return Lowercase version of the string
std::string ofToLower(const std::string& src);

/// Convert string to uppercase
/// Converts all lowercase characters in the string to uppercase
/// @param src Source string to convert
/// @return Uppercase version of the string
std::string ofToUpper(const std::string& src);

/// Trim whitespace from both ends of a string
/// Removes leading and trailing whitespace characters (space, tab, newline, etc.)
/// @param src Source string to trim
/// @return Trimmed version of the string
std::string ofTrim(const std::string& src);

// System utilities (Phase 15.4)

/// Execute system command
/// @param command Shell command to execute
/// @return Command output as string
std::string ofSystem(const std::string& command);

/// Open URL in default browser
/// @param url URL to open
/// @return True if successful
bool ofLaunchBrowser(const std::string& url);

/// Get timestamp string
/// @param format Date format string (strftime format, optional)
/// @return Formatted timestamp string (default: "YYYY-MM-DD-HH-MM-SS")
std::string ofGetTimestampString(const std::string& format = "");

// Template implementation
#include "ofUtilsImpl.h"
