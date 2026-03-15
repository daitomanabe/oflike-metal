import Foundation
import SwiftUI
import AppKit

// MARK: - Data Models

struct AddonInfo: Identifiable {
    let id = UUID()
    let name: String
    let description: String
    let category: String
    let isNative: Bool

    init(name: String, category: String, description: String = "") {
        self.name = name
        self.category = category
        self.description = description
        self.isNative = category == "apple_native"
    }
}

struct AddonCategory: Identifiable {
    let id = UUID()
    let name: String
    var addons: [AddonInfo]
}

enum GenerationResult {
    case none
    case success
    case failure
}

struct ExampleInfo: Identifiable {
    let id = UUID()
    let name: String
    let path: URL
    var description: String
    var sourceFiles: [URL]
    var requiredAddons: [String]
    var hasXcodeProject: Bool

    init(name: String, path: URL) {
        self.name = name
        self.path = path
        self.description = ""
        self.sourceFiles = []
        self.requiredAddons = []
        self.hasXcodeProject = false
    }
}

// MARK: - Project Generator Model

@MainActor
class ProjectGeneratorModel: ObservableObject {
    // Settings
    @Published var projectName: String = ""
    @Published var outputPath: String = "apps/myApps"
    @Published var platform: String = "osx"
    @Published var updateMode: Bool = false
    @Published var updatePath: String = ""

    // Addons
    @Published var addonCategories: [AddonCategory] = []
    @Published var selectedAddons: Set<String> = []

    // Examples
    @Published var examples: [ExampleInfo] = []
    @Published var selectedExamples: Set<String> = []

    // State
    @Published var isGenerating: Bool = false
    @Published var consoleOutput: String = ""
    @Published var lastResult: GenerationResult = .none
    @Published var lastProjectPath: String = ""

    // Paths
    @Published var oflikePathString: String = ""

    init() {
        // Try to auto-detect oflike path on init
        let detectedPath = findOflikePath()
        if FileManager.default.fileExists(atPath: detectedPath.appendingPathComponent("src/oflike").path) {
            oflikePathString = detectedPath.path
        }
    }

    private var oflikePath: URL {
        // If manually set, use that
        if !oflikePathString.isEmpty {
            return URL(fileURLWithPath: oflikePathString)
        }

        // Try to find automatically
        return findOflikePath()
    }

    private func findOflikePath() -> URL {
        // Method 1: Get executable path and go up from there
        // The executable is in: projectGenerator/ProjectGeneratorApp/.build/release/ProjectGeneratorApp
        // We need: oflike-metal root (3 levels up from ProjectGeneratorApp, then 1 up from projectGenerator)
        let executableURL = URL(fileURLWithPath: CommandLine.arguments[0]).standardized

        // Try going up from executable path
        var testPath = executableURL.deletingLastPathComponent() // .build/release or similar
        for _ in 0..<6 {  // Try up to 6 levels up
            if FileManager.default.fileExists(atPath: testPath.appendingPathComponent("src/oflike").path) {
                return testPath
            }
            testPath = testPath.deletingLastPathComponent()
        }

        // Method 2: Try relative to working directory
        let workingDir = URL(fileURLWithPath: FileManager.default.currentDirectoryPath)

        // Check if we're in ProjectGeneratorApp directory
        var checkPath = workingDir
        for _ in 0..<4 {
            if FileManager.default.fileExists(atPath: checkPath.appendingPathComponent("src/oflike").path) {
                return checkPath
            }
            checkPath = checkPath.deletingLastPathComponent()
        }

        // Method 3: Check common locations
        let homeDir = FileManager.default.homeDirectoryForCurrentUser
        let commonPaths = [
            homeDir.appendingPathComponent("Developer/oflike-metal"),
            homeDir.appendingPathComponent("Projects/oflike-metal"),
            URL(fileURLWithPath: "/Users/rhizomacbookproretina30/Abstract Engine Dropbox/daito manabe/dm_web/sub-domain/daito-lab/oflike-metal/implementation/oflike-metal-clean")
        ]

        for path in commonPaths {
            if FileManager.default.fileExists(atPath: path.appendingPathComponent("src/oflike").path) {
                return path
            }
        }

        // Default fallback - return working directory
        return workingDir
    }

