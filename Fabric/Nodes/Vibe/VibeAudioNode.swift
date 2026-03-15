//
//  VibeAudioNode.swift
//  Fabric
//
//  Created for Vibe VJ Extension
//

import Foundation
import Satin
import simd
import AVFAudio
import AVFoundation
import Accelerate

public class VibeAudioNode: Node {
    
    // MARK: - Filter Bank Implementation
    final class SimpleFilterBank {
        var sampleRate: Float
        var bandCount: Int
        var fMin: Float
        var fMax: Float
        var Q: Float = 4.3
        var dbFloor: Float = -80.0
        
        private var b0 = [Float](), b1 = [Float](), b2 = [Float](), a1 = [Float](), a2 = [Float]()
        private var z1 = [Float](), z2 = [Float]()
        private var gainCorrection = [Float]()
        
        private var env = [Float]()
        var attackMS: Float = 10.0
        var releaseMS: Float = 10.0
        
        private var work = [Float]()
        
        init(sampleRate: Float, bandCount: Int, fMin: Float = 50.0, fMax: Float = 12000.0) {
            self.sampleRate = sampleRate
            self.bandCount = max(1, bandCount)
            self.fMin = fMin
            self.fMax = fMax
            buildBands()
            env = .init(repeating: 0, count: bandCount)
        }
        
        func buildBands() {
            b0 = .init(repeating: 0, count: bandCount)
            b1 = .init(repeating: 0, count: bandCount)
            b2 = .init(repeating: 0, count: bandCount)
            a1 = .init(repeating: 0, count: bandCount)
            a2 = .init(repeating: 0, count: bandCount)
            z1 = .init(repeating: 0, count: bandCount)
            z2 = .init(repeating: 0, count: bandCount)
            gainCorrection = .init(repeating: 1, count: bandCount)
            
            let r = fMax / fMin
            for k in 0..<bandCount {
                let t = bandCount > 1 ? Float(k) / Float(bandCount - 1) : 0
                let fck = fMin * powf(r, t)
                
                let w0 = 2.0 * .pi * (fck / sampleRate)
                let cosw0 = cosf(w0); let sinw0 = sinf(w0)
                let alpha = sinw0 / (2.0 * Q)
                
                var b0k = alpha, b1k: Float = 0.0, b2k = -alpha
                let a0k = 1.0 + alpha, a1k = -2.0 * cosw0, a2k = 1.0 - alpha
                
                b0k /= a0k; b1k /= a0k; b2k /= a0k; // Normalize
                a1k /= a0k; a2k /= a0k
                
                b0[k] = b0k; b1[k] = b1k; b2[k] = b2k
                a1[k] = a1k; a2[k] = a2k
                
                gainCorrection[k] = sqrtf(max(Q / max(fck, 1e-12), 0))
            }
        }
        
        func process(samples: [Float]) -> [Float] {
            let n = samples.count
            if work.count < n { work = .init(repeating: 0, count: n) }
            
            let hop = Float(n) / sampleRate
            let a = 1 - expf(-hop / max(attackMS * 0.001, 1e-6))
            let r = 1 - expf(-hop / max(releaseMS * 0.001, 1e-6))
            
            var out = [Float](repeating: 0, count: bandCount)
            
            for k in 0..<bandCount {
                var zz1 = z1[k], zz2 = z2[k]
                let b0k = b0[k], b1k = b1[k], b2k = b2[k], a1k = a1[k], a2k = a2[k]
                
                for i in 0..<n {
                    let x = samples[i]
                    let y = b0k * x + zz1
                    zz1 = b1k * x - a1k * y + zz2
                    zz2 = b2k * x - a2k * y
                    work[i] = y
                }
                z1[k] = zz1; z2[k] = zz2
                
                var rms: Float = 0
                vDSP_rmsqv(work, 1, &rms, vDSP_Length(n))
                
                let db = 20.0 * log10f(max(rms * gainCorrection[k], 1e-12))
                let norm = min(max((db - dbFloor) / (0 - dbFloor), 0), 1)
                
                let ePrev = env[k]
                env[k] = (norm > ePrev) ? (ePrev + a * (norm - ePrev)) : (ePrev + r * (norm - ePrev))
                out[k] = env[k]
            }
            return out
        }
    }

    // MARK: - Node Definition
    
    override public class var name: String { "Vibe Audio" }
    override public class var nodeType: Node.NodeType { .Parameter(parameterType: .Number) }
    override public class var nodeExecutionMode: Node.ExecutionMode { .Provider }
    override public class var nodeTimeMode: Node.TimeMode { .Idle }
    override public class var nodeDescription: String { "Generates audio signals and analyzes them for Vibe VJ" }

    override public class func registerPorts(context: Context) -> [(name: String, port: Port)] {
        let ports = super.registerPorts(context: context)
        return ports + [
            ("mode", ParameterPort(parameter: StringParameter("Mode", "Test Signal", ["Test Signal", "Loop Player"], .dropdown))),
            ("volume", ParameterPort(parameter: FloatParameter("Volume", 1.0, 0.0, 2.0, .slider))),
            ("level", NodePort<Float>(name: "Level", kind: .Outlet)),
            ("low", NodePort<Float>(name: "Low", kind: .Outlet)),
            ("high", NodePort<Float>(name: "High", kind: .Outlet)),
            ("waveform", NodePort<ContiguousArray<Float>>(name: "Waveform", kind: .Outlet)),
        ]
    }

