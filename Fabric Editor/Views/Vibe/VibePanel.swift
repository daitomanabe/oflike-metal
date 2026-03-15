//
//  VibePanel.swift
//  Fabric Editor
//
//  Created for Vibe VJ Extension
//

import SwiftUI

struct VibePanel: View {
    @ObservedObject var controller: VibeController
    
    @State private var inputText: String = ""
    @State private var isExpanded: Bool = true
    
    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            
            // Header
            HStack {
                Circle()
                    .fill(controller.isProcessing ? Color.yellow : Color.green)
                    .frame(width: 8, height: 8)
                
                Text("Vibe VJ")
                    .font(.headline)
                    .foregroundColor(.white)
                
                Spacer()
                
                Button(action: {
                    withAnimation {
                        isExpanded.toggle()
                    }
                }) {
                    Image(systemName: isExpanded ? "chevron.down" : "chevron.up")
                        .foregroundColor(.white)
                }
            }
            .padding(10)
            .background(Color.black.opacity(0.8))
            
            if isExpanded {
                
                // Log View
                ScrollView {
                    VStack(alignment: .leading, spacing: 4) {
                        ForEach(controller.logs) { log in
                            Text(log.message)
                                .font(.caption2)
                                .foregroundColor(log.isUser ? .blue : .gray)
                                .padding(.horizontal, 4)
                        }
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .padding(5)
                }
                .frame(height: 150)
                .background(Color.black.opacity(0.6))
                
                Divider()
                
                // Input Area
                HStack {
                    TextField("Enter command...", text: $inputText)
                        .textFieldStyle(PlainTextFieldStyle())
                        .foregroundColor(.white)
                        .padding(8)
                        .background(Color.white.opacity(0.1))
                        .cornerRadius(4)
                        .onSubmit {
                            submitCommand()
                        }
                        .disabled(controller.isProcessing)
                    
                    Button(action: {
                        submitCommand()
                    }) {
                        Image(systemName: "paperplane.fill")
                            .foregroundColor(controller.isProcessing ? .gray : .blue)
                    }
                    .disabled(controller.isProcessing || inputText.isEmpty)
                }
                .padding(10)
                .background(Color.black.opacity(0.8))
            }
        }
        .frame(width: 300)
        .cornerRadius(8)
        .overlay(
            RoundedRectangle(cornerRadius: 8)
                .stroke(Color.white.opacity(0.2), lineWidth: 1)
        )
        .shadow(radius: 10)
    }
    
    private func submitCommand() {
        guard !inputText.isEmpty else { return }
        controller.processCommand(inputText)
        inputText = ""
    }
}