    var fullOutputPath: String {
        let basePath = oflikePath.appendingPathComponent(outputPath)
        return basePath.appendingPathComponent(projectName).path
    }

    var canGenerate: Bool {
        if updateMode {
            return !updatePath.isEmpty
        }
        return !projectName.isEmpty && !projectName.contains(" ")
    }

    // MARK: - Addon Loading

    func loadAddons() {
        log("oflike-metal path: \(oflikePath.path)")

        let addonsPath = oflikePath.appendingPathComponent("src/addons")

        guard FileManager.default.fileExists(atPath: addonsPath.path) else {
            log("Warning: Addons directory not found at \(addonsPath.path)")
            log("Please select the correct oflike-metal directory using the folder button.")
            return
        }

        var categories: [AddonCategory] = []

        do {
            let categoryDirs = try FileManager.default.contentsOfDirectory(
                at: addonsPath,
                includingPropertiesForKeys: [.isDirectoryKey],
                options: [.skipsHiddenFiles]
            )

            for categoryDir in categoryDirs {
                var isDir: ObjCBool = false
                guard FileManager.default.fileExists(atPath: categoryDir.path, isDirectory: &isDir),
                      isDir.boolValue else { continue }

                let categoryName = categoryDir.lastPathComponent
                var addons: [AddonInfo] = []

                let addonDirs = try FileManager.default.contentsOfDirectory(
                    at: categoryDir,
                    includingPropertiesForKeys: [.isDirectoryKey],
                    options: [.skipsHiddenFiles]
                )

                for addonDir in addonDirs {
                    var isAddonDir: ObjCBool = false
                    guard FileManager.default.fileExists(atPath: addonDir.path, isDirectory: &isAddonDir),
                          isAddonDir.boolValue else { continue }

                    let addonName = addonDir.lastPathComponent

                    // Read description from README if exists
                    var description = ""
                    let readmePath = addonDir.appendingPathComponent("README.md")
                    if let readmeContent = try? String(contentsOf: readmePath, encoding: .utf8) {
                        // Get first non-empty, non-header line
                        let lines = readmeContent.components(separatedBy: .newlines)
                        for line in lines {
                            let trimmed = line.trimmingCharacters(in: .whitespaces)
                            if !trimmed.isEmpty && !trimmed.hasPrefix("#") {
                                description = String(trimmed.prefix(80))
                                break
                            }
                        }
                    }

                    addons.append(AddonInfo(name: addonName, category: categoryName, description: description))
                }

                if !addons.isEmpty {
                    addons.sort { $0.name < $1.name }
                    categories.append(AddonCategory(name: categoryName, addons: addons))
                }
            }

            categories.sort { $0.name < $1.name }
            self.addonCategories = categories

            log("Loaded \(categories.flatMap { $0.addons }.count) addons from \(categories.count) categories")

        } catch {
            log("Error loading addons: \(error.localizedDescription)")
        }
    }

    func toggleAddon(_ name: String) {
        if selectedAddons.contains(name) {
            selectedAddons.remove(name)
        } else {
            selectedAddons.insert(name)
        }
    }

    // MARK: - Example Loading

