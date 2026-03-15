import Foundation

class XcodeProjectGenerator {
    struct FileReference {
        let uuid: String
        let buildFileUuid: String
        let path: URL
        let name: String
        let fileType: String
        let isSource: Bool
        let isResource: Bool
        let isFramework: Bool
    }

    private let projectName: String
    private let projectPath: URL
    private let oflikePath: URL

    private var projectUuid: String
    private var mainGroupUuid: String
    private var productsGroupUuid: String
    private var appTargetUuid: String
    private var buildConfigListProjectUuid: String
    private var buildConfigListTargetUuid: String
    private var debugConfigProjectUuid: String
    private var releaseConfigProjectUuid: String
    private var debugConfigTargetUuid: String
    private var releaseConfigTargetUuid: String
    private var sourceBuildPhaseUuid: String
    private var frameworkBuildPhaseUuid: String
    private var resourceBuildPhaseUuid: String
    private var appProductUuid: String

    private var files: [FileReference] = []
    private var groups: [String: [String]] = [:]
    private var groupUuids: [String: String] = [:]
    private var addedFrameworks: Set<String> = []

    private var headerSearchPaths: [String] = []
    private var librarySearchPaths: [String] = []
    private var otherLdFlags: [String] = []

    private static var uuidCounter = 0

    init(projectName: String, projectPath: URL, oflikePath: URL) {
        self.projectName = projectName
        self.projectPath = projectPath
        self.oflikePath = oflikePath

        // Generate UUIDs
        projectUuid = Self.generateUUID()
        mainGroupUuid = Self.generateUUID()
        productsGroupUuid = Self.generateUUID()
        appTargetUuid = Self.generateUUID()
        buildConfigListProjectUuid = Self.generateUUID()
        buildConfigListTargetUuid = Self.generateUUID()
        debugConfigProjectUuid = Self.generateUUID()
        releaseConfigProjectUuid = Self.generateUUID()
        debugConfigTargetUuid = Self.generateUUID()
        releaseConfigTargetUuid = Self.generateUUID()
        sourceBuildPhaseUuid = Self.generateUUID()
        frameworkBuildPhaseUuid = Self.generateUUID()
        resourceBuildPhaseUuid = Self.generateUUID()
        appProductUuid = Self.generateUUID()
    }

    private static func generateUUID() -> String {
        uuidCounter += 1
        let time = UInt32(Date().timeIntervalSince1970)
        let random = UInt32.random(in: 0...UInt32.max)
        return String(format: "%08X%08X%08X", time + UInt32(uuidCounter), random, UInt32(uuidCounter * 10000))
    }

    func addSourceFile(_ path: URL, group: String) {
        let relativePath = self.relativePath(from: projectPath, to: path)

        let ref = FileReference(
            uuid: Self.generateUUID(),
            buildFileUuid: Self.generateUUID(),
            path: URL(fileURLWithPath: relativePath),
            name: path.lastPathComponent,
            fileType: getFileType(path),
            isSource: isSourceFile(path),
            isResource: false,
            isFramework: false
        )

        files.append(ref)

        if groups[group] == nil {
            groups[group] = []
        }
        groups[group]?.append(ref.uuid)
    }

    func addResourceFolder(_ path: URL) {
        // Check if the path is under projectPath, if so make it relative
        let relativePath: String
        if path.path.hasPrefix(projectPath.path) {
            // Extract just the relative part
            let pathStr = path.path
            let projectPathStr = projectPath.path
            relativePath = String(pathStr.dropFirst(projectPathStr.count + 1)) // +1 for the /
        } else {
            relativePath = self.relativePath(from: projectPath, to: path)
        }

        let ref = FileReference(
            uuid: Self.generateUUID(),
            buildFileUuid: Self.generateUUID(),
            path: URL(fileURLWithPath: relativePath),
            name: path.lastPathComponent,
            fileType: "folder",
            isSource: false,
            isResource: true,
            isFramework: false
        )

        files.append(ref)

        if groups["Resources"] == nil {
            groups["Resources"] = []
        }
        groups["Resources"]?.append(ref.uuid)
    }

