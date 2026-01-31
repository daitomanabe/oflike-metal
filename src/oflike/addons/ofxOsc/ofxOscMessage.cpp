#include "ofxOscMessage.h"

void ofxOscMessage::clear() {
    address_.clear();
    args_.clear();
}

void ofxOscMessage::setAddress(const std::string& address) {
    address_ = address;
}

void ofxOscMessage::addIntArg(int32_t value) {
    ofxOscArg arg;
    arg.setInt(value);
    args_.push_back(arg);
}

void ofxOscMessage::addInt64Arg(int64_t value) {
    ofxOscArg arg;
    arg.setInt64(value);
    args_.push_back(arg);
}

void ofxOscMessage::addFloatArg(float value) {
    ofxOscArg arg;
    arg.setFloat(value);
    args_.push_back(arg);
}

void ofxOscMessage::addDoubleArg(double value) {
    ofxOscArg arg;
    arg.setDouble(value);
    args_.push_back(arg);
}

void ofxOscMessage::addStringArg(const std::string& value) {
    ofxOscArg arg;
    arg.setString(value);
    args_.push_back(arg);
}

void ofxOscMessage::addBoolArg(bool value) {
    ofxOscArg arg;
    arg.setBool(value);
    args_.push_back(arg);
}

ofxOscArgType ofxOscMessage::getArgType(size_t index) const {
    if (index >= args_.size()) {
        return ofxOscArgType::OFXOSC_TYPE_NONE;
    }
    return args_[index].getType();
}

int ofxOscMessage::getArgTypeAsInt(size_t index) const {
    auto type = getArgType(index);
    switch (type) {
        case ofxOscArgType::OFXOSC_TYPE_INT32: return OFX_OSC_TYPE_INT32;
        case ofxOscArgType::OFXOSC_TYPE_INT64: return OFX_OSC_TYPE_INT64;
        case ofxOscArgType::OFXOSC_TYPE_FLOAT: return OFX_OSC_TYPE_FLOAT;
        case ofxOscArgType::OFXOSC_TYPE_DOUBLE: return OFX_OSC_TYPE_DOUBLE;
        case ofxOscArgType::OFXOSC_TYPE_STRING: return OFX_OSC_TYPE_STRING;
        case ofxOscArgType::OFXOSC_TYPE_BLOB: return OFX_OSC_TYPE_BLOB;
        case ofxOscArgType::OFXOSC_TYPE_TRUE: return OFX_OSC_TYPE_TRUE;
        case ofxOscArgType::OFXOSC_TYPE_FALSE: return OFX_OSC_TYPE_FALSE;
        default: return OFX_OSC_TYPE_NONE;
    }
}

int32_t ofxOscMessage::getArgAsInt(size_t index) const {
    if (index >= args_.size()) return 0;
    return args_[index].getInt();
}

int32_t ofxOscMessage::getArgAsInt32(size_t index) const {
    return getArgAsInt(index);
}

int64_t ofxOscMessage::getArgAsInt64(size_t index) const {
    if (index >= args_.size()) return 0;
    return args_[index].getInt64();
}

float ofxOscMessage::getArgAsFloat(size_t index) const {
    if (index >= args_.size()) return 0.0f;
    return args_[index].getFloat();
}

double ofxOscMessage::getArgAsDouble(size_t index) const {
    if (index >= args_.size()) return 0.0;
    return args_[index].getDouble();
}

std::string ofxOscMessage::getArgAsString(size_t index) const {
    if (index >= args_.size()) return "";
    return args_[index].getString();
}

bool ofxOscMessage::getArgAsBool(size_t index) const {
    if (index >= args_.size()) return false;
    return args_[index].getBool();
}
