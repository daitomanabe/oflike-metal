/**
 * oflike-metal Project Generator
 *
 * Similar to openFrameworks projectGenerator, this tool creates
 * Xcode projects for oflike-metal applications.
 *
 * Usage:
 *   ./projectGenerator MyProject [-a addons] [-o output] [-u] [-p platform]
 */

#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <map>
#include <set>
#include <cstdlib>

namespace fs = std::filesystem;

// ANSI color codes
namespace Color {
    const std::string Reset = "\033[0m";
    const std::string Green = "\033[32m";
    const std::string Yellow = "\033[33m";
    const std::string Red = "\033[31m";
    const std::string Cyan = "\033[36m";
    const std::string Bold = "\033[1m";
}

// Forward declarations
class AddonConfig;
class XcodeProjectGenerator;
class ProjectGenerator;

//==============================================================================
// Utility Functions
//==============================================================================

std::string generateUUID() {
    static int counter = 0;
    char buf[25];
    snprintf(buf, sizeof(buf), "%08X%08X%08X",
             (unsigned int)(time(nullptr) + counter),
             (unsigned int)(rand() + counter * 1000),
             (unsigned int)(counter * 10000 + rand()));
    counter++;
    return std::string(buf);
}

std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, delimiter)) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

std::string trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

bool endsWith(const std::string& str, const std::string& suffix) {
    if (suffix.size() > str.size()) return false;
    return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::string getRelativePath(const fs::path& from, const fs::path& to) {
    fs::path fromAbs = fs::absolute(from);
    fs::path toAbs = fs::absolute(to);
    return fs::relative(toAbs, fromAbs).string();
}

//==============================================================================
// AddonConfig - Parses addon_config.mk
//==============================================================================

class AddonConfig {
public:
    std::string name;
    std::string description;
    std::vector<std::string> includes;
    std::vector<std::string> frameworks;
    std::vector<std::string> ldflags;
    std::vector<std::string> dependencies;
    std::vector<fs::path> sourceFiles;
    fs::path addonPath;

    AddonConfig() = default;

    bool load(const fs::path& path) {
        addonPath = path;
        name = path.filename().string();

        // Check for addon_config.mk
        fs::path configPath = path / "addon_config.mk";
        if (fs::exists(configPath)) {
            parseConfigFile(configPath);
        }

        // Collect source files
        collectSourceFiles();

        return true;
    }

private:
    void parseConfigFile(const fs::path& configPath) {
        std::ifstream file(configPath);
        if (!file.is_open()) return;

        std::string line;
        std::string currentSection;

        while (std::getline(file, line)) {
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            // Section header
            if (line.back() == ':') {
                currentSection = line.substr(0, line.size() - 1);
                continue;
            }

            // Key-value pair
            size_t eqPos = line.find('=');
            if (eqPos == std::string::npos) continue;

            std::string key = trim(line.substr(0, eqPos));
            std::string value = trim(line.substr(eqPos + 1));

            // Handle += syntax (currently all values are appended)
            if (key.back() == '+') {
                key = trim(key.substr(0, key.size() - 1));
            }

            if (currentSection == "meta") {
                if (key == "ADDON_NAME") name = value;
                else if (key == "ADDON_DESCRIPTION") description = value;
                else if (key == "ADDON_DEPENDENCIES") {
                    auto deps = split(value, ' ');
                    dependencies.insert(dependencies.end(), deps.begin(), deps.end());
                }
            } else if (currentSection == "common" || currentSection == "osx") {
                if (key == "ADDON_INCLUDES") {
                    auto inc = split(value, ' ');
                    includes.insert(includes.end(), inc.begin(), inc.end());
                } else if (key == "ADDON_FRAMEWORKS") {
                    auto fws = split(value, ' ');
                    frameworks.insert(frameworks.end(), fws.begin(), fws.end());
                } else if (key == "ADDON_LDFLAGS") {
                    ldflags.push_back(value);
                }
            }
        }
    }

    void collectSourceFiles() {
        std::vector<std::string> extensions = {".h", ".hpp", ".cpp", ".c", ".mm", ".m", ".swift"};

        // Default to src/ directory if no includes specified
        std::vector<fs::path> searchPaths;
        if (includes.empty()) {
            searchPaths.push_back(addonPath);
        } else {
            for (const auto& inc : includes) {
                searchPaths.push_back(addonPath / inc);
            }
        }

        for (const auto& searchPath : searchPaths) {
            if (!fs::exists(searchPath)) continue;

            for (const auto& entry : fs::recursive_directory_iterator(searchPath)) {
                if (!entry.is_regular_file()) continue;

                std::string ext = entry.path().extension().string();
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

                bool validExt = false;
                for (const auto& e : extensions) {
                    if (ext == e) {
                        validExt = true;
                        break;
                    }
                }

                if (validExt) {
                    sourceFiles.push_back(entry.path());
                }
            }
        }
    }
};

//==============================================================================
// XcodeProjectGenerator - Generates .xcodeproj
//==============================================================================

class XcodeProjectGenerator {
public:
    struct FileReference {
        std::string uuid;
        std::string buildFileUuid;
        fs::path path;
        std::string name;
        std::string fileType;
        bool isSource;
        bool isResource;
        bool isFramework;
    };

    struct GroupReference {
        std::string uuid;
        std::string name;
        std::vector<std::string> childUuids;
        fs::path path;
    };

    XcodeProjectGenerator(const std::string& projectName, const fs::path& projectPath, const fs::path& oflikePath)
        : projectName_(projectName), projectPath_(projectPath), oflikePath_(oflikePath) {

        // Generate UUIDs for main objects
        projectUuid_ = generateUUID();
        mainGroupUuid_ = generateUUID();
        productsGroupUuid_ = generateUUID();
        appTargetUuid_ = generateUUID();
        buildConfigListProjectUuid_ = generateUUID();
        buildConfigListTargetUuid_ = generateUUID();
        debugConfigProjectUuid_ = generateUUID();
        releaseConfigProjectUuid_ = generateUUID();
        debugConfigTargetUuid_ = generateUUID();
        releaseConfigTargetUuid_ = generateUUID();
        sourceBuildPhaseUuid_ = generateUUID();
        frameworkBuildPhaseUuid_ = generateUUID();
        resourceBuildPhaseUuid_ = generateUUID();
        appProductUuid_ = generateUUID();
    }

    void addSourceFile(const fs::path& path, const std::string& group = "") {
        FileReference ref;
        ref.uuid = generateUUID();
        ref.buildFileUuid = generateUUID();
        ref.path = path;
        ref.name = path.filename().string();
        ref.fileType = getFileType(path);
        ref.isSource = isSourceFile(path);
        ref.isResource = false;
        ref.isFramework = false;

        files_.push_back(ref);

        std::string groupName = group.empty() ? "Sources" : group;
        groups_[groupName].push_back(ref.uuid);
    }

    void addResourceFolder(const fs::path& path) {
        FileReference ref;
        ref.uuid = generateUUID();
        ref.buildFileUuid = generateUUID();
        ref.path = path;
        ref.name = path.filename().string();
        ref.fileType = "folder";
        ref.isSource = false;
        ref.isResource = true;
        ref.isFramework = false;

        files_.push_back(ref);
        groups_["Resources"].push_back(ref.uuid);
    }

    void addFramework(const std::string& name) {
        if (addedFrameworks_.count(name)) return;
        addedFrameworks_.insert(name);

        FileReference ref;
        ref.uuid = generateUUID();
        ref.buildFileUuid = generateUUID();
        ref.path = fs::path("/System/Library/Frameworks") / (name + ".framework");
        ref.name = name + ".framework";
        ref.fileType = "wrapper.framework";
        ref.isSource = false;
        ref.isResource = false;
        ref.isFramework = true;

        files_.push_back(ref);
        groups_["Frameworks"].push_back(ref.uuid);
    }

    void addHeaderSearchPath(const std::string& path) {
        headerSearchPaths_.push_back(path);
    }

    void addLibrarySearchPath(const std::string& path) {
        librarySearchPaths_.push_back(path);
    }

    void addOtherLdFlag(const std::string& flag) {
        otherLdFlags_.push_back(flag);
    }

    bool generate() {
        fs::path xcodeproj = projectPath_ / (projectName_ + ".xcodeproj");
        fs::create_directories(xcodeproj);

        std::ofstream pbxproj(xcodeproj / "project.pbxproj");
        if (!pbxproj.is_open()) {
            std::cerr << Color::Red << "Error: Could not create project.pbxproj" << Color::Reset << std::endl;
            return false;
        }

        writePbxproj(pbxproj);
        pbxproj.close();

        return true;
    }

private:
    std::string projectName_;
    fs::path projectPath_;
    fs::path oflikePath_;

    std::string projectUuid_;
    std::string mainGroupUuid_;
    std::string productsGroupUuid_;
    std::string appTargetUuid_;
    std::string buildConfigListProjectUuid_;
    std::string buildConfigListTargetUuid_;
    std::string debugConfigProjectUuid_;
    std::string releaseConfigProjectUuid_;
    std::string debugConfigTargetUuid_;
    std::string releaseConfigTargetUuid_;
    std::string sourceBuildPhaseUuid_;
    std::string frameworkBuildPhaseUuid_;
    std::string resourceBuildPhaseUuid_;
    std::string appProductUuid_;

    std::vector<FileReference> files_;
    std::map<std::string, std::vector<std::string>> groups_;
    std::map<std::string, std::string> groupUuids_;
    std::set<std::string> addedFrameworks_;

    std::vector<std::string> headerSearchPaths_;
    std::vector<std::string> librarySearchPaths_;
    std::vector<std::string> otherLdFlags_;

    std::string getFileType(const fs::path& path) {
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

        if (ext == ".h" || ext == ".hpp") return "sourcecode.c.h";
        if (ext == ".c") return "sourcecode.c.c";
        if (ext == ".cpp") return "sourcecode.cpp.cpp";
        if (ext == ".m") return "sourcecode.c.objc";
        if (ext == ".mm") return "sourcecode.cpp.objcpp";
        if (ext == ".swift") return "sourcecode.swift";
        if (ext == ".metal") return "sourcecode.metal";
        if (ext == ".plist") return "text.plist.xml";
        if (ext == ".xcassets") return "folder.assetcatalog";
        if (ext == ".storyboard") return "file.storyboard";

        return "file";
    }

    bool isSourceFile(const fs::path& path) {
        std::string ext = path.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

        return (ext == ".c" || ext == ".cpp" || ext == ".m" || ext == ".mm" || ext == ".swift" || ext == ".metal");
    }

    std::string escapeString(const std::string& str) {
        if (str.find(' ') != std::string::npos || str.find('/') != std::string::npos ||
            str.find('(') != std::string::npos || str.find(')') != std::string::npos ||
            str.find('$') != std::string::npos || str.find('"') != std::string::npos) {
            return "\"" + str + "\"";
        }
        return str;
    }

    void writePbxproj(std::ostream& out) {
        // Ensure all groups have UUIDs
        for (const auto& pair : groups_) {
            if (groupUuids_.find(pair.first) == groupUuids_.end()) {
                groupUuids_[pair.first] = generateUUID();
            }
        }

        out << "// !$*UTF8*$!\n";
        out << "{\n";
        out << "\tarchiveVersion = 1;\n";
        out << "\tclasses = {\n\t};\n";
        out << "\tobjectVersion = 56;\n";
        out << "\tobjects = {\n\n";

        writePBXBuildFile(out);
        writePBXFileReference(out);
        writePBXFrameworksBuildPhase(out);
        writePBXGroup(out);
        writePBXNativeTarget(out);
        writePBXProject(out);
        writePBXResourcesBuildPhase(out);
        writePBXSourcesBuildPhase(out);
        writeXCBuildConfiguration(out);
        writeXCConfigurationList(out);

        out << "\t};\n";
        out << "\trootObject = " << projectUuid_ << " /* Project object */;\n";
        out << "}\n";
    }

    void writePBXBuildFile(std::ostream& out) {
        out << "/* Begin PBXBuildFile section */\n";

        for (const auto& file : files_) {
            if (file.isSource || file.isFramework || file.isResource) {
                out << "\t\t" << file.buildFileUuid << " /* " << file.name
                    << " in " << (file.isSource ? "Sources" : (file.isFramework ? "Frameworks" : "Resources"))
                    << " */ = {isa = PBXBuildFile; fileRef = " << file.uuid
                    << " /* " << file.name << " */; };\n";
            }
        }

        out << "/* End PBXBuildFile section */\n\n";
    }

    void writePBXFileReference(std::ostream& out) {
        out << "/* Begin PBXFileReference section */\n";

        // App product
        out << "\t\t" << appProductUuid_ << " /* " << projectName_ << ".app */ = {isa = PBXFileReference; "
            << "explicitFileType = wrapper.application; includeInIndex = 0; path = "
            << escapeString(projectName_ + ".app") << "; sourceTree = BUILT_PRODUCTS_DIR; };\n";

        // All files
        for (const auto& file : files_) {
            out << "\t\t" << file.uuid << " /* " << file.name << " */ = {isa = PBXFileReference; ";

            if (file.isFramework) {
                out << "lastKnownFileType = " << file.fileType << "; name = " << escapeString(file.name)
                    << "; path = " << escapeString(file.path.string()) << "; sourceTree = SDKROOT; };\n";
            } else {
                out << "lastKnownFileType = " << file.fileType << "; ";
                if (file.name != file.path.filename().string()) {
                    out << "name = " << escapeString(file.name) << "; ";
                }
                out << "path = " << escapeString(file.path.string()) << "; sourceTree = \"<group>\"; };\n";
            }
        }

        out << "/* End PBXFileReference section */\n\n";
    }

    void writePBXFrameworksBuildPhase(std::ostream& out) {
        out << "/* Begin PBXFrameworksBuildPhase section */\n";
        out << "\t\t" << frameworkBuildPhaseUuid_ << " /* Frameworks */ = {\n";
        out << "\t\t\tisa = PBXFrameworksBuildPhase;\n";
        out << "\t\t\tbuildActionMask = 2147483647;\n";
        out << "\t\t\tfiles = (\n";

        for (const auto& file : files_) {
            if (file.isFramework) {
                out << "\t\t\t\t" << file.buildFileUuid << " /* " << file.name << " in Frameworks */,\n";
            }
        }

        out << "\t\t\t);\n";
        out << "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n";
        out << "\t\t};\n";
        out << "/* End PBXFrameworksBuildPhase section */\n\n";
    }

    void writePBXGroup(std::ostream& out) {
        out << "/* Begin PBXGroup section */\n";

        // Main group
        out << "\t\t" << mainGroupUuid_ << " = {\n";
        out << "\t\t\tisa = PBXGroup;\n";
        out << "\t\t\tchildren = (\n";

        for (const auto& pair : groupUuids_) {
            out << "\t\t\t\t" << pair.second << " /* " << pair.first << " */,\n";
        }
        out << "\t\t\t\t" << productsGroupUuid_ << " /* Products */,\n";

        out << "\t\t\t);\n";
        out << "\t\t\tsourceTree = \"<group>\";\n";
        out << "\t\t};\n";

        // Products group
        out << "\t\t" << productsGroupUuid_ << " /* Products */ = {\n";
        out << "\t\t\tisa = PBXGroup;\n";
        out << "\t\t\tchildren = (\n";
        out << "\t\t\t\t" << appProductUuid_ << " /* " << projectName_ << ".app */,\n";
        out << "\t\t\t);\n";
        out << "\t\t\tname = Products;\n";
        out << "\t\t\tsourceTree = \"<group>\";\n";
        out << "\t\t};\n";

        // Custom groups
        for (const auto& pair : groups_) {
            out << "\t\t" << groupUuids_[pair.first] << " /* " << pair.first << " */ = {\n";
            out << "\t\t\tisa = PBXGroup;\n";
            out << "\t\t\tchildren = (\n";

            for (const auto& uuid : pair.second) {
                // Find file name
                for (const auto& file : files_) {
                    if (file.uuid == uuid) {
                        out << "\t\t\t\t" << uuid << " /* " << file.name << " */,\n";
                        break;
                    }
                }
            }

            out << "\t\t\t);\n";
            out << "\t\t\tname = " << escapeString(pair.first) << ";\n";
            out << "\t\t\tsourceTree = \"<group>\";\n";
            out << "\t\t};\n";
        }

        out << "/* End PBXGroup section */\n\n";
    }

    void writePBXNativeTarget(std::ostream& out) {
        out << "/* Begin PBXNativeTarget section */\n";
        out << "\t\t" << appTargetUuid_ << " /* " << projectName_ << " */ = {\n";
        out << "\t\t\tisa = PBXNativeTarget;\n";
        out << "\t\t\tbuildConfigurationList = " << buildConfigListTargetUuid_ << " /* Build configuration list for PBXNativeTarget \"" << projectName_ << "\" */;\n";
        out << "\t\t\tbuildPhases = (\n";
        out << "\t\t\t\t" << sourceBuildPhaseUuid_ << " /* Sources */,\n";
        out << "\t\t\t\t" << frameworkBuildPhaseUuid_ << " /* Frameworks */,\n";
        out << "\t\t\t\t" << resourceBuildPhaseUuid_ << " /* Resources */,\n";
        out << "\t\t\t);\n";
        out << "\t\t\tbuildRules = (\n\t\t\t);\n";
        out << "\t\t\tdependencies = (\n\t\t\t);\n";
        out << "\t\t\tname = " << escapeString(projectName_) << ";\n";
        out << "\t\t\tproductName = " << escapeString(projectName_) << ";\n";
        out << "\t\t\tproductReference = " << appProductUuid_ << " /* " << projectName_ << ".app */;\n";
        out << "\t\t\tproductType = \"com.apple.product-type.application\";\n";
        out << "\t\t};\n";
        out << "/* End PBXNativeTarget section */\n\n";
    }

    void writePBXProject(std::ostream& out) {
        out << "/* Begin PBXProject section */\n";
        out << "\t\t" << projectUuid_ << " /* Project object */ = {\n";
        out << "\t\t\tisa = PBXProject;\n";
        out << "\t\t\tattributes = {\n";
        out << "\t\t\t\tBuildIndependentTargetsInParallel = 1;\n";
        out << "\t\t\t\tLastUpgradeCheck = 1500;\n";
        out << "\t\t\t};\n";
        out << "\t\t\tbuildConfigurationList = " << buildConfigListProjectUuid_ << " /* Build configuration list for PBXProject \"" << projectName_ << "\" */;\n";
        out << "\t\t\tcompatibilityVersion = \"Xcode 14.0\";\n";
        out << "\t\t\tdevelopmentRegion = en;\n";
        out << "\t\t\thasScannedForEncodings = 0;\n";
        out << "\t\t\tknownRegions = (\n\t\t\t\ten,\n\t\t\t\tBase,\n\t\t\t);\n";
        out << "\t\t\tmainGroup = " << mainGroupUuid_ << ";\n";
        out << "\t\t\tproductRefGroup = " << productsGroupUuid_ << " /* Products */;\n";
        out << "\t\t\tprojectDirPath = \"\";\n";
        out << "\t\t\tprojectRoot = \"\";\n";
        out << "\t\t\ttargets = (\n";
        out << "\t\t\t\t" << appTargetUuid_ << " /* " << projectName_ << " */,\n";
        out << "\t\t\t);\n";
        out << "\t\t};\n";
        out << "/* End PBXProject section */\n\n";
    }

    void writePBXResourcesBuildPhase(std::ostream& out) {
        out << "/* Begin PBXResourcesBuildPhase section */\n";
        out << "\t\t" << resourceBuildPhaseUuid_ << " /* Resources */ = {\n";
        out << "\t\t\tisa = PBXResourcesBuildPhase;\n";
        out << "\t\t\tbuildActionMask = 2147483647;\n";
        out << "\t\t\tfiles = (\n";

        for (const auto& file : files_) {
            if (file.isResource) {
                out << "\t\t\t\t" << file.buildFileUuid << " /* " << file.name << " in Resources */,\n";
            }
        }

        out << "\t\t\t);\n";
        out << "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n";
        out << "\t\t};\n";
        out << "/* End PBXResourcesBuildPhase section */\n\n";
    }

    void writePBXSourcesBuildPhase(std::ostream& out) {
        out << "/* Begin PBXSourcesBuildPhase section */\n";
        out << "\t\t" << sourceBuildPhaseUuid_ << " /* Sources */ = {\n";
        out << "\t\t\tisa = PBXSourcesBuildPhase;\n";
        out << "\t\t\tbuildActionMask = 2147483647;\n";
        out << "\t\t\tfiles = (\n";

        for (const auto& file : files_) {
            if (file.isSource) {
                out << "\t\t\t\t" << file.buildFileUuid << " /* " << file.name << " in Sources */,\n";
            }
        }

        out << "\t\t\t);\n";
        out << "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n";
        out << "\t\t};\n";
        out << "/* End PBXSourcesBuildPhase section */\n\n";
    }

    void writeXCBuildConfiguration(std::ostream& out) {
        out << "/* Begin XCBuildConfiguration section */\n";

        // Project Debug
        out << "\t\t" << debugConfigProjectUuid_ << " /* Debug */ = {\n";
        out << "\t\t\tisa = XCBuildConfiguration;\n";
        out << "\t\t\tbuildSettings = {\n";
        out << "\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;\n";
        out << "\t\t\t\tCLANG_ANALYZER_NONNULL = YES;\n";
        out << "\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = \"c++17\";\n";
        out << "\t\t\t\tCLANG_ENABLE_MODULES = YES;\n";
        out << "\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;\n";
        out << "\t\t\t\tCOPY_PHASE_STRIP = NO;\n";
        out << "\t\t\t\tDEBUG_INFORMATION_FORMAT = dwarf;\n";
        out << "\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;\n";
        out << "\t\t\t\tENABLE_TESTABILITY = YES;\n";
        out << "\t\t\t\tGCC_DYNAMIC_NO_PIC = NO;\n";
        out << "\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;\n";
        out << "\t\t\t\tGCC_OPTIMIZATION_LEVEL = 0;\n";
        out << "\t\t\t\tGCC_PREPROCESSOR_DEFINITIONS = (\n";
        out << "\t\t\t\t\t\"DEBUG=1\",\n";
        out << "\t\t\t\t\t\"$(inherited)\",\n";
        out << "\t\t\t\t);\n";
        out << "\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;\n";
        out << "\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;\n";
        out << "\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;\n";
        out << "\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;\n";
        out << "\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 13.0;\n";
        out << "\t\t\t\tMETAL_ENABLE_DEBUG_INFO = INCLUDE_SOURCE;\n";
        out << "\t\t\t\tMTL_FAST_MATH = YES;\n";
        out << "\t\t\t\tONLY_ACTIVE_ARCH = YES;\n";
        out << "\t\t\t\tSDKROOT = macosx;\n";
        out << "\t\t\t};\n";
        out << "\t\t\tname = Debug;\n";
        out << "\t\t};\n";

        // Project Release
        out << "\t\t" << releaseConfigProjectUuid_ << " /* Release */ = {\n";
        out << "\t\t\tisa = XCBuildConfiguration;\n";
        out << "\t\t\tbuildSettings = {\n";
        out << "\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;\n";
        out << "\t\t\t\tCLANG_ANALYZER_NONNULL = YES;\n";
        out << "\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = \"c++17\";\n";
        out << "\t\t\t\tCLANG_ENABLE_MODULES = YES;\n";
        out << "\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;\n";
        out << "\t\t\t\tCOPY_PHASE_STRIP = NO;\n";
        out << "\t\t\t\tDEBUG_INFORMATION_FORMAT = \"dwarf-with-dsym\";\n";
        out << "\t\t\t\tENABLE_NS_ASSERTIONS = NO;\n";
        out << "\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;\n";
        out << "\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;\n";
        out << "\t\t\t\tGCC_OPTIMIZATION_LEVEL = fast;\n";
        out << "\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;\n";
        out << "\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;\n";
        out << "\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;\n";
        out << "\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;\n";
        out << "\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 13.0;\n";
        out << "\t\t\t\tMETAL_ENABLE_DEBUG_INFO = NO;\n";
        out << "\t\t\t\tMTL_FAST_MATH = YES;\n";
        out << "\t\t\t\tSDKROOT = macosx;\n";
        out << "\t\t\t};\n";
        out << "\t\t\tname = Release;\n";
        out << "\t\t};\n";

        // Target Debug
        out << "\t\t" << debugConfigTargetUuid_ << " /* Debug */ = {\n";
        out << "\t\t\tisa = XCBuildConfiguration;\n";
        out << "\t\t\tbuildSettings = {\n";
        out << "\t\t\t\tASSTSETCATALOG_COMPILER_APPICON_NAME = AppIcon;\n";
        out << "\t\t\t\tCOMBINE_HIDPI_IMAGES = YES;\n";
        out << "\t\t\t\tCURRENT_PROJECT_VERSION = 1;\n";
        out << "\t\t\t\tGENERATE_INFOPLIST_FILE = YES;\n";

        // Header search paths
        out << "\t\t\t\tHEADER_SEARCH_PATHS = (\n";
        out << "\t\t\t\t\t\"$(inherited)\",\n";
        for (const auto& path : headerSearchPaths_) {
            out << "\t\t\t\t\t" << escapeString(path) << ",\n";
        }
        out << "\t\t\t\t);\n";

        out << "\t\t\t\tINFOPLIST_KEY_NSMainStoryboardFile = \"\";\n";
        out << "\t\t\t\tINFOPLIST_KEY_NSPrincipalClass = NSApplication;\n";
        out << "\t\t\t\tLD_RUNPATH_SEARCH_PATHS = (\n";
        out << "\t\t\t\t\t\"$(inherited)\",\n";
        out << "\t\t\t\t\t\"@executable_path/../Frameworks\",\n";
        out << "\t\t\t\t);\n";

        // Library search paths
        if (!librarySearchPaths_.empty()) {
            out << "\t\t\t\tLIBRARY_SEARCH_PATHS = (\n";
            out << "\t\t\t\t\t\"$(inherited)\",\n";
            for (const auto& path : librarySearchPaths_) {
                out << "\t\t\t\t\t" << escapeString(path) << ",\n";
            }
            out << "\t\t\t\t);\n";
        }

        out << "\t\t\t\tMARKETING_VERSION = 1.0;\n";

        // Other linker flags
        if (!otherLdFlags_.empty()) {
            out << "\t\t\t\tOTHER_LDFLAGS = (\n";
            out << "\t\t\t\t\t\"$(inherited)\",\n";
            for (const auto& flag : otherLdFlags_) {
                out << "\t\t\t\t\t" << escapeString(flag) << ",\n";
            }
            out << "\t\t\t\t);\n";
        }

        out << "\t\t\t\tPRODUCT_BUNDLE_IDENTIFIER = \"com.oflike." << projectName_ << "\";\n";
        out << "\t\t\t\tPRODUCT_NAME = \"$(TARGET_NAME)\";\n";
        out << "\t\t\t\tSWIFT_EMIT_LOC_STRINGS = YES;\n";
        out << "\t\t\t\tSWIFT_OBJC_BRIDGING_HEADER = \"\";\n";
        out << "\t\t\t\tSWIFT_VERSION = 5.0;\n";
        out << "\t\t\t};\n";
        out << "\t\t\tname = Debug;\n";
        out << "\t\t};\n";

        // Target Release
        out << "\t\t" << releaseConfigTargetUuid_ << " /* Release */ = {\n";
        out << "\t\t\tisa = XCBuildConfiguration;\n";
        out << "\t\t\tbuildSettings = {\n";
        out << "\t\t\t\tASSTSETCATALOG_COMPILER_APPICON_NAME = AppIcon;\n";
        out << "\t\t\t\tCOMBINE_HIDPI_IMAGES = YES;\n";
        out << "\t\t\t\tCURRENT_PROJECT_VERSION = 1;\n";
        out << "\t\t\t\tGENERATE_INFOPLIST_FILE = YES;\n";

        // Header search paths
        out << "\t\t\t\tHEADER_SEARCH_PATHS = (\n";
        out << "\t\t\t\t\t\"$(inherited)\",\n";
        for (const auto& path : headerSearchPaths_) {
            out << "\t\t\t\t\t" << escapeString(path) << ",\n";
        }
        out << "\t\t\t\t);\n";

        out << "\t\t\t\tINFOPLIST_KEY_NSMainStoryboardFile = \"\";\n";
        out << "\t\t\t\tINFOPLIST_KEY_NSPrincipalClass = NSApplication;\n";
        out << "\t\t\t\tLD_RUNPATH_SEARCH_PATHS = (\n";
        out << "\t\t\t\t\t\"$(inherited)\",\n";
        out << "\t\t\t\t\t\"@executable_path/../Frameworks\",\n";
        out << "\t\t\t\t);\n";

        // Library search paths
        if (!librarySearchPaths_.empty()) {
            out << "\t\t\t\tLIBRARY_SEARCH_PATHS = (\n";
            out << "\t\t\t\t\t\"$(inherited)\",\n";
            for (const auto& path : librarySearchPaths_) {
                out << "\t\t\t\t\t" << escapeString(path) << ",\n";
            }
            out << "\t\t\t\t);\n";
        }

        out << "\t\t\t\tMARKETING_VERSION = 1.0;\n";

        // Other linker flags
        if (!otherLdFlags_.empty()) {
            out << "\t\t\t\tOTHER_LDFLAGS = (\n";
            out << "\t\t\t\t\t\"$(inherited)\",\n";
            for (const auto& flag : otherLdFlags_) {
                out << "\t\t\t\t\t" << escapeString(flag) << ",\n";
            }
            out << "\t\t\t\t);\n";
        }

        out << "\t\t\t\tPRODUCT_BUNDLE_IDENTIFIER = \"com.oflike." << projectName_ << "\";\n";
        out << "\t\t\t\tPRODUCT_NAME = \"$(TARGET_NAME)\";\n";
        out << "\t\t\t\tSWIFT_EMIT_LOC_STRINGS = YES;\n";
        out << "\t\t\t\tSWIFT_OBJC_BRIDGING_HEADER = \"\";\n";
        out << "\t\t\t\tSWIFT_VERSION = 5.0;\n";
        out << "\t\t\t};\n";
        out << "\t\t\tname = Release;\n";
        out << "\t\t};\n";

        out << "/* End XCBuildConfiguration section */\n\n";
    }

    void writeXCConfigurationList(std::ostream& out) {
        out << "/* Begin XCConfigurationList section */\n";

        // Project
        out << "\t\t" << buildConfigListProjectUuid_ << " /* Build configuration list for PBXProject \"" << projectName_ << "\" */ = {\n";
        out << "\t\t\tisa = XCConfigurationList;\n";
        out << "\t\t\tbuildConfigurations = (\n";
        out << "\t\t\t\t" << debugConfigProjectUuid_ << " /* Debug */,\n";
        out << "\t\t\t\t" << releaseConfigProjectUuid_ << " /* Release */,\n";
        out << "\t\t\t);\n";
        out << "\t\t\tdefaultConfigurationIsVisible = 0;\n";
        out << "\t\t\tdefaultConfigurationName = Release;\n";
        out << "\t\t};\n";

        // Target
        out << "\t\t" << buildConfigListTargetUuid_ << " /* Build configuration list for PBXNativeTarget \"" << projectName_ << "\" */ = {\n";
        out << "\t\t\tisa = XCConfigurationList;\n";
        out << "\t\t\tbuildConfigurations = (\n";
        out << "\t\t\t\t" << debugConfigTargetUuid_ << " /* Debug */,\n";
        out << "\t\t\t\t" << releaseConfigTargetUuid_ << " /* Release */,\n";
        out << "\t\t\t);\n";
        out << "\t\t\tdefaultConfigurationIsVisible = 0;\n";
        out << "\t\t\tdefaultConfigurationName = Release;\n";
        out << "\t\t};\n";

        out << "/* End XCConfigurationList section */\n\n";
    }
};

//==============================================================================
// ProjectGenerator - Main Class
//==============================================================================

class ProjectGenerator {
public:
    ProjectGenerator(const fs::path& oflikePath)
        : oflikePath_(fs::absolute(oflikePath)) {}

    void setOutputPath(const std::string& path) {
        outputPath_ = path;
    }

    void setAddons(const std::vector<std::string>& addons) {
        requestedAddons_ = addons;
    }

    void setPlatform(const std::string& platform) {
        platform_ = platform;
    }

    void setUpdateMode(bool update) {
        updateMode_ = update;
    }

    bool createProject(const std::string& projectName) {
        projectName_ = projectName;

        // Determine output path
        fs::path outputDir;
        if (outputPath_.empty()) {
            outputDir = oflikePath_ / "apps" / "myApps";
        } else {
            outputDir = oflikePath_ / outputPath_;
        }

        projectPath_ = outputDir / projectName_;

        std::cout << Color::Bold << "\nCreating project: " << Color::Cyan << projectName_ << Color::Reset << std::endl;
        std::cout << "Output: " << projectPath_.string() << std::endl;

        // Create directories
        std::cout << "\n" << Color::Bold << "Creating directories..." << Color::Reset << std::endl;
        fs::create_directories(projectPath_ / "src");
        fs::create_directories(projectPath_ / "bin" / "data");
        std::cout << "  " << Color::Green << "✓" << Color::Reset << " Created project structure" << std::endl;

        // Copy templates
        if (!copyTemplates()) {
            return false;
        }

        // Create addons.make
        if (!createAddonsMake()) {
            return false;
        }

        // Collect addon sources
        if (!collectAddons()) {
            return false;
        }

        // Generate Xcode project
        if (!generateXcodeProject()) {
            return false;
        }

        std::cout << "\n" << Color::Green << Color::Bold << "Done!" << Color::Reset
                  << " Open " << Color::Cyan << projectName_ << ".xcodeproj" << Color::Reset << " in Xcode.\n" << std::endl;

        return true;
    }

    bool updateProject(const fs::path& existingProjectPath) {
        projectPath_ = fs::absolute(existingProjectPath);
        projectName_ = projectPath_.filename().string();

        std::cout << Color::Bold << "\nUpdating project: " << Color::Cyan << projectName_ << Color::Reset << std::endl;
        std::cout << "Path: " << projectPath_.string() << std::endl;

        // Read addons.make
        fs::path addonsMake = projectPath_ / "addons.make";
        if (fs::exists(addonsMake)) {
            std::ifstream file(addonsMake);
            std::string line;
            while (std::getline(file, line)) {
                line = trim(line);
                if (!line.empty() && line[0] != '#') {
                    requestedAddons_.push_back(line);
                }
            }
        }

        // Collect addon sources
        if (!collectAddons()) {
            return false;
        }

        // Regenerate Xcode project
        if (!generateXcodeProject()) {
            return false;
        }

        std::cout << "\n" << Color::Green << Color::Bold << "Done!" << Color::Reset
                  << " Project updated.\n" << std::endl;

        return true;
    }

    void listAddons() {
        std::cout << Color::Bold << "\nAvailable addons:" << Color::Reset << std::endl;

        fs::path addonsPath = oflikePath_ / "src" / "addons";

        std::map<std::string, std::vector<std::string>> categorized;

        for (const auto& categoryEntry : fs::directory_iterator(addonsPath)) {
            if (!categoryEntry.is_directory()) continue;

            std::string category = categoryEntry.path().filename().string();
            if (category[0] == '.') continue;

            for (const auto& addonEntry : fs::directory_iterator(categoryEntry.path())) {
                if (!addonEntry.is_directory()) continue;

                std::string addonName = addonEntry.path().filename().string();
                if (addonName[0] == '.') continue;

                categorized[category].push_back(addonName);
            }
        }

        for (const auto& pair : categorized) {
            std::cout << "  [" << Color::Cyan << pair.first << Color::Reset << "]" << std::endl;
            for (const auto& addon : pair.second) {
                std::cout << "    " << addon << std::endl;
            }
        }

        std::cout << std::endl;
    }

private:
    fs::path oflikePath_;
    fs::path projectPath_;
    std::string projectName_;
    std::string outputPath_;
    std::string platform_ = "osx";
    bool updateMode_ = false;
    std::vector<std::string> requestedAddons_;
    std::vector<AddonConfig> loadedAddons_;

    bool copyTemplates() {
        std::cout << "\n" << Color::Bold << "Copying template files..." << Color::Reset << std::endl;

        fs::path templatePath = oflikePath_ / "templates" / "default";

        if (!fs::exists(templatePath)) {
            std::cerr << Color::Red << "Error: Template not found at " << templatePath.string() << Color::Reset << std::endl;
            return false;
        }

        // Copy src files
        for (const auto& entry : fs::directory_iterator(templatePath / "src")) {
            if (entry.is_regular_file()) {
                fs::copy_file(entry.path(), projectPath_ / "src" / entry.path().filename(),
                              fs::copy_options::overwrite_existing);
                std::cout << "  " << Color::Green << "✓" << Color::Reset << " " << entry.path().filename().string() << std::endl;
            }
        }

        // Copy .gitignore if exists
        if (fs::exists(templatePath / ".gitignore")) {
            fs::copy_file(templatePath / ".gitignore", projectPath_ / ".gitignore",
                          fs::copy_options::overwrite_existing);
            std::cout << "  " << Color::Green << "✓" << Color::Reset << " .gitignore" << std::endl;
        }

        return true;
    }

    bool createAddonsMake() {
        if (requestedAddons_.empty()) {
            return true;
        }

        std::cout << "\n" << Color::Bold << "Creating addons.make..." << Color::Reset << std::endl;

        std::ofstream file(projectPath_ / "addons.make");
        if (!file.is_open()) {
            std::cerr << Color::Red << "Error: Could not create addons.make" << Color::Reset << std::endl;
            return false;
        }

        for (const auto& addon : requestedAddons_) {
            file << addon << "\n";
            std::cout << "  " << Color::Green << "✓" << Color::Reset << " " << addon << std::endl;
        }

        return true;
    }

    bool collectAddons() {
        if (requestedAddons_.empty()) {
            return true;
        }

        std::cout << "\n" << Color::Bold << "Collecting addon sources..." << Color::Reset << std::endl;

        std::set<std::string> processedAddons;
        std::vector<std::string> addonsToProcess = requestedAddons_;

        while (!addonsToProcess.empty()) {
            std::string addonName = addonsToProcess.back();
            addonsToProcess.pop_back();

            if (processedAddons.count(addonName)) continue;
            processedAddons.insert(addonName);

            // Find addon path
            fs::path addonPath = findAddonPath(addonName);
            if (addonPath.empty()) {
                std::cerr << Color::Yellow << "  Warning: Addon not found: " << addonName << Color::Reset << std::endl;
                continue;
            }

            AddonConfig config;
            if (config.load(addonPath)) {
                loadedAddons_.push_back(config);
                std::cout << "  " << addonName << ": " << config.sourceFiles.size() << " files" << std::endl;

                // Process dependencies
                for (const auto& dep : config.dependencies) {
                    if (!processedAddons.count(dep)) {
                        addonsToProcess.push_back(dep);
                        std::cout << "  " << Color::Cyan << "(dependency)" << Color::Reset << " " << dep << std::endl;
                    }
                }
            }
        }

        return true;
    }

    fs::path findAddonPath(const std::string& addonName) {
        fs::path addonsPath = oflikePath_ / "src" / "addons";

        // Search in category directories
        for (const auto& categoryEntry : fs::directory_iterator(addonsPath)) {
            if (!categoryEntry.is_directory()) continue;

            fs::path potentialPath = categoryEntry.path() / addonName;
            if (fs::exists(potentialPath) && fs::is_directory(potentialPath)) {
                return potentialPath;
            }
        }

        // Direct path
        fs::path directPath = addonsPath / addonName;
        if (fs::exists(directPath) && fs::is_directory(directPath)) {
            return directPath;
        }

        return fs::path();
    }

    bool generateXcodeProject() {
        std::cout << "\n" << Color::Bold << "Generating Xcode project..." << Color::Reset << std::endl;

        XcodeProjectGenerator xcode(projectName_, projectPath_, oflikePath_);

        // Calculate relative path from project to oflike
        std::string relPath = getRelativePath(projectPath_, oflikePath_);

        // Add header search paths
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/oflike");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/oflike/**");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/core");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/render");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/render/**");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/src/math");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/third_party");
        xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + relPath + "/third_party/**");

        // Add project source files
        for (const auto& entry : fs::directory_iterator(projectPath_ / "src")) {
            if (entry.is_regular_file()) {
                std::string ext = entry.path().extension().string();
                if (ext == ".cpp" || ext == ".c" || ext == ".mm" || ext == ".m" || ext == ".h" || ext == ".hpp" || ext == ".swift") {
                    xcode.addSourceFile(fs::relative(entry.path(), projectPath_), "src");
                }
            }
        }

        // Add oflike core sources
        addSourcesRecursively(xcode, oflikePath_ / "src" / "core", "oflike/core", projectPath_);
        addSourcesRecursively(xcode, oflikePath_ / "src" / "render", "oflike/render", projectPath_);
        addSourcesRecursively(xcode, oflikePath_ / "src" / "oflike", "oflike/oflike", projectPath_);
        addSourcesRecursively(xcode, oflikePath_ / "src" / "math", "oflike/math", projectPath_);
        addSourcesRecursively(xcode, oflikePath_ / "src" / "platform", "oflike/platform", projectPath_);

        // Add third_party sources
        addSourcesRecursively(xcode, oflikePath_ / "third_party", "third_party", projectPath_);

        // Add Metal shaders
        if (fs::exists(oflikePath_ / "shaders")) {
            for (const auto& entry : fs::directory_iterator(oflikePath_ / "shaders")) {
                if (entry.path().extension() == ".metal") {
                    xcode.addSourceFile(fs::relative(entry.path(), projectPath_), "shaders");
                }
            }
        }

        // Add addon sources and header paths
        for (const auto& addon : loadedAddons_) {
            xcode.addHeaderSearchPath("$(PROJECT_DIR)/" + getRelativePath(projectPath_, addon.addonPath));

            for (const auto& src : addon.sourceFiles) {
                xcode.addSourceFile(fs::relative(src, projectPath_), "addons/" + addon.name);
            }

            // Add frameworks from addon
            for (const auto& fw : addon.frameworks) {
                xcode.addFramework(fw);
            }

            // Add ldflags
            for (const auto& flag : addon.ldflags) {
                xcode.addOtherLdFlag(flag);
            }
        }

        // Add data folder as resource
        xcode.addResourceFolder(fs::path("bin/data"));

        // Add required frameworks
        xcode.addFramework("Metal");
        xcode.addFramework("MetalKit");
        xcode.addFramework("Cocoa");
        xcode.addFramework("QuartzCore");
        xcode.addFramework("CoreFoundation");
        xcode.addFramework("IOKit");

        if (!xcode.generate()) {
            return false;
        }

        std::cout << "  " << Color::Green << "✓" << Color::Reset << " " << projectName_ << ".xcodeproj" << std::endl;

        return true;
    }

    void addSourcesRecursively(XcodeProjectGenerator& xcode, const fs::path& dir,
                               const std::string& group, const fs::path& relativeFrom) {
        if (!fs::exists(dir)) return;

        std::vector<std::string> extensions = {".h", ".hpp", ".cpp", ".c", ".mm", ".m", ".swift"};

        for (const auto& entry : fs::recursive_directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;

            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

            bool validExt = false;
            for (const auto& e : extensions) {
                if (ext == e) {
                    validExt = true;
                    break;
                }
            }

            if (validExt) {
                xcode.addSourceFile(fs::relative(entry.path(), relativeFrom), group);
            }
        }
    }
};

//==============================================================================
// Main
//==============================================================================

void printHelp(const char* programName) {
    std::cout << Color::Bold << "\noflike-metal Project Generator" << Color::Reset << "\n\n";
    std::cout << "Usage:\n";
    std::cout << "  " << programName << " <projectName> [options]   Create new project\n";
    std::cout << "  " << programName << " -u <projectPath>          Update existing project\n";
    std::cout << "  " << programName << " -l                        List available addons\n\n";

    std::cout << "Options:\n";
    std::cout << "  -a, --addons <list>   Addons to include (comma-separated)\n";
    std::cout << "  -o, --output <path>   Output path (default: apps/myApps)\n";
    std::cout << "  -p, --platform <p>    Platform: osx or ios (default: osx)\n";
    std::cout << "  -u, --update          Update existing project\n";
    std::cout << "  -l, --list            List available addons\n";
    std::cout << "  -h, --help            Show this help\n\n";

    std::cout << "Examples:\n";
    std::cout << "  " << programName << " MyApp\n";
    std::cout << "  " << programName << " MyApp -a ofxOsc,ofxGui\n";
    std::cout << "  " << programName << " MyApp -o apps/experiments -a ofxSharp\n";
    std::cout << "  " << programName << " -u apps/myApps/MyApp\n\n";
}

int main(int argc, char* argv[]) {
    srand(static_cast<unsigned int>(time(nullptr)));

    if (argc < 2) {
        printHelp(argv[0]);
        return 1;
    }

    // Find oflike path (relative to executable or via env)
    fs::path oflikePath;

    // Check OFLIKE_PATH environment variable
    char* envPath = std::getenv("OFLIKE_PATH");
    if (envPath) {
        oflikePath = fs::path(envPath);
    } else {
        // Assume executable is in projectGenerator/ directory
        fs::path exePath = fs::path(argv[0]).parent_path();
        oflikePath = fs::absolute(exePath / "..");
    }

    if (!fs::exists(oflikePath / "src" / "oflike")) {
        std::cerr << Color::Red << "Error: Could not find oflike-metal at " << oflikePath.string() << Color::Reset << std::endl;
        std::cerr << "Set OFLIKE_PATH environment variable or run from projectGenerator directory." << std::endl;
        return 1;
    }

    ProjectGenerator generator(oflikePath);

    std::string projectName;
    std::string outputPath;
    std::string updatePath;
    std::vector<std::string> addons;
    std::string platform = "osx";
    bool updateMode = false;
    bool listMode = false;

    // Parse arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            printHelp(argv[0]);
            return 0;
        }
        else if (arg == "-l" || arg == "--list") {
            listMode = true;
        }
        else if (arg == "-u" || arg == "--update") {
            updateMode = true;
            if (i + 1 < argc && argv[i + 1][0] != '-') {
                updatePath = argv[++i];
            }
        }
        else if ((arg == "-a" || arg == "--addons") && i + 1 < argc) {
            addons = split(argv[++i], ',');
        }
        else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            outputPath = argv[++i];
        }
        else if ((arg == "-p" || arg == "--platform") && i + 1 < argc) {
            platform = argv[++i];
        }
        else if (arg[0] != '-') {
            if (updateMode && updatePath.empty()) {
                updatePath = arg;
            } else {
                projectName = arg;
            }
        }
    }

    // Execute
    if (listMode) {
        generator.listAddons();
        return 0;
    }

    if (updateMode) {
        if (updatePath.empty()) {
            std::cerr << Color::Red << "Error: No project path specified for update" << Color::Reset << std::endl;
            return 1;
        }
        generator.setAddons(addons);
        generator.setPlatform(platform);
        return generator.updateProject(updatePath) ? 0 : 1;
    }

    if (projectName.empty()) {
        std::cerr << Color::Red << "Error: No project name specified" << Color::Reset << std::endl;
        printHelp(argv[0]);
        return 1;
    }

    generator.setOutputPath(outputPath);
    generator.setAddons(addons);
    generator.setPlatform(platform);

    return generator.createProject(projectName) ? 0 : 1;
}
