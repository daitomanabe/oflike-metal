// swift-tools-version: 5.9
import PackageDescription

let package = Package(
    name: "ProjectGeneratorApp",
    platforms: [
        .macOS(.v13)
    ],
    targets: [
        .executableTarget(
            name: "ProjectGeneratorApp",
            path: "Sources"
        )
    ]
)