    func loadExamples() {
        let examplesPath = oflikePath.appendingPathComponent("examples")

        guard FileManager.default.fileExists(atPath: examplesPath.path) else {
            log("Warning: Examples directory not found at \(examplesPath.path)")
            return
        }

        var loadedExamples: [ExampleInfo] = []

        do {
            let entries = try FileManager.default.contentsOfDirectory(
                at: examplesPath,
                includingPropertiesForKeys: [.isDirectoryKey],
                options: [.skipsHiddenFiles]
            )

            for entry in entries {
                var isDir: ObjCBool = false
                guard FileManager.default.fileExists(atPath: entry.path, isDirectory: &isDir),
                      isDir.boolValue else { continue }

                let name = entry.lastPathComponent

                // Skip non-example directories
                if name.hasPrefix(".") || name == "CMakeLists.txt" { continue }

                var example = ExampleInfo(name: name, path: entry)

                // Check for Xcode project
                let xcodeprojPath = entry.appendingPathComponent("\(name).xcodeproj")
                example.hasXcodeProject = FileManager.default.fileExists(atPath: xcodeprojPath.path)

                // Read README for description
                let readmePath = entry.appendingPathComponent("README.md")
                if let content = try? String(contentsOf: readmePath, encoding: .utf8) {
                    let lines = content.components(separatedBy: .newlines)
                    for line in lines {
                        let trimmed = line.trimmingCharacters(in: .whitespaces)
                        if !trimmed.isEmpty && !trimmed.hasPrefix("#") {
                            example.description = String(trimmed.prefix(100))
                            break
                        }
                    }
                }

                // Collect source files
                let sourceExtensions = ["cpp", "c", "mm", "m", "h", "hpp", "swift"]
                let files = try FileManager.default.contentsOfDirectory(
                    at: entry,
                    includingPropertiesForKeys: nil,
                    options: [.skipsHiddenFiles]
                )

                for file in files {
                    let ext = file.pathExtension.lowercased()
                    if sourceExtensions.contains(ext) {
                        example.sourceFiles.append(file)
                    }
                }

                // Detect required addons from source code
                example.requiredAddons = detectRequiredAddons(in: example.sourceFiles)

                loadedExamples.append(example)
            }

            loadedExamples.sort { $0.name < $1.name }
            self.examples = loadedExamples

            log("Loaded \(loadedExamples.count) examples")

        } catch {
            log("Error loading examples: \(error.localizedDescription)")
        }
    }

    private func detectRequiredAddons(in files: [URL]) -> [String] {
        var addons: Set<String> = []

        for file in files {
            guard let content = try? String(contentsOf: file, encoding: .utf8) else { continue }

            // Check for addon includes
            if content.contains("ofxOsc") || content.contains("#include \"ofxOsc") {
                addons.insert("ofxOsc")
            }
            if content.contains("ofxGui") || content.contains("#include \"ofxGui") {
                addons.insert("ofxGui")
            }
            if content.contains("ofxXmlSettings") || content.contains("#include \"ofxXmlSettings") {
                addons.insert("ofxXmlSettings")
            }
            if content.contains("ofxSvg") || content.contains("#include \"ofxSvg") {
                addons.insert("ofxSvg")
            }
            if content.contains("ofxNetwork") || content.contains("ofxTcp") || content.contains("ofxUdp") {
                addons.insert("ofxNetwork")
            }
            if content.contains("ofxOpenCv") || content.contains("ofxCv") {
                addons.insert("ofxOpenCv")
            }
            if content.contains("ofxSharp") || content.contains("SharpGaussian") {
                addons.insert("ofxSharp")
            }
        }

        return Array(addons).sorted()
    }

    func toggleExample(_ name: String) {
        if selectedExamples.contains(name) {
            selectedExamples.remove(name)
        } else {
            selectedExamples.insert(name)
        }
    }

    func selectAllExamples() {
        selectedExamples = Set(examples.map { $0.name })
    }

    // MARK: - Path Selection

    func selectOutputPath() {
        let panel = NSOpenPanel()
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.canCreateDirectories = true
        panel.directoryURL = oflikePath
        panel.prompt = "Select Output Directory"

        if panel.runModal() == .OK, let url = panel.url {
            // Make path relative to oflike
            let relativePath = url.path.replacingOccurrences(of: oflikePath.path + "/", with: "")
            if relativePath != url.path {
                outputPath = relativePath
            } else {
                outputPath = url.path
            }
        }
    }

