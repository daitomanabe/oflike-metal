import SwiftUI

enum AppTab: String, CaseIterable {
    case newProject = "New Project"
    case examples = "Examples"
}

struct ContentView: View {
    @StateObject private var generator = ProjectGeneratorModel()
    @State private var selectedTab: AppTab = .newProject

    var body: some View {
        VStack(spacing: 0) {
            // Header with tabs
            HeaderView(selectedTab: $selectedTab)

            Divider()

            // Main content based on tab
            switch selectedTab {
            case .newProject:
                NewProjectView(generator: generator)

            case .examples:
                ExamplesView(generator: generator)
            }

            Divider()

            // Console output
            ConsoleView(output: generator.consoleOutput)
                .frame(height: 150)

            Divider()

            // Bottom bar - Actions
            ActionBar(generator: generator, selectedTab: selectedTab)
        }
        .frame(minWidth: 750, minHeight: 650)
        .background(Color(NSColor.windowBackgroundColor))
        .onAppear {
            generator.loadAddons()
            generator.loadExamples()
        }
    }
}

// MARK: - New Project View

struct NewProjectView: View {
    @ObservedObject var generator: ProjectGeneratorModel

    var body: some View {
        HStack(spacing: 0) {
            // Left panel - Settings
            SettingsPanel(generator: generator)
                .frame(width: 320)

            Divider()

            // Right panel - Addons
            AddonsPanel(generator: generator)
                .frame(minWidth: 280)
        }
    }
}

// MARK: - Examples View

struct ExamplesView: View {
    @ObservedObject var generator: ProjectGeneratorModel
    @State private var searchText = ""

    var filteredExamples: [ExampleInfo] {
        if searchText.isEmpty {
            return generator.examples
        }
        return generator.examples.filter {
            $0.name.localizedCaseInsensitiveContains(searchText) ||
            $0.description.localizedCaseInsensitiveContains(searchText)
        }
    }

    var body: some View {
        VStack(spacing: 0) {
            // Search and output path
            HStack {
                // Search
                HStack {
                    Image(systemName: "magnifyingglass")
                        .foregroundColor(.secondary)
                    TextField("Search examples...", text: $searchText)
                        .textFieldStyle(.plain)
                    if !searchText.isEmpty {
                        Button(action: { searchText = "" }) {
                            Image(systemName: "xmark.circle.fill")
                                .foregroundColor(.secondary)
                        }
                        .buttonStyle(.plain)
                    }
                }
                .padding(8)
                .background(Color(NSColor.textBackgroundColor))
                .cornerRadius(8)

                Spacer()

                // Output path for examples
                VStack(alignment: .trailing, spacing: 4) {
                    Text("Output: examples/ (in-place)")
                        .font(.caption)
                        .foregroundColor(.secondary)
                }
            }
            .padding()

            Divider()

            // Examples list
            ScrollView {
                LazyVStack(spacing: 8) {
                    ForEach(filteredExamples) { example in
                        ExampleRow(
                            example: example,
                            isSelected: generator.selectedExamples.contains(example.name),
                            onToggle: { generator.toggleExample(example.name) }
                        )
                    }
                }
                .padding()
            }

            Divider()

            // Selection info
            HStack {
                Text("\(generator.selectedExamples.count) example(s) selected")
                    .font(.caption)
                    .foregroundColor(.secondary)

                Spacer()

                Button("Select All") {
                    generator.selectAllExamples()
                }
                .font(.caption)
                .buttonStyle(.plain)
                .foregroundColor(.accentColor)

                Text("|")
                    .foregroundColor(.secondary)

                Button("Clear All") {
                    generator.selectedExamples.removeAll()
                }
                .font(.caption)
                .buttonStyle(.plain)
                .foregroundColor(.accentColor)
            }
            .padding(.horizontal)
            .padding(.vertical, 8)
        }
    }
}

struct ExampleRow: View {
    let example: ExampleInfo
    let isSelected: Bool
    let onToggle: () -> Void

