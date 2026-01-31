#pragma once

/// ofxOscMessage - OSC message container
/// Compatible with openFrameworks ofxOsc addon

#include <string>
#include <vector>
#include <cstdint>

/// OSC argument type enumeration
enum class ofxOscArgType {
    OFXOSC_TYPE_NONE,
    OFXOSC_TYPE_INT32,
    OFXOSC_TYPE_INT64,
    OFXOSC_TYPE_FLOAT,
    OFXOSC_TYPE_DOUBLE,
    OFXOSC_TYPE_STRING,
    OFXOSC_TYPE_BLOB,
    OFXOSC_TYPE_BUNDLE,
    OFXOSC_TYPE_TRUE,
    OFXOSC_TYPE_FALSE
};

/// Single OSC argument
class ofxOscArg {
public:
    ofxOscArg() : type_(ofxOscArgType::OFXOSC_TYPE_NONE) {}

    ofxOscArgType getType() const { return type_; }

    int32_t getInt() const { return intValue_; }
    int64_t getInt64() const { return int64Value_; }
    float getFloat() const { return floatValue_; }
    double getDouble() const { return doubleValue_; }
    const std::string& getString() const { return stringValue_; }
    bool getBool() const { return boolValue_; }

    void setInt(int32_t value) { type_ = ofxOscArgType::OFXOSC_TYPE_INT32; intValue_ = value; }
    void setInt64(int64_t value) { type_ = ofxOscArgType::OFXOSC_TYPE_INT64; int64Value_ = value; }
    void setFloat(float value) { type_ = ofxOscArgType::OFXOSC_TYPE_FLOAT; floatValue_ = value; }
    void setDouble(double value) { type_ = ofxOscArgType::OFXOSC_TYPE_DOUBLE; doubleValue_ = value; }
    void setString(const std::string& value) { type_ = ofxOscArgType::OFXOSC_TYPE_STRING; stringValue_ = value; }
    void setBool(bool value) {
        type_ = value ? ofxOscArgType::OFXOSC_TYPE_TRUE : ofxOscArgType::OFXOSC_TYPE_FALSE;
        boolValue_ = value;
    }

private:
    ofxOscArgType type_;
    int32_t intValue_ = 0;
    int64_t int64Value_ = 0;
    float floatValue_ = 0.0f;
    double doubleValue_ = 0.0;
    std::string stringValue_;
    bool boolValue_ = false;
};

/// OSC message containing address pattern and arguments
class ofxOscMessage {
public:
    // Type constants for backward compatibility
    static constexpr int OFX_OSC_TYPE_NONE = 0;
    static constexpr int OFX_OSC_TYPE_INT32 = 1;
    static constexpr int OFX_OSC_TYPE_INT64 = 2;
    static constexpr int OFX_OSC_TYPE_FLOAT = 3;
    static constexpr int OFX_OSC_TYPE_DOUBLE = 4;
    static constexpr int OFX_OSC_TYPE_STRING = 5;
    static constexpr int OFX_OSC_TYPE_BLOB = 6;
    static constexpr int OFX_OSC_TYPE_TRUE = 7;
    static constexpr int OFX_OSC_TYPE_FALSE = 8;

    ofxOscMessage() = default;
    ~ofxOscMessage() = default;

    /// Clear the message
    void clear();

    /// Set the OSC address pattern (e.g. "/path/to/parameter")
    void setAddress(const std::string& address);

    /// Get the OSC address pattern
    const std::string& getAddress() const { return address_; }

    /// Add arguments
    void addIntArg(int32_t value);
    void addInt64Arg(int64_t value);
    void addFloatArg(float value);
    void addDoubleArg(double value);
    void addStringArg(const std::string& value);
    void addBoolArg(bool value);

    /// Get argument count
    size_t getNumArgs() const { return args_.size(); }

    /// Get argument type (returns ofxOscArgType)
    ofxOscArgType getArgType(size_t index) const;

    /// Get argument type as int constant (for compatibility)
    int getArgTypeAsInt(size_t index) const;

    /// Get argument values
    int32_t getArgAsInt(size_t index) const;
    int32_t getArgAsInt32(size_t index) const; // alias for getArgAsInt
    int64_t getArgAsInt64(size_t index) const;
    float getArgAsFloat(size_t index) const;
    double getArgAsDouble(size_t index) const;
    std::string getArgAsString(size_t index) const;
    bool getArgAsBool(size_t index) const;

    /// Access arguments directly
    const std::vector<ofxOscArg>& getArgs() const { return args_; }

private:
    std::string address_;
    std::vector<ofxOscArg> args_;
};