    func selectUpdatePath() {
        let panel = NSOpenPanel()
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.directoryURL = oflikePath.appendingPathComponent("apps")
        panel.prompt = "Select Project to Update"

        if panel.runModal() == .OK, let url = panel.url {
            updatePath = url.path
        }
    }

    func selectOflikePath() {
        let panel = NSOpenPanel()
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.directoryURL = FileManager.default.homeDirectoryForCurrentUser
        panel.prompt = "Select oflike-metal Directory"
        panel.message = "Select the root directory of oflike-metal (should contain src/oflike)"

        if panel.runModal() == .OK, let url = panel.url {
            // Verify it's a valid oflike path
            if FileManager.default.fileExists(atPath: url.appendingPathComponent("src/oflike").path) {
                oflikePathString = url.path
                loadAddons()  // Reload addons with new path
            } else {
                log("Error: Selected directory does not contain src/oflike")
            }
        }
    }

    // MARK: - Generation

    func generate() {
        guard canGenerate else { return }

        isGenerating = true
        lastResult = .none
        consoleOutput = ""

        Task {
            do {
                if updateMode {
                    try await updateProject()
                } else {
                    try await createProject()
                }
                lastResult = .success
            } catch {
                log("\nError: \(error.localizedDescription)")
                lastResult = .failure
            }
            isGenerating = false
        }
    }

    func generateExamples() {
        guard !selectedExamples.isEmpty else { return }

        isGenerating = true
        lastResult = .none
        consoleOutput = ""

        Task {
            do {
                try await generateExampleProjects()
                lastResult = .success
            } catch {
                log("\nError: \(error.localizedDescription)")
                lastResult = .failure
            }
            isGenerating = false
        }
    }

    private func generateExampleProjects() async throws {
        let selectedExampleInfos = examples.filter { selectedExamples.contains($0.name) }

        log("Generating Xcode projects for \(selectedExampleInfos.count) example(s)...\n")

        var successCount = 0
        var failCount = 0

        for example in selectedExampleInfos {
            log("[\(example.name)]")

            do {
                try await generateExampleProject(example)
                successCount += 1
                log("  ✓ Generated \(example.name).xcodeproj\n")
            } catch {
                failCount += 1
                log("  ✗ Failed: \(error.localizedDescription)\n")
            }
        }

        // Set lastProjectPath to examples directory
        lastProjectPath = oflikePath.appendingPathComponent("examples").path

        log("\n✓ Done! \(successCount) succeeded, \(failCount) failed.")
    }

