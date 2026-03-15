//
//  VibeController.swift
//  Fabric Editor
//
//  Created for Vibe VJ Extension
//

import Foundation
import Combine
import Fabric
import Satin

// MARK: - Models

struct VibeLog: Identifiable {
    let id = UUID()
    let message: String
    let isUser: Bool
    let date = Date()
}

// The Action format the AI must generate
struct VibeAction: Codable {
    let targetNodeName: String // The Class Name or "Vibe Audio"
    let parameterName: String   // The label of the parameter
    let value: Float?           // Optional static value
    let modulationSource: String? // "NodeName.PortName" e.g. "Vibe Audio.Low"
}

// OpenAI API Models
struct OpenAIRequest: Codable {
    let model: String
    let messages: [OpenAIMessage]
    let response_format: OpenAIResponseFormat?
}

struct OpenAIResponseFormat: Codable {
    let type: String
}

struct OpenAIMessage: Codable {
    let role: String
    let content: String
}

struct OpenAIResponse: Codable {
    let choices: [OpenAIChoice]
}

struct OpenAIChoice: Codable {
    let message: OpenAIMessage
}

struct VibeAIResponseSchema: Codable {
    let actions: [VibeAction]
    let reasoning: String
}


// MARK: - Controller

class VibeController: ObservableObject {
    
    @Published var logs: [VibeLog] = []
    @Published var isProcessing: Bool = false
    
    var document: FabricDocument?
    private var cancellables = Set<AnyCancellable>()
    
    // MARK: - Configuration
    // In a real app, use Keychain or a local config file (ignored in git)
    // For this MVP, we look for an Environment Variable or a Hardcoded placeholder
    private var apiKey: String {
        // 1. Check Environment (ProcessInfo)
        if let envKey = ProcessInfo.processInfo.environment["OPENAI_API_KEY"], !envKey.isEmpty {
            return envKey
        }
        
        // 2. Check .zshprofile
        let home = FileManager.default.homeDirectoryForCurrentUser
        let profileURL = home.appendingPathComponent(".zshprofile")
        
        if let content = try? String(contentsOf: profileURL, encoding: .utf8) {
            // Regex to find: export OPENAI_API_KEY="sk-..." or export OPENAI_API_KEY=sk-...
            let pattern = "export\\s+OPENAI_API_KEY\\s*=\\s*[\"']?([^\"'\\s]+)[\"']?"
            if let regex = try? NSRegularExpression(pattern: pattern, options: []) {
                let nsString = content as NSString
                let results = regex.matches(in: content, options: [], range: NSRange(location: 0, length: nsString.length))
                if let match = results.first, match.numberOfRanges >= 2 {
                    return nsString.substring(with: match.range(at: 1))
                }
            }
        }
        
        return ""
    }
    
    private let systemPrompt = """
    You are Vibe AI, an invisible operator for a visual node graph system called 'Fabric'.
    You receive the current state of the Node Graph (List of Nodes and their Parameters).
    You receive a User Request (Natural Language).
    
    Your goal is to manipulate the graph to achieve the user's visual/audio goal.
    
    You can generate a list of 'Actions'. Each action can:
    1. Set a Parameter Value (e.g. modify size, color, speed).
    2. Connect a 'Modulation Source' to a Parameter (e.g. make it react to Audio).
    
    The 'Vibe Audio' node is special. It provides:
    - 'Level': Overall Volume
    - 'Low': Bass/Kick
    - 'High': Treble/Noise
    
    Output Format: JSON containing an array of 'actions' and a 'reasoning' string.
    
    Example Action:
    { "targetNodeName": "Box", "parameterName": "Width", "value": 2.0, "modulationSource": null }
    { "targetNodeName": "Box", "parameterName": "Height", "value": null, "modulationSource": "Vibe Audio.Low" }
    """

    // MARK: - API Logic
    
    func processCommand(_ text: String) {
        addLog(text, isUser: true)
        
        guard let doc = document else {
            addLog("Error: No Active Document", isUser: false)
            return
        }
        
        if apiKey.isEmpty {
            addLog("Error: API Key Not Found. Checked Environment & .zshprofile", isUser: false)
            return
        }
        
        isProcessing = true
        
        // 1. Gather Context
        let context = gatherContext(from: doc.graph)
        print("Vibe Context sent to AI (\(context.count) chars)")
        
        // 2. Build Request
        let userMessage = "Context: \(context)\n\nRequest: \(text)"
        
        let requestPayload = OpenAIRequest(
            model: "gpt-4o",
            messages: [
                OpenAIMessage(role: "system", content: systemPrompt),
                OpenAIMessage(role: "user", content: userMessage)
            ],
            response_format: OpenAIResponseFormat(type: "json_object") // Force JSON
        )
        
        sendRequest(payload: requestPayload)
    }
    
    private func sendRequest(payload: OpenAIRequest) {
        guard let url = URL(string: "https://api.openai.com/v1/chat/completions") else { return }
        
        var request = URLRequest(url: url)
        request.httpMethod = "POST"
        request.addValue("Bearer \(apiKey)", forHTTPHeaderField: "Authorization")
        request.addValue("application/json", forHTTPHeaderField: "Content-Type")
        
        do {
            request.httpBody = try JSONEncoder().encode(payload)
        } catch {
            addLog("Error encoding request: \(error)", isUser: false)
            isProcessing = false
            return
        }
        
        URLSession.shared.dataTaskPublisher(for: request)
            .map { $0.data }
            .decode(type: OpenAIResponse.self, decoder: JSONDecoder())
            .receive(on: DispatchQueue.main)
            .sink(receiveCompletion: { completion in
                if case .failure(let error) = completion {
                    self.addLog("API Error: \(error.localizedDescription)", isUser: false)
                    self.isProcessing = false
                }
            }, receiveValue: { response in
                self.handleResponse(response)
            })
            .store(in: &cancellables)
    }
    