    var body: some View {
        Button(action: onToggle) {
            HStack(alignment: .top, spacing: 12) {
                Image(systemName: isSelected ? "checkmark.circle.fill" : "circle")
                    .foregroundColor(isSelected ? .accentColor : .secondary)
                    .font(.system(size: 20))

                VStack(alignment: .leading, spacing: 4) {
                    Text(example.name)
                        .font(.system(.body, design: .monospaced))
                        .fontWeight(.medium)
                        .foregroundColor(.primary)

                    if !example.description.isEmpty {
                        Text(example.description)
                            .font(.caption)
                            .foregroundColor(.secondary)
                            .lineLimit(2)
                    }

                    HStack(spacing: 8) {
                        if example.hasXcodeProject {
                            Label("Xcode", systemImage: "checkmark")
                                .font(.caption2)
                                .foregroundColor(.green)
                        }

                        Text("\(example.sourceFiles.count) file(s)")
                            .font(.caption2)
                            .foregroundColor(.secondary)

                        if !example.requiredAddons.isEmpty {
                            Text("Addons: \(example.requiredAddons.joined(separator: ", "))")
                                .font(.caption2)
                                .foregroundColor(.orange)
                        }
                    }
                }

                Spacer()
            }
            .padding(12)
            .background(isSelected ? Color.accentColor.opacity(0.1) : Color(NSColor.controlBackgroundColor))
            .cornerRadius(8)
        }
        .buttonStyle(.plain)
    }
}

// MARK: - Header View

struct HeaderView: View {
    @Binding var selectedTab: AppTab

    var body: some View {
        HStack {
            Image(systemName: "cube.fill")
                .font(.system(size: 24))
                .foregroundColor(.accentColor)

            VStack(alignment: .leading, spacing: 2) {
                Text("oflike-metal")
                    .font(.headline)
                Text("Project Generator")
                    .font(.subheadline)
                    .foregroundColor(.secondary)
            }

            Spacer()

            // Tab buttons
            HStack(spacing: 4) {
                ForEach(AppTab.allCases, id: \.self) { tab in
                    Button(action: { selectedTab = tab }) {
                        HStack(spacing: 6) {
                            Image(systemName: tab == .newProject ? "plus.square" : "folder")
                            Text(tab.rawValue)
                        }
                        .padding(.horizontal, 12)
                        .padding(.vertical, 6)
                        .background(selectedTab == tab ? Color.accentColor : Color.clear)
                        .foregroundColor(selectedTab == tab ? .white : .primary)
                        .cornerRadius(6)
                    }
                    .buttonStyle(.plain)
                }
            }
            .padding(4)
            .background(Color.secondary.opacity(0.1))
            .cornerRadius(8)

            Spacer()

            Text("v1.0.0")
                .font(.caption)
                .foregroundColor(.secondary)
                .padding(.horizontal, 8)
                .padding(.vertical, 4)
                .background(Color.secondary.opacity(0.1))
                .cornerRadius(4)
        }
        .padding()
        .background(Color(NSColor.controlBackgroundColor))
    }
}

// MARK: - Settings Panel

struct SettingsPanel: View {
    @ObservedObject var generator: ProjectGeneratorModel

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 20) {
                // Project Name
                VStack(alignment: .leading, spacing: 8) {
                    Label("Project Name", systemImage: "doc.text")
                        .font(.headline)

                    CustomTextField(text: $generator.projectName, placeholder: "MyProject")
                        .frame(height: 24)
                }

                // Output Path
                VStack(alignment: .leading, spacing: 8) {
                    Label("Output Path", systemImage: "folder")
                        .font(.headline)

                    HStack {
                        CustomTextField(text: $generator.outputPath, placeholder: "apps/myApps")
                            .frame(height: 24)

                        Button(action: { generator.selectOutputPath() }) {
                            Image(systemName: "folder.badge.plus")
                        }
                        .buttonStyle(.bordered)
                    }

                    if !generator.fullOutputPath.isEmpty {
                        Text(generator.fullOutputPath)
                            .font(.caption)
                            .foregroundColor(.secondary)
                            .lineLimit(2)
                    }
                }

                // Platform
                VStack(alignment: .leading, spacing: 8) {
                    Label("Platform", systemImage: "desktopcomputer")
                        .font(.headline)

                    Picker("", selection: $generator.platform) {
                        Text("macOS").tag("osx")
                        Text("iOS").tag("ios")
                    }
                    .pickerStyle(.segmented)
                }

                Divider()

                // Update Mode
                VStack(alignment: .leading, spacing: 8) {
                    Label("Update Existing Project", systemImage: "arrow.clockwise")
                        .font(.headline)

                    Toggle("Update mode", isOn: $generator.updateMode)
                        .toggleStyle(.switch)

                    if generator.updateMode {
                        HStack {
                            CustomPathTextField(text: $generator.updatePath, placeholder: "Path to existing project")
                                .frame(height: 24)

                            Button(action: { generator.selectUpdatePath() }) {
                                Image(systemName: "folder")
                            }
                            .buttonStyle(.bordered)
                        }
                    }
                }

                Divider()

                // oflike-metal Path
                VStack(alignment: .leading, spacing: 8) {
                    Label("oflike-metal Path", systemImage: "gearshape")
                        .font(.headline)

                    HStack {
                        CustomPathTextField(text: $generator.oflikePathString, placeholder: "Path to oflike-metal")
                            .frame(height: 24)

                        Button(action: { generator.selectOflikePath() }) {
                            Image(systemName: "folder")
                        }
                        .buttonStyle(.bordered)
                    }

                    if generator.oflikePathString.isEmpty {
                        Text("Auto-detected (click folder to set manually)")
                            .font(.caption)
                            .foregroundColor(.secondary)
                    }
                }
            }
            .padding()
        }
        .background(Color(NSColor.controlBackgroundColor).opacity(0.5))
    }
}