    private func generateExampleProject(_ example: ExampleInfo) async throws {
        let projectPath = example.path
        let projectName = example.name

        // Create bin/data directory if needed
        let dataPath = projectPath.appendingPathComponent("bin/data")
        if !FileManager.default.fileExists(atPath: dataPath.path) {
            try FileManager.default.createDirectory(at: dataPath, withIntermediateDirectories: true)
        }

        // Collect required addons
        var addonConfigs: [AddonConfig] = []
        for addonName in example.requiredAddons {
            if let config = loadAddonConfig(addonName) {
                addonConfigs.append(config)
            }
        }

        // Generate Xcode project
        let generator = XcodeProjectGenerator(
            projectName: projectName,
            projectPath: projectPath,
            oflikePath: oflikePath
        )

        // Add example source files
        for file in example.sourceFiles {
            generator.addSourceFile(file, group: "src")
        }

        // Add oflike core sources
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/core"), group: "oflike/core")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/render"), group: "oflike/render")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/oflike"), group: "oflike/oflike")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/math"), group: "oflike/math")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/platform"), group: "oflike/platform")

        // Add third_party
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("third_party"), group: "third_party")

        // Add shaders
        let shadersPath = oflikePath.appendingPathComponent("shaders")
        if let files = try? FileManager.default.contentsOfDirectory(at: shadersPath, includingPropertiesForKeys: nil) {
            for file in files where file.pathExtension == "metal" {
                generator.addSourceFile(file, group: "shaders")
            }
        }

        // Add header search paths
        let relPath = relativePath(from: projectPath, to: oflikePath)
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/oflike")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/oflike/**")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/core")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/render")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/render/**")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/math")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/third_party")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/third_party/**")

        // Add addon sources and header paths
        for addon in addonConfigs {
            let addonRelPath = relativePath(from: projectPath, to: addon.path)
            generator.addHeaderSearchPath("$(PROJECT_DIR)/\(addonRelPath)")

            for file in addon.sourceFiles {
                generator.addSourceFile(file, group: "addons/\(addon.name)")
            }

            for framework in addon.frameworks {
                generator.addFramework(framework)
            }

            for flag in addon.ldflags {
                generator.addOtherLdFlag(flag)
            }
        }

        // Add data folder as resource (only if it exists)
        if FileManager.default.fileExists(atPath: dataPath.path) {
            generator.addResourceFolder(dataPath)
        }

        // Add required frameworks
        generator.addFramework("Metal")
        generator.addFramework("MetalKit")
        generator.addFramework("Cocoa")
        generator.addFramework("QuartzCore")
        generator.addFramework("CoreFoundation")
        generator.addFramework("IOKit")

        try generator.generate()
    }

    private func createProject() async throws {
        log("Creating project: \(projectName)")
        log("Output: \(fullOutputPath)\n")

        let projectURL = URL(fileURLWithPath: fullOutputPath)
        lastProjectPath = projectURL.path

        // Create directories
        log("Creating directories...")
        try FileManager.default.createDirectory(
            at: projectURL.appendingPathComponent("src"),
            withIntermediateDirectories: true
        )
        try FileManager.default.createDirectory(
            at: projectURL.appendingPathComponent("bin/data"),
            withIntermediateDirectories: true
        )
        log("  ✓ Created project structure")

        // Copy templates
        log("\nCopying template files...")
        let templatePath = oflikePath.appendingPathComponent("templates/default")

        let srcFiles = try FileManager.default.contentsOfDirectory(
            at: templatePath.appendingPathComponent("src"),
            includingPropertiesForKeys: nil
        )

        for file in srcFiles {
            let destPath = projectURL.appendingPathComponent("src").appendingPathComponent(file.lastPathComponent)
            try? FileManager.default.removeItem(at: destPath)
            try FileManager.default.copyItem(at: file, to: destPath)
            log("  ✓ \(file.lastPathComponent)")
        }

        // Copy .gitignore
        let gitignoreSrc = templatePath.appendingPathComponent(".gitignore")
        let gitignoreDest = projectURL.appendingPathComponent(".gitignore")
        if FileManager.default.fileExists(atPath: gitignoreSrc.path) {
            try? FileManager.default.removeItem(at: gitignoreDest)
            try FileManager.default.copyItem(at: gitignoreSrc, to: gitignoreDest)
            log("  ✓ .gitignore")
        }

        // Create addons.make
        if !selectedAddons.isEmpty {
            log("\nCreating addons.make...")
            let addonsContent = selectedAddons.sorted().joined(separator: "\n")
            try addonsContent.write(
                to: projectURL.appendingPathComponent("addons.make"),
                atomically: true,
                encoding: .utf8
            )
            for addon in selectedAddons.sorted() {
                log("  ✓ \(addon)")
            }
        }

        // Collect addon info
        log("\nCollecting addon sources...")
        var addonConfigs: [AddonConfig] = []
        for addonName in selectedAddons {
            if let config = loadAddonConfig(addonName) {
                addonConfigs.append(config)
                log("  \(addonName): \(config.sourceFiles.count) files")
            }
        }

        // Generate Xcode project
        log("\nGenerating Xcode project...")
        try generateXcodeProject(at: projectURL, addons: addonConfigs)
        log("  ✓ \(projectName).xcodeproj")

        log("\n✓ Done! Open \(projectName).xcodeproj in Xcode.")
    }

    private func updateProject() async throws {
        let projectURL = URL(fileURLWithPath: updatePath)
        projectName = projectURL.lastPathComponent
        lastProjectPath = updatePath

        log("Updating project: \(projectName)")
        log("Path: \(updatePath)\n")

        // Read addons.make
        let addonsMakePath = projectURL.appendingPathComponent("addons.make")
        if FileManager.default.fileExists(atPath: addonsMakePath.path) {
            let content = try String(contentsOf: addonsMakePath, encoding: .utf8)
            let addons = content.components(separatedBy: .newlines)
                .map { $0.trimmingCharacters(in: .whitespaces) }
                .filter { !$0.isEmpty && !$0.hasPrefix("#") }

            selectedAddons = Set(addons)
            log("Read addons.make: \(addons.joined(separator: ", "))")
        }

        // Collect addon info
        log("\nCollecting addon sources...")
        var addonConfigs: [AddonConfig] = []
        for addonName in selectedAddons {
            if let config = loadAddonConfig(addonName) {
                addonConfigs.append(config)
                log("  \(addonName): \(config.sourceFiles.count) files")
            }
        }

        // Regenerate Xcode project
        log("\nRegenerating Xcode project...")
        try generateXcodeProject(at: projectURL, addons: addonConfigs)
        log("  ✓ \(projectName).xcodeproj")

        log("\n✓ Done! Project updated.")
    }

    // MARK: - Addon Config

    struct AddonConfig {
        let name: String
        let path: URL
        var sourceFiles: [URL] = []
        var frameworks: [String] = []
        var includes: [String] = []
        var ldflags: [String] = []
    }

    private func loadAddonConfig(_ name: String) -> AddonConfig? {
        let addonsPath = oflikePath.appendingPathComponent("src/addons")

        // Search in category directories
        guard let categories = try? FileManager.default.contentsOfDirectory(
            at: addonsPath,
            includingPropertiesForKeys: nil,
            options: [.skipsHiddenFiles]
        ) else { return nil }

        for category in categories {
            let addonPath = category.appendingPathComponent(name)
            if FileManager.default.fileExists(atPath: addonPath.path) {
                return loadAddonConfigFromPath(addonPath, name: name)
            }
        }

        return nil
    }

    private func loadAddonConfigFromPath(_ path: URL, name: String) -> AddonConfig {
        var config = AddonConfig(name: name, path: path)

        // Parse addon_config.mk if exists
        let configPath = path.appendingPathComponent("addon_config.mk")
        if let content = try? String(contentsOf: configPath, encoding: .utf8) {
            parseAddonConfig(content, into: &config)
        }

        // Collect source files
        let extensions = ["h", "hpp", "cpp", "c", "mm", "m", "swift"]

        if let enumerator = FileManager.default.enumerator(
            at: path,
            includingPropertiesForKeys: [.isRegularFileKey],
            options: [.skipsHiddenFiles]
        ) {
            while let fileURL = enumerator.nextObject() as? URL {
                let ext = fileURL.pathExtension.lowercased()
                if extensions.contains(ext) {
                    config.sourceFiles.append(fileURL)
                }
            }
        }

        return config
    }

    private func parseAddonConfig(_ content: String, into config: inout AddonConfig) {
        var currentSection = ""

        for line in content.components(separatedBy: .newlines) {
            let trimmed = line.trimmingCharacters(in: .whitespaces)
            if trimmed.isEmpty || trimmed.hasPrefix("#") { continue }

            if trimmed.hasSuffix(":") {
                currentSection = String(trimmed.dropLast())
                continue
            }

            guard let eqRange = trimmed.range(of: "=") else { continue }

            var key = String(trimmed[..<eqRange.lowerBound]).trimmingCharacters(in: .whitespaces)
            let value = String(trimmed[eqRange.upperBound...]).trimmingCharacters(in: .whitespaces)

            if key.hasSuffix("+") {
                key = String(key.dropLast()).trimmingCharacters(in: .whitespaces)
            }

            if currentSection == "common" || currentSection == "osx" {
                switch key {
                case "ADDON_INCLUDES":
                    config.includes.append(contentsOf: value.components(separatedBy: " "))
                case "ADDON_FRAMEWORKS":
                    config.frameworks.append(contentsOf: value.components(separatedBy: " "))
                case "ADDON_LDFLAGS":
                    config.ldflags.append(value)
                default:
                    break
                }
            }
        }
    }

    // MARK: - Xcode Project Generation

    private func generateXcodeProject(at projectURL: URL, addons: [AddonConfig]) throws {
        let generator = XcodeProjectGenerator(
            projectName: projectName,
            projectPath: projectURL,
            oflikePath: oflikePath
        )

        // Add project source files
        let srcPath = projectURL.appendingPathComponent("src")
        if let files = try? FileManager.default.contentsOfDirectory(at: srcPath, includingPropertiesForKeys: nil) {
            for file in files {
                generator.addSourceFile(file, group: "src")
            }
        }

        // Add oflike core sources
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/core"), group: "oflike/core")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/render"), group: "oflike/render")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/oflike"), group: "oflike/oflike")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/math"), group: "oflike/math")
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("src/platform"), group: "oflike/platform")

        // Add third_party
        addSourcesRecursively(to: generator, from: oflikePath.appendingPathComponent("third_party"), group: "third_party")

        // Add shaders
        let shadersPath = oflikePath.appendingPathComponent("shaders")
        if let files = try? FileManager.default.contentsOfDirectory(at: shadersPath, includingPropertiesForKeys: nil) {
            for file in files where file.pathExtension == "metal" {
                generator.addSourceFile(file, group: "shaders")
            }
        }

        // Add header search paths
        let relPath = relativePath(from: projectURL, to: oflikePath)
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/oflike")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/oflike/**")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/core")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/render")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/render/**")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/src/math")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/third_party")
        generator.addHeaderSearchPath("$(PROJECT_DIR)/\(relPath)/third_party/**")

        // Add addon sources
        for addon in addons {
            let addonRelPath = relativePath(from: projectURL, to: addon.path)
            generator.addHeaderSearchPath("$(PROJECT_DIR)/\(addonRelPath)")

            for file in addon.sourceFiles {
                generator.addSourceFile(file, group: "addons/\(addon.name)")
            }

            for framework in addon.frameworks {
                generator.addFramework(framework)
            }

            for flag in addon.ldflags {
                generator.addOtherLdFlag(flag)
            }
        }

        // Add resources (only if bin/data exists)
        let resourceDataPath = projectURL.appendingPathComponent("bin/data")
        if FileManager.default.fileExists(atPath: resourceDataPath.path) {
            generator.addResourceFolder(resourceDataPath)
        }

        // Add required frameworks
        generator.addFramework("Metal")
        generator.addFramework("MetalKit")
        generator.addFramework("Cocoa")
        generator.addFramework("QuartzCore")
        generator.addFramework("CoreFoundation")
        generator.addFramework("IOKit")

        try generator.generate()
    }

    private func addSourcesRecursively(to generator: XcodeProjectGenerator, from path: URL, group: String) {
        let extensions = ["h", "hpp", "cpp", "c", "mm", "m", "swift"]

        guard let enumerator = FileManager.default.enumerator(
            at: path,
            includingPropertiesForKeys: [.isRegularFileKey],
            options: [.skipsHiddenFiles]
        ) else { return }

        while let fileURL = enumerator.nextObject() as? URL {
            let ext = fileURL.pathExtension.lowercased()
            if extensions.contains(ext) {
                generator.addSourceFile(fileURL, group: group)
            }
        }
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

    // MARK: - Actions

    func openInFinder() {
        NSWorkspace.shared.selectFile(nil, inFileViewerRootedAtPath: lastProjectPath)
    }

    func openInXcode() {
        let xcodeprojPath = URL(fileURLWithPath: lastProjectPath)
            .appendingPathComponent("\(projectName).xcodeproj")
        NSWorkspace.shared.open(xcodeprojPath)
    }

    // MARK: - Logging

    private func log(_ message: String) {
        consoleOutput += message + "\n"
    }
}
