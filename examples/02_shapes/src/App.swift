import SwiftUI

@main
struct ShapesExampleApp: App {
    var body: some Scene {
        WindowGroup {
            MetalView()
                .frame(minWidth: 1000, minHeight: 600)
        }
        .windowStyle(.titleBar)
    }
}