    func addFramework(_ name: String) {
        guard !addedFrameworks.contains(name) else { return }
        addedFrameworks.insert(name)

        let ref = FileReference(
            uuid: Self.generateUUID(),
            buildFileUuid: Self.generateUUID(),
            path: URL(fileURLWithPath: "/System/Library/Frameworks/\(name).framework"),
            name: "\(name).framework",
            fileType: "wrapper.framework",
            isSource: false,
            isResource: false,
            isFramework: true
        )

        files.append(ref)

        if groups["Frameworks"] == nil {
            groups["Frameworks"] = []
        }
        groups["Frameworks"]?.append(ref.uuid)
    }

    func addHeaderSearchPath(_ path: String) {
        headerSearchPaths.append(path)
    }

    func addLibrarySearchPath(_ path: String) {
        librarySearchPaths.append(path)
    }

    func addOtherLdFlag(_ flag: String) {
        otherLdFlags.append(flag)
    }

    func generate() throws {
        let xcodeproj = projectPath.appendingPathComponent("\(projectName).xcodeproj")
        try FileManager.default.createDirectory(at: xcodeproj, withIntermediateDirectories: true)

        let pbxprojPath = xcodeproj.appendingPathComponent("project.pbxproj")
        let content = generatePbxproj()
        try content.write(to: pbxprojPath, atomically: true, encoding: .utf8)
    }

    private func generatePbxproj() -> String {
        // Ensure all groups have UUIDs
        for (groupName, _) in groups {
            if groupUuids[groupName] == nil {
                groupUuids[groupName] = Self.generateUUID()
            }
        }

        var out = ""
        out += "// !$*UTF8*$!\n"
        out += "{\n"
        out += "\tarchiveVersion = 1;\n"
        out += "\tclasses = {\n\t};\n"
        out += "\tobjectVersion = 56;\n"
        out += "\tobjects = {\n\n"

        out += writePBXBuildFile()
        out += writePBXFileReference()
        out += writePBXFrameworksBuildPhase()
        out += writePBXGroup()
        out += writePBXNativeTarget()
        out += writePBXProject()
        out += writePBXResourcesBuildPhase()
        out += writePBXSourcesBuildPhase()
        out += writeXCBuildConfiguration()
        out += writeXCConfigurationList()

        out += "\t};\n"
        out += "\trootObject = \(projectUuid) /* Project object */;\n"
        out += "}\n"

        return out
    }

    private func writePBXBuildFile() -> String {
        var out = "/* Begin PBXBuildFile section */\n"

        for file in files {
            if file.isSource || file.isFramework || file.isResource {
                let phase = file.isSource ? "Sources" : (file.isFramework ? "Frameworks" : "Resources")
                out += "\t\t\(file.buildFileUuid) /* \(file.name) in \(phase) */ = {isa = PBXBuildFile; fileRef = \(file.uuid) /* \(file.name) */; };\n"
            }
        }

        out += "/* End PBXBuildFile section */\n\n"
        return out
    }

    private func writePBXFileReference() -> String {
        var out = "/* Begin PBXFileReference section */\n"

        // App product
        out += "\t\t\(appProductUuid) /* \(projectName).app */ = {isa = PBXFileReference; "
        out += "explicitFileType = wrapper.application; includeInIndex = 0; path = "
        out += "\(escapeString("\(projectName).app")); sourceTree = BUILT_PRODUCTS_DIR; };\n"

        // All files
        for file in files {
            out += "\t\t\(file.uuid) /* \(file.name) */ = {isa = PBXFileReference; "

            if file.isFramework {
                out += "lastKnownFileType = \(file.fileType); name = \(escapeString(file.name))"
                out += "; path = \(escapeString(file.path.path)); sourceTree = SDKROOT; };\n"
            } else {
                out += "lastKnownFileType = \(file.fileType); "
                if file.name != file.path.lastPathComponent {
                    out += "name = \(escapeString(file.name)); "
                }
                out += "path = \(escapeString(file.path.path)); sourceTree = \"<group>\"; };\n"
            }
        }

        out += "/* End PBXFileReference section */\n\n"
        return out
    }

    private func writePBXFrameworksBuildPhase() -> String {
        var out = "/* Begin PBXFrameworksBuildPhase section */\n"
        out += "\t\t\(frameworkBuildPhaseUuid) /* Frameworks */ = {\n"
        out += "\t\t\tisa = PBXFrameworksBuildPhase;\n"
        out += "\t\t\tbuildActionMask = 2147483647;\n"
        out += "\t\t\tfiles = (\n"

        for file in files where file.isFramework {
            out += "\t\t\t\t\(file.buildFileUuid) /* \(file.name) in Frameworks */,\n"
        }

        out += "\t\t\t);\n"
        out += "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n"
        out += "\t\t};\n"
        out += "/* End PBXFrameworksBuildPhase section */\n\n"
        return out
    }

