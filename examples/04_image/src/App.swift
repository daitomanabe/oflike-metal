import SwiftUI

@main
struct ImageExampleApp: App {
    var body: some Scene {
        WindowGroup {
            MetalView()
                .frame(minWidth: 800, minHeight: 700)
        }
        .windowStyle(.titleBar)
    }
}