// MARK: - Addons Panel

struct AddonsPanel: View {
    @ObservedObject var generator: ProjectGeneratorModel
    @State private var searchText = ""

    var filteredAddons: [AddonCategory] {
        if searchText.isEmpty {
            return generator.addonCategories
        }
        return generator.addonCategories.compactMap { category in
            let filtered = category.addons.filter {
                $0.name.localizedCaseInsensitiveContains(searchText)
            }
            return filtered.isEmpty ? nil : AddonCategory(name: category.name, addons: filtered)
        }
    }

    var body: some View {
        VStack(spacing: 0) {
            // Search
            HStack {
                Image(systemName: "magnifyingglass")
                    .foregroundColor(.secondary)
                TextField("Search addons...", text: $searchText)
                    .textFieldStyle(.plain)
                if !searchText.isEmpty {
                    Button(action: { searchText = "" }) {
                        Image(systemName: "xmark.circle.fill")
                            .foregroundColor(.secondary)
                    }
                    .buttonStyle(.plain)
                }
            }
            .padding(8)
            .background(Color(NSColor.textBackgroundColor))
            .cornerRadius(8)
            .padding()

            Divider()

            // Addon list
            ScrollView {
                LazyVStack(alignment: .leading, spacing: 16, pinnedViews: .sectionHeaders) {
                    ForEach(filteredAddons) { category in
                        Section {
                            ForEach(category.addons) { addon in
                                AddonRow(addon: addon, isSelected: generator.selectedAddons.contains(addon.name)) {
                                    generator.toggleAddon(addon.name)
                                }
                            }
                        } header: {
                            Text(category.name)
                                .font(.caption)
                                .fontWeight(.semibold)
                                .foregroundColor(.secondary)
                                .textCase(.uppercase)
                                .padding(.horizontal)
                                .padding(.vertical, 4)
                                .frame(maxWidth: .infinity, alignment: .leading)
                                .background(Color(NSColor.controlBackgroundColor))
                        }
                    }
                }
                .padding(.horizontal)
                .padding(.bottom)
            }

            Divider()

            // Selected count
            HStack {
                Text("\(generator.selectedAddons.count) addon(s) selected")
                    .font(.caption)
                    .foregroundColor(.secondary)

                Spacer()

                if !generator.selectedAddons.isEmpty {
                    Button("Clear All") {
                        generator.selectedAddons.removeAll()
                    }
                    .font(.caption)
                    .buttonStyle(.plain)
                    .foregroundColor(.accentColor)
                }
            }
            .padding(.horizontal)
            .padding(.vertical, 8)
        }
        .background(Color(NSColor.controlBackgroundColor).opacity(0.3))
    }
}

struct AddonRow: View {
    let addon: AddonInfo
    let isSelected: Bool
    let onToggle: () -> Void