    private func writePBXGroup() -> String {
        var out = "/* Begin PBXGroup section */\n"

        // Main group
        out += "\t\t\(mainGroupUuid) = {\n"
        out += "\t\t\tisa = PBXGroup;\n"
        out += "\t\t\tchildren = (\n"

        for (groupName, _) in groupUuids.sorted(by: { $0.key < $1.key }) {
            out += "\t\t\t\t\(groupUuids[groupName]!) /* \(groupName) */,\n"
        }
        out += "\t\t\t\t\(productsGroupUuid) /* Products */,\n"

        out += "\t\t\t);\n"
        out += "\t\t\tsourceTree = \"<group>\";\n"
        out += "\t\t};\n"

        // Products group
        out += "\t\t\(productsGroupUuid) /* Products */ = {\n"
        out += "\t\t\tisa = PBXGroup;\n"
        out += "\t\t\tchildren = (\n"
        out += "\t\t\t\t\(appProductUuid) /* \(projectName).app */,\n"
        out += "\t\t\t);\n"
        out += "\t\t\tname = Products;\n"
        out += "\t\t\tsourceTree = \"<group>\";\n"
        out += "\t\t};\n"

        // Custom groups
        for (groupName, fileUuids) in groups.sorted(by: { $0.key < $1.key }) {
            out += "\t\t\(groupUuids[groupName]!) /* \(groupName) */ = {\n"
            out += "\t\t\tisa = PBXGroup;\n"
            out += "\t\t\tchildren = (\n"

            for uuid in fileUuids {
                if let file = files.first(where: { $0.uuid == uuid }) {
                    out += "\t\t\t\t\(uuid) /* \(file.name) */,\n"
                }
            }

            out += "\t\t\t);\n"
            out += "\t\t\tname = \(escapeString(groupName));\n"
            out += "\t\t\tsourceTree = \"<group>\";\n"
            out += "\t\t};\n"
        }

        out += "/* End PBXGroup section */\n\n"
        return out
    }

    private func writePBXNativeTarget() -> String {
        var out = "/* Begin PBXNativeTarget section */\n"
        out += "\t\t\(appTargetUuid) /* \(projectName) */ = {\n"
        out += "\t\t\tisa = PBXNativeTarget;\n"
        out += "\t\t\tbuildConfigurationList = \(buildConfigListTargetUuid) /* Build configuration list for PBXNativeTarget \"\(projectName)\" */;\n"
        out += "\t\t\tbuildPhases = (\n"
        out += "\t\t\t\t\(sourceBuildPhaseUuid) /* Sources */,\n"
        out += "\t\t\t\t\(frameworkBuildPhaseUuid) /* Frameworks */,\n"
        out += "\t\t\t\t\(resourceBuildPhaseUuid) /* Resources */,\n"
        out += "\t\t\t);\n"
        out += "\t\t\tbuildRules = (\n\t\t\t);\n"
        out += "\t\t\tdependencies = (\n\t\t\t);\n"
        out += "\t\t\tname = \(escapeString(projectName));\n"
        out += "\t\t\tproductName = \(escapeString(projectName));\n"
        out += "\t\t\tproductReference = \(appProductUuid) /* \(projectName).app */;\n"
        out += "\t\t\tproductType = \"com.apple.product-type.application\";\n"
        out += "\t\t};\n"
        out += "/* End PBXNativeTarget section */\n\n"
        return out
    }