    public var mode: ParameterPort<String> { port(named: "mode") }
    public var volume: ParameterPort<Float> { port(named: "volume") }
    public var outputLevel: NodePort<Float> { port(named: "level") }
    public var outputLow: NodePort<Float> { port(named: "low") }
    public var outputHigh: NodePort<Float> { port(named: "high") }
    public var outputWaveform: NodePort<ContiguousArray<Float>> { port(named: "waveform") }

    // MARK: - Audio Engine
    private let engine = AVAudioEngine()
    private let mixer = AVAudioMixerNode()
    private var sourceNode: AVAudioSourceNode?
    private var playerNode: AVAudioPlayerNode?
    
    private var filterBank: SimpleFilterBank?
    private let bands = 8
    
    // Test Signal
    private var phase: Double = 0.0
    
    // Live Data
    private var currentLevel: Float = 0.0
    private var currentLow: Float = 0.0
    private var currentHigh: Float = 0.0
    private var currentWaveform: ContiguousArray<Float> = []

    override public func startExecution(context: GraphExecutionContext) {
        super.startExecution(context: context)
        setupAudio()
    }
    
    override public func stopExecution(context: GraphExecutionContext) {
        super.stopExecution(context: context)
        engine.stop()
        engine.reset()
    }

    private func setupAudio() {
        engine.attach(mixer)
        engine.connect(mixer, to: engine.mainMixerNode, format: nil)
        
        updateSource()
        
        let format = mixer.outputFormat(forBus: 0)
        let sampleRate = Float(format.sampleRate)
        
        // Init FilterBank
        filterBank = SimpleFilterBank(sampleRate: sampleRate, bandCount: bands)
        
        // Install Tap
        mixer.installTap(onBus: 0, bufferSize: 1024, format: format) { [weak self] (buffer, time) in
            self?.processAudio(buffer: buffer)
        }
        
        try? engine.start()
    }
    
    private func updateSource() {
        if let src = sourceNode { engine.detach(src); sourceNode = nil }
        if let player = playerNode { player.stop(); engine.detach(player); playerNode = nil }
        
        let format = mixer.outputFormat(forBus: 0)
        guard let modeVal = mode.value else { return }

        if modeVal == "Test Signal" {
            sourceNode = AVAudioSourceNode { [weak self] _, _, frameCount, audioBufferList in
                guard let self = self else { return noErr }
                let ablPointer = UnsafeMutableAudioBufferListPointer(audioBufferList)
                let phaseInc = 2.0 * Double.pi * 60.0 / Double(format.sampleRate)
                for frame in 0..<Int(frameCount) {
                    let val = sin(self.phase)
                    self.phase += phaseInc
                    if self.phase > 2.0 * Double.pi { self.phase -= 2.0 * Double.pi }
                    let noise = Float.random(in: -0.1...0.1)
                    let sample = Float(val) * 0.5 + noise
                    for buffer in ablPointer {
                        let buf: UnsafeMutableBufferPointer<Float> = UnsafeMutableBufferPointer(buffer)
                        if frame < buf.count { buf[frame] = sample }
                    }
                }
                return noErr
            }
            if let src = sourceNode { engine.attach(src); engine.connect(src, to: mixer, format: format) }
            
        } else if modeVal == "Loop Player" {
             playerNode = AVAudioPlayerNode()
             if let player = playerNode {
                 engine.attach(player); engine.connect(player, to: mixer, format: format)
                 if let fileURL = Bundle.main.url(forResource: "loop", withExtension: "wav"),
                    let file = try? AVAudioFile(forReading: fileURL) {
                     player.scheduleBuffer(try! AVAudioPCMBuffer(pcmFormat: file.processingFormat, frameCapacity: AVAudioFrameCount(file.length))!, at: nil, options: .loops, completionHandler: nil)
                     player.play()
                 }
             }
        }
    }

    private func processAudio(buffer: AVAudioPCMBuffer) {
        guard let channelData = buffer.floatChannelData?[0], let fb = filterBank else { return }
        let count = Int(buffer.frameLength)
        let samples = Array(UnsafeBufferPointer(start: channelData, count: count))
        
        // 1. Filter Bank Analysis
        let bandLevels = fb.process(samples: samples)
        
        // 2. Extract Low/High
        // Low: Sum of bands 0-1 (approx < 200Hz)
        // High: Sum of bands 6-7 (approx > 5kHz)
        let low = (bandLevels[0] + bandLevels[1]) * 0.5
        let high = (bandLevels[6] + bandLevels[7]) * 0.5
        
        // 3. RMS Level
        var sumSq: Float = 0
        for s in samples { sumSq += s * s }
        let rms = sqrt(sumSq / Float(count))
        
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            self.currentLevel = rms
            self.currentLow = low
            self.currentHigh = high
            self.currentWaveform = ContiguousArray(samples) // Full waveform might be heavy, but okay for MVP
        }
    }

    override public func execute(context: GraphExecutionContext, renderPassDescriptor: MTLRenderPassDescriptor, commandBuffer: any MTLCommandBuffer) {
        if mode.valueDidChange { updateSource() }
        if volume.valueDidChange, let vol = volume.value { mixer.outputVolume = vol }
        
        outputLevel.send(currentLevel)
        outputLow.send(currentLow)
        outputHigh.send(currentHigh)
        outputWaveform.send(currentWaveform)
    }
}
