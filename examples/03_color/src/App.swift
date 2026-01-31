import SwiftUI

@main
struct ColorExampleApp: App {
    var body: some Scene {
        WindowGroup {
            MetalView()
                .frame(minWidth: 1000, minHeight: 700)
        }
        .windowStyle(.titleBar)
    }
}