    private func writePBXProject() -> String {
        var out = "/* Begin PBXProject section */\n"
        out += "\t\t\(projectUuid) /* Project object */ = {\n"
        out += "\t\t\tisa = PBXProject;\n"
        out += "\t\t\tattributes = {\n"
        out += "\t\t\t\tBuildIndependentTargetsInParallel = 1;\n"
        out += "\t\t\t\tLastUpgradeCheck = 1500;\n"
        out += "\t\t\t};\n"
        out += "\t\t\tbuildConfigurationList = \(buildConfigListProjectUuid) /* Build configuration list for PBXProject \"\(projectName)\" */;\n"
        out += "\t\t\tcompatibilityVersion = \"Xcode 14.0\";\n"
        out += "\t\t\tdevelopmentRegion = en;\n"
        out += "\t\t\thasScannedForEncodings = 0;\n"
        out += "\t\t\tknownRegions = (\n\t\t\t\ten,\n\t\t\t\tBase,\n\t\t\t);\n"
        out += "\t\t\tmainGroup = \(mainGroupUuid);\n"
        out += "\t\t\tproductRefGroup = \(productsGroupUuid) /* Products */;\n"
        out += "\t\t\tprojectDirPath = \"\";\n"
        out += "\t\t\tprojectRoot = \"\";\n"
        out += "\t\t\ttargets = (\n"
        out += "\t\t\t\t\(appTargetUuid) /* \(projectName) */,\n"
        out += "\t\t\t);\n"
        out += "\t\t};\n"
        out += "/* End PBXProject section */\n\n"
        return out
    }

    private func writePBXResourcesBuildPhase() -> String {
        var out = "/* Begin PBXResourcesBuildPhase section */\n"
        out += "\t\t\(resourceBuildPhaseUuid) /* Resources */ = {\n"
        out += "\t\t\tisa = PBXResourcesBuildPhase;\n"
        out += "\t\t\tbuildActionMask = 2147483647;\n"
        out += "\t\t\tfiles = (\n"

        for file in files where file.isResource {
            out += "\t\t\t\t\(file.buildFileUuid) /* \(file.name) in Resources */,\n"
        }

        out += "\t\t\t);\n"
        out += "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n"
        out += "\t\t};\n"
        out += "/* End PBXResourcesBuildPhase section */\n\n"
        return out
    }

    private func writePBXSourcesBuildPhase() -> String {
        var out = "/* Begin PBXSourcesBuildPhase section */\n"
        out += "\t\t\(sourceBuildPhaseUuid) /* Sources */ = {\n"
        out += "\t\t\tisa = PBXSourcesBuildPhase;\n"
        out += "\t\t\tbuildActionMask = 2147483647;\n"
        out += "\t\t\tfiles = (\n"

        for file in files where file.isSource {
            out += "\t\t\t\t\(file.buildFileUuid) /* \(file.name) in Sources */,\n"
        }

        out += "\t\t\t);\n"
        out += "\t\t\trunOnlyForDeploymentPostprocessing = 0;\n"
        out += "\t\t};\n"
        out += "/* End PBXSourcesBuildPhase section */\n\n"
        return out
    }

    private func writeXCBuildConfiguration() -> String {
        var out = "/* Begin XCBuildConfiguration section */\n"

        // Project Debug
        out += "\t\t\(debugConfigProjectUuid) /* Debug */ = {\n"
        out += "\t\t\tisa = XCBuildConfiguration;\n"
        out += "\t\t\tbuildSettings = {\n"
        out += writeProjectBuildSettings(debug: true)
        out += "\t\t\t};\n"
        out += "\t\t\tname = Debug;\n"
        out += "\t\t};\n"

        // Project Release
        out += "\t\t\(releaseConfigProjectUuid) /* Release */ = {\n"
        out += "\t\t\tisa = XCBuildConfiguration;\n"
        out += "\t\t\tbuildSettings = {\n"
        out += writeProjectBuildSettings(debug: false)
        out += "\t\t\t};\n"
        out += "\t\t\tname = Release;\n"
        out += "\t\t};\n"

        // Target Debug
        out += "\t\t\(debugConfigTargetUuid) /* Debug */ = {\n"
        out += "\t\t\tisa = XCBuildConfiguration;\n"
        out += "\t\t\tbuildSettings = {\n"
        out += writeTargetBuildSettings(debug: true)
        out += "\t\t\t};\n"
        out += "\t\t\tname = Debug;\n"
        out += "\t\t};\n"

        // Target Release
        out += "\t\t\(releaseConfigTargetUuid) /* Release */ = {\n"
        out += "\t\t\tisa = XCBuildConfiguration;\n"
        out += "\t\t\tbuildSettings = {\n"
        out += writeTargetBuildSettings(debug: false)
        out += "\t\t\t};\n"
        out += "\t\t\tname = Release;\n"
        out += "\t\t};\n"

        out += "/* End XCBuildConfiguration section */\n\n"
        return out
    }