    private func handleResponse(_ response: OpenAIResponse) {
        guard let content = response.choices.first?.message.content else {
            addLog("Error: Empty response", isUser: false)
            isProcessing = false
            return
        }
        
        // Parse the inner JSON content (VibeAIResponseSchema)
        if let data = content.data(using: .utf8) {
            do {
                let schema = try JSONDecoder().decode(VibeAIResponseSchema.self, from: data)
                self.addLog("AI: \(schema.reasoning)", isUser: false)
                
                // Apply Actions
                self.applyActions(schema.actions, to: self.document?.graph)
                
            } catch {
                addLog("Error parsing AI JSON: \(error)", isUser: false)
                print("Raw Content:", content)
            }
        }
        self.isProcessing = false
    }
    
    // MARK: - Graph Manipulation
    
    private func gatherContext(from graph: Graph) -> String {
        return graph.nodes.map { node in
            // List parameters with current values to give AI state awareness
            let params = node.parameterGroup.params.map { param in
                var valStr = ""
                if let fp = param as? FloatParameter { valStr = "\(fp.value)" }
                else if let ip = param as? IntParameter { valStr = "\(ip.value)" }
                return "\(param.label)(\(valStr))"
            }.joined(separator: ", ")
            
            // List input ports that can be modulated? context is already huge.
            // Let's stick to Node Name + Params + Ports
            let ports = node.ports.filter{ $0.kind == .Inlet }.map { $0.name }.joined(separator: ", ")
            
            return "Node: '\(node.name)' (ID: ...\(node.id.uuidString.suffix(4)))\n  - Params: \(params)\n  - Parameters/Inlets: \(ports)"
        }.joined(separator: "\n\n")
    }
    
    private func applyActions(_ actions: [VibeAction], to graph: Graph?) {
        guard let graph = graph else { return }
        
        for action in actions {
            // Find Target Node
            // Strategy: First Partial Name Match
            guard let targetNode = findNode(named: action.targetNodeName, in: graph) else {
                addLog("Skipped: Target '\(action.targetNodeName)' not found", isUser: false)
                continue
            }
            
            // Find Target Param/Port
            // We search both ParameterGroup and Input Ports
            guard let targetPort = findPortOrParam(named: action.parameterName, on: targetNode) else {
                 addLog("Skipped: Param '\(action.parameterName)' on '\(targetNode.name)' not found", isUser: false)
                 continue
            }
            
            // Apply Value
            if let val = action.value {
                setParameterValue(targetPort.parameter, value: val)
                // If it's pure port without param (rare in fabric?), we can't set value easily unless we make a wrapper.
            }
            
            // Apply Modulation (Connection)
            if let sourceStr = action.modulationSource {
                if let (sourceNode, sourcePort) = findSource(sourceStr, in: graph) {
                     // Connect!
                     // We need to ensure types match? Fabric might handle or fail.
                     sourcePort.connect(to: targetPort)
                     addLog("Connected \(sourceNode.name).\(sourcePort.name) -> \(targetNode.name).\(targetPort.name)", isUser: false)
                } else {
                    addLog("Skipped: Source '\(sourceStr)' not found", isUser: false)
                }
            }
        }
    }
    
    // MARK: - Helpers
    
    private func findNode(named name: String, in graph: Graph) -> Node? {
        // Preference: Exact Match > Contains Match
        if let exact = graph.nodes.first(where: { $0.name.lowercased() == name.lowercased() }) { return exact }
        return graph.nodes.first(where: { $0.name.lowercased().contains(name.lowercased()) })
    }
    
    private func findPortOrParam(named name: String, on node: Node) -> Port? {
        // Try Exact Name
        if let port = node.ports.first(where: { $0.name.lowercased() == name.lowercased() }) { return port }
        // Try Parameter Label
        if let port = node.ports.first(where: { $0.parameter?.label.lowercased() == name.lowercased() }) { return port }
        return nil
    }
    
    private func setParameterValue(_ param: (any Parameter)?, value: Float) {
        guard let param = param else { return }
        if let fp = param as? FloatParameter { fp.value = value }
        else if let ip = param as? IntParameter { ip.value = Int(value) }
        else if let dp = param as? DoubleParameter { dp.value = Double(value) }
        // Extend for others if needed
    }
    
    private func findSource(_ sourceStr: String, in graph: Graph) -> (Node, Port)? {
        let parts = sourceStr.components(separatedBy: ".")
        guard parts.count >= 2 else { return nil }
        
        let nodeName = parts[0]
        let portName = parts[1]
        
        guard let node = findNode(named: nodeName, in: graph) else { return nil }
        
        // Source MUST be an Outlet
        if let port = node.ports.first(where: { $0.kind == .Outlet && $0.name.lowercased() == portName.lowercased() }) {
            return (node, port)
        }
        return nil
    }
    
    private func addLog(_ message: String, isUser: Bool) {
        logs.append(VibeLog(message: message, isUser: isUser))
    }
}