    var body: some View {
        Button(action: onToggle) {
            HStack {
                Image(systemName: isSelected ? "checkmark.circle.fill" : "circle")
                    .foregroundColor(isSelected ? .accentColor : .secondary)
                    .font(.system(size: 18))

                VStack(alignment: .leading, spacing: 2) {
                    Text(addon.name)
                        .font(.system(.body, design: .monospaced))
                        .foregroundColor(.primary)

                    if !addon.description.isEmpty {
                        Text(addon.description)
                            .font(.caption)
                            .foregroundColor(.secondary)
                    }
                }

                Spacer()

                if addon.isNative {
                    Text("Native")
                        .font(.caption2)
                        .padding(.horizontal, 6)
                        .padding(.vertical, 2)
                        .background(Color.orange.opacity(0.2))
                        .foregroundColor(.orange)
                        .cornerRadius(4)
                }
            }
            .padding(.vertical, 6)
            .padding(.horizontal, 8)
            .background(isSelected ? Color.accentColor.opacity(0.1) : Color.clear)
            .cornerRadius(6)
        }
        .buttonStyle(.plain)
    }
}

// MARK: - Console View

struct ConsoleView: View {
    let output: String
    @State private var autoScroll = true

    var body: some View {
        VStack(spacing: 0) {
            HStack {
                Label("Console", systemImage: "terminal")
                    .font(.caption)
                    .foregroundColor(.secondary)

                Spacer()

                Toggle("Auto-scroll", isOn: $autoScroll)
                    .toggleStyle(.checkbox)
                    .font(.caption)
            }
            .padding(.horizontal)
            .padding(.vertical, 6)
            .background(Color(NSColor.controlBackgroundColor))

            ScrollViewReader { proxy in
                ScrollView {
                    Text(output.isEmpty ? "Ready to generate project..." : output)
                        .font(.system(.caption, design: .monospaced))
                        .foregroundColor(output.isEmpty ? .secondary : .primary)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding()
                        .id("console-bottom")
                }
                .background(Color(NSColor.textBackgroundColor))
                .onChange(of: output) { _ in
                    if autoScroll {
                        withAnimation {
                            proxy.scrollTo("console-bottom", anchor: .bottom)
                        }
                    }
                }
            }
        }
    }
}

// MARK: - Action Bar

struct ActionBar: View {
    @ObservedObject var generator: ProjectGeneratorModel
    var selectedTab: AppTab

    var body: some View {
        HStack {
            // Status
            if generator.isGenerating {
                ProgressView()
                    .scaleEffect(0.7)
                Text("Generating...")
                    .font(.caption)
                    .foregroundColor(.secondary)
            } else if generator.lastResult == .success {
                Image(systemName: "checkmark.circle.fill")
                    .foregroundColor(.green)
                Text("Project(s) created successfully!")
                    .font(.caption)
                    .foregroundColor(.green)
            } else if generator.lastResult == .failure {
                Image(systemName: "xmark.circle.fill")
                    .foregroundColor(.red)
                Text("Generation failed")
                    .font(.caption)
                    .foregroundColor(.red)
            }

            Spacer()

            // Open in Finder button
            if generator.lastResult == .success && !generator.lastProjectPath.isEmpty {
                Button(action: { generator.openInFinder() }) {
                    Label("Show in Finder", systemImage: "folder")
                }
                .buttonStyle(.bordered)

                Button(action: { generator.openInXcode() }) {
                    Label("Open in Xcode", systemImage: "hammer")
                }
                .buttonStyle(.bordered)
            }

            // Generate button - different for each tab
            if selectedTab == .newProject {
                Button(action: { generator.generate() }) {
                    Label(generator.updateMode ? "Update Project" : "Generate Project",
                          systemImage: generator.updateMode ? "arrow.clockwise" : "plus.circle.fill")
                }
                .buttonStyle(.borderedProminent)
                .disabled(!generator.canGenerate || generator.isGenerating)
                .keyboardShortcut(.return, modifiers: .command)
            } else {
                Button(action: { generator.generateExamples() }) {
                    Label("Generate Xcode Projects", systemImage: "hammer.fill")
                }
                .buttonStyle(.borderedProminent)
                .disabled(generator.selectedExamples.isEmpty || generator.isGenerating)
                .keyboardShortcut(.return, modifiers: .command)
            }
        }
        .padding()
        .background(Color(NSColor.controlBackgroundColor))
    }
}

#Preview {
    ContentView()
}