    private func writeProjectBuildSettings(debug: Bool) -> String {
        var out = ""
        out += "\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;\n"
        out += "\t\t\t\tCLANG_ANALYZER_NONNULL = YES;\n"
        out += "\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = \"c++17\";\n"
        out += "\t\t\t\tCLANG_ENABLE_MODULES = YES;\n"
        out += "\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;\n"
        out += "\t\t\t\tCOPY_PHASE_STRIP = NO;\n"

        if debug {
            out += "\t\t\t\tDEBUG_INFORMATION_FORMAT = dwarf;\n"
            out += "\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;\n"
            out += "\t\t\t\tENABLE_TESTABILITY = YES;\n"
            out += "\t\t\t\tGCC_DYNAMIC_NO_PIC = NO;\n"
            out += "\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;\n"
            out += "\t\t\t\tGCC_OPTIMIZATION_LEVEL = 0;\n"
            out += "\t\t\t\tGCC_PREPROCESSOR_DEFINITIONS = (\n"
            out += "\t\t\t\t\t\"DEBUG=1\",\n"
            out += "\t\t\t\t\t\"$(inherited)\",\n"
            out += "\t\t\t\t);\n"
            out += "\t\t\t\tMETAL_ENABLE_DEBUG_INFO = INCLUDE_SOURCE;\n"
            out += "\t\t\t\tONLY_ACTIVE_ARCH = YES;\n"
        } else {
            out += "\t\t\t\tDEBUG_INFORMATION_FORMAT = \"dwarf-with-dsym\";\n"
            out += "\t\t\t\tENABLE_NS_ASSERTIONS = NO;\n"
            out += "\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;\n"
            out += "\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;\n"
            out += "\t\t\t\tGCC_OPTIMIZATION_LEVEL = fast;\n"
            out += "\t\t\t\tMETAL_ENABLE_DEBUG_INFO = NO;\n"
        }

        out += "\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;\n"
        out += "\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;\n"
        out += "\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;\n"
        out += "\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;\n"
        out += "\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 13.0;\n"
        out += "\t\t\t\tMTL_FAST_MATH = YES;\n"
        out += "\t\t\t\tSDKROOT = macosx;\n"

        return out
    }

    private func writeTargetBuildSettings(debug: Bool) -> String {
        var out = ""
        out += "\t\t\t\tASSETCATALOG_COMPILER_APPICON_NAME = AppIcon;\n"
        out += "\t\t\t\tCOMBINE_HIDPI_IMAGES = YES;\n"
        out += "\t\t\t\tCURRENT_PROJECT_VERSION = 1;\n"
        out += "\t\t\t\tGENERATE_INFOPLIST_FILE = YES;\n"

        // Header search paths
        out += "\t\t\t\tHEADER_SEARCH_PATHS = (\n"
        out += "\t\t\t\t\t\"$(inherited)\",\n"
        for path in headerSearchPaths {
            out += "\t\t\t\t\t\(escapeString(path)),\n"
        }
        out += "\t\t\t\t);\n"

        out += "\t\t\t\tINFOPLIST_KEY_NSMainStoryboardFile = \"\";\n"
        out += "\t\t\t\tINFOPLIST_KEY_NSPrincipalClass = NSApplication;\n"
        out += "\t\t\t\tLD_RUNPATH_SEARCH_PATHS = (\n"
        out += "\t\t\t\t\t\"$(inherited)\",\n"
        out += "\t\t\t\t\t\"@executable_path/../Frameworks\",\n"
        out += "\t\t\t\t);\n"

        // Library search paths
        if !librarySearchPaths.isEmpty {
            out += "\t\t\t\tLIBRARY_SEARCH_PATHS = (\n"
            out += "\t\t\t\t\t\"$(inherited)\",\n"
            for path in librarySearchPaths {
                out += "\t\t\t\t\t\(escapeString(path)),\n"
            }
            out += "\t\t\t\t);\n"
        }

        out += "\t\t\t\tMARKETING_VERSION = 1.0;\n"

        // Other linker flags
        if !otherLdFlags.isEmpty {
            out += "\t\t\t\tOTHER_LDFLAGS = (\n"
            out += "\t\t\t\t\t\"$(inherited)\",\n"
            for flag in otherLdFlags {
                out += "\t\t\t\t\t\(escapeString(flag)),\n"
            }
            out += "\t\t\t\t);\n"
        }

        out += "\t\t\t\tPRODUCT_BUNDLE_IDENTIFIER = \"com.oflike.\(sanitizeBundleId(projectName))\";\n"
        out += "\t\t\t\tPRODUCT_NAME = \"$(TARGET_NAME)\";\n"
        out += "\t\t\t\tSWIFT_EMIT_LOC_STRINGS = YES;\n"
        out += "\t\t\t\tSWIFT_OBJC_BRIDGING_HEADER = \"\";\n"
        out += "\t\t\t\tSWIFT_VERSION = 5.0;\n"

        return out
    }

    private func writeXCConfigurationList() -> String {
        var out = "/* Begin XCConfigurationList section */\n"

        // Project
        out += "\t\t\(buildConfigListProjectUuid) /* Build configuration list for PBXProject \"\(projectName)\" */ = {\n"
        out += "\t\t\tisa = XCConfigurationList;\n"
        out += "\t\t\tbuildConfigurations = (\n"
        out += "\t\t\t\t\(debugConfigProjectUuid) /* Debug */,\n"
        out += "\t\t\t\t\(releaseConfigProjectUuid) /* Release */,\n"
        out += "\t\t\t);\n"
        out += "\t\t\tdefaultConfigurationIsVisible = 0;\n"
        out += "\t\t\tdefaultConfigurationName = Release;\n"
        out += "\t\t};\n"

        // Target
        out += "\t\t\(buildConfigListTargetUuid) /* Build configuration list for PBXNativeTarget \"\(projectName)\" */ = {\n"
        out += "\t\t\tisa = XCConfigurationList;\n"
        out += "\t\t\tbuildConfigurations = (\n"
        out += "\t\t\t\t\(debugConfigTargetUuid) /* Debug */,\n"
        out += "\t\t\t\t\(releaseConfigTargetUuid) /* Release */,\n"
        out += "\t\t\t);\n"
        out += "\t\t\tdefaultConfigurationIsVisible = 0;\n"
        out += "\t\t\tdefaultConfigurationName = Release;\n"
        out += "\t\t};\n"

        out += "/* End XCConfigurationList section */\n\n"
        return out
    }

    // MARK: - Helpers

    private func getFileType(_ path: URL) -> String {
        let ext = path.pathExtension.lowercased()

        switch ext {
        case "h", "hpp": return "sourcecode.c.h"
        case "c": return "sourcecode.c.c"
        case "cpp": return "sourcecode.cpp.cpp"
        case "m": return "sourcecode.c.objc"
        case "mm": return "sourcecode.cpp.objcpp"
        case "swift": return "sourcecode.swift"
        case "metal": return "sourcecode.metal"
        case "plist": return "text.plist.xml"
        case "xcassets": return "folder.assetcatalog"
        case "storyboard": return "file.storyboard"
        default: return "file"
        }
    }

    private func isSourceFile(_ path: URL) -> Bool {
        let ext = path.pathExtension.lowercased()
        return ["c", "cpp", "m", "mm", "swift", "metal"].contains(ext)
    }

    private func escapeString(_ str: String) -> String {
        if str.contains(" ") || str.contains("/") || str.contains("(") ||
           str.contains(")") || str.contains("$") || str.contains("\"") {
            return "\"\(str)\""
        }
        return str
    }

    private func sanitizeBundleId(_ str: String) -> String {
        // Bundle ID can only contain alphanumeric, hyphen, and period
        var result = ""
        for char in str {
            if char.isLetter || char.isNumber || char == "-" || char == "." {
                result.append(char)
            } else if char == "_" {
                result.append("-")  // Replace underscore with hyphen
            }
            // Skip other characters
        }
        return result
    }

    private func relativePath(from: URL, to: URL) -> String {
        let fromComponents = from.standardized.pathComponents
        let toComponents = to.standardized.pathComponents

        var commonLength = 0
        for i in 0..<min(fromComponents.count, toComponents.count) {
            if fromComponents[i] == toComponents[i] {
                commonLength = i + 1
            } else {
                break
            }
        }

        let upCount = fromComponents.count - commonLength
        var result = Array(repeating: "..", count: upCount)
        result.append(contentsOf: toComponents[commonLength...])

        return result.joined(separator: "/")
    }
}
