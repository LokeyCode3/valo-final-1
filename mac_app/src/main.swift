import Cocoa
import Combine
import Foundation
import Network

// MARK: - Main Application
@main
struct ValorantStealthCheatApp {
    static func main() {
        let app = NSApplication.shared
        let delegate = AppDelegate()
        app.delegate = delegate
        app.setActivationPolicy(.regular)
        app.run()
    }
}

class AppDelegate: NSObject, NSApplicationDelegate {
    var window: NSWindow!
    var appState = AppState()
    
    func applicationDidFinishLaunching(_ notification: Notification) {
        setupWindow()
        appState.connect()
    }
    
    func setupWindow() {
        window = NSWindow(
            contentRect: NSRect(x: 0, y: 0, width: 400, height: 600),
            styleMask: [.titled, .closable, .miniaturizable],
            backing: .buffered,
            defer: false
        )
        window.title = "Valorant Stealth Cheat"
        window.center()
        
        let contentView = MainViewController(appState: appState)
        window.contentView = contentView.view
        window.makeKeyAndOrderFront(nil)
        
        NSApp.activate(ignoringOtherApps: true)
    }
}

// MARK: - App State
class AppState: ObservableObject {
    @Published var isConnected: Bool = false
    @Published var connectionStatus: String = "Disconnected"
    
    // ESP Settings
    @Published var espEnabled: Bool = true
    @Published var espOpacity: Double = 0.8
    @Published var healthBars: Bool = true
    @Published var names: Bool = true
    
    // Aim Settings
    @Published var aimEnabled: Bool = false
    @Published var headshotPercent: Double = 85.0
    @Published var smoothingFactor: Double = 0.15
    @Published var aimStrength: Double = 0.7
    
    // System Settings
    @Published var fpsBoostEnabled: Bool = false
    @Published var pollingRate: Int = 1000
    @Published var accelerationOff: Bool = true
    
    // Shield Mode
    @Published var shieldModeEnabled: Bool = false
    
    // TCP Client
    private var tcpClient: NWConnection?
    private var encryptionContext: EncryptionContext?
    
    init() {
        setupEncryption()
    }
    
    private func setupEncryption() {
        let key = "ValorantStealth2026SecretKey!"
        let iv = "SecureIV1234567890"
        encryptionContext = EncryptionContext(key: key, iv: iv)
    }
    
    func connect() {
        let host = "127.0.0.1"
        let port = UInt16(5000)
        
        let parameters = NWParameters.tcp
        
        tcpClient = NWConnection(host: NWEndpoint.Host(host), port: NWEndpoint.Port(rawValue: port)!, using: parameters)
        
        tcpClient?.stateUpdateHandler = { [weak self] state in
            guard let self = self else { return }
            switch state {
            case .ready:
                self.connectionStatus = "Connected"
                self.isConnected = true
                self.sendHandshake()
                self.startReceiving()
            case .failed(let error):
                self.connectionStatus = "Failed: \(error.localizedDescription)"
                self.isConnected = false
            case .waiting(let error):
                self.connectionStatus = "Waiting: \(error.localizedDescription)"
            case .cancelled:
                self.connectionStatus = "Disconnected"
                self.isConnected = false
            default:
                break
            }
        }
        
        tcpClient?.start(queue: DispatchQueue.global())
    }
    
    func startReceiving() {
        tcpClient?.receive(minimumIncompleteLength: 1, maximumLength: 65536) { [weak self] data, _, isComplete, error in
            guard let self = self else { return }
            
            if let data = data, !data.isEmpty {
                self.handleIncomingData(data)
            }
            
            if isComplete {
                self.connectionStatus = "Disconnected"
                self.isConnected = false
            } else if let error = error {
                self.connectionStatus = "Error: \(error.localizedDescription)"
            } else {
                self.startReceiving()
            }
        }
    }
    
    func handleIncomingData(_ data: Data) {
        let decrypted = encryptionContext?.decrypt(data: data) ?? data
        if let json = String(data: decrypted, encoding: .utf8),
           let jsonData = json.data(using: .utf8) {
            do {
                if let response = try? JSONDecoder().decode(ResponsePacket.self, from: jsonData) {
                    handleResponse(response)
                }
            }
        }
    }
    
    func handleResponse(_ response: ResponsePacket) {
        switch response.type {
        case .ack:
            connectionStatus = "Connected & Acknowledged"
        case .feedback:
            if let data = response.data {
                // Parse feedback data
            }
        default:
            break
        }
    }
    
    func disconnect() {
        tcpClient?.cancel()
        tcpClient = nil
        isConnected = false
        connectionStatus = "Disconnected"
    }
    
    func sendHandshake() {
        let handshake = HandshakePacket(
            magic: 0x56414C4F,
            version: 1,
            clientType: "mac"
        )
        let data = try? JSONEncoder().encode(handshake)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }
    
    func sendESPData(players: [PlayerData]) {
        let espData = ESPDataPacket(
            magic: 0x56414C4F,
            type: .esp,
            players: players
        )
        let data = try? JSONEncoder().encode(espData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }
    
    func sendAimData(targetX: Int, targetY: Int, mouseDeltaX: Int, mouseDeltaY: Int) {
        let aimData = AimDataPacket(
            magic: 0x56414C4F,
            type: .aim,
            headshotPercent: headshotPercent,
            smoothingFactor: smoothingFactor,
            targetX: targetX,
            targetY: targetY,
            mouseDeltaX: mouseDeltaX,
            mouseDeltaY: mouseDeltaY
        )
        let data = try? JSONEncoder().encode(aimData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }
    
    func sendSkinUnlock(skinId: String, unlockAll: Bool = false) {
        let skinData = SkinUnlockPacket(
            magic: 0x56414C4F,
            type: .skinUnlock,
            skinId: skinId,
            unlockAll: unlockAll
        )
        let data = try? JSONEncoder().encode(skinData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }
    
    func sendSystemCommand(command: SystemCommand, value: Int) {
        let sysData = SystemCommandPacket(
            magic: 0x56414C4F,
            type: .system,
            command: command,
            value: value
        )
        let data = try? JSONEncoder().encode(sysData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }
    
    func toggleFPSBoost() {
        fpsBoostEnabled.toggle()
        sendSystemCommand(command: .fpsBoost, value: fpsBoostEnabled ? 1 : 0)
    }
    
    func toggleShieldMode() {
        shieldModeEnabled.toggle()
        sendSystemCommand(command: .shieldToggle, value: shieldModeEnabled ? 1 : 0)
    }

    func toggleMouseConfig() {
        sendSystemCommand(command: .mouseConfig, value: accelerationOff ? 1 : 0)
    }
}

// MARK: - Protocol Types
enum PacketType: Int, Codable {
    case handshake = 1
    case esp = 2
    case aim = 3
    case skinUnlock = 4
    case system = 5
    case ack = 6
    case feedback = 7
}

enum SystemCommand: Int, Codable {
    // Values must match shared/protocol.h and the Windows daemon:
    //   0 = FPS Boost, 1 = Mouse Config, 2 = Shield Toggle
    case fpsBoost = 0
    case mouseConfig = 1
    case shieldToggle = 2
}

struct HandshakePacket: Codable {
    let magic: Int
    let version: Int
    let clientType: String
}

struct PlayerData: Codable {
    let id: Int
    let x: Int
    let y: Int
    let z: Int
    let health: Int
    let team: String
    let name: String
}

struct ESPDataPacket: Codable {
    let magic: Int
    let type: PacketType
    let players: [PlayerData]
}

struct AimDataPacket: Codable {
    let magic: Int
    let type: PacketType
    let headshotPercent: Double
    let smoothingFactor: Double
    let targetX: Int
    let targetY: Int
    let mouseDeltaX: Int
    let mouseDeltaY: Int
}

struct SkinUnlockPacket: Codable {
    let magic: Int
    let type: PacketType
    let skinId: String
    let unlockAll: Bool
}

struct SystemCommandPacket: Codable {
    let magic: Int
    let type: PacketType
    let command: SystemCommand
    let value: Int
}

struct ResponsePacket: Codable {
    let type: PacketType
    let data: Data?
    let feedback: FeedbackData?
}

struct FeedbackData: Codable {
    let fps: Int?
    let latency: Int?
}

// MARK: - Encryption Context
class EncryptionContext {
    let key: String
    let iv: String
    
    init(key: String, iv: String) {
        self.key = key
        self.iv = iv
    }
    
    func encrypt(data: Data) -> Data {
        let keyData = Data(key.utf8)
        let ivData = Data(iv.utf8)
        
        let blockSize = 16
        let padLength = blockSize - (data.count % blockSize)
        let paddedData = data + Data(repeating: UInt8(padLength), count: padLength)
        
        let keyBytes = Array(keyData)
        let ivBytes = Array(ivData)
        
        var encrypted = Data(capacity: paddedData.count)
        
        for i in 0..<paddedData.count {
            let keyByte = keyBytes[i % keyBytes.count]
            let ivByte = ivBytes[i % ivBytes.count]
            let dataByte = paddedData[paddedData.startIndex + i]
            
            let encryptedByte = (dataByte ^ keyByte) ^ ivByte
            encrypted.append(encryptedByte)
        }
        
        return encrypted
    }
    
    func decrypt(data: Data) -> Data? {
        let keyBytes = Array(key.utf8)
        let ivBytes = Array(iv.utf8)
        
        var decrypted = Data(capacity: data.count)
        
        for i in 0..<data.count {
            let keyByte = keyBytes[i % keyBytes.count]
            let ivByte = ivBytes[i % ivBytes.count]
            let dataByte = data[data.startIndex + i]
            
            let decryptedByte = (dataByte ^ keyByte) ^ ivByte
            decrypted.append(decryptedByte)
        }
        
        let padLength = decrypted.last ?? 0
        if padLength > 0 && padLength <= 16 {
            return Data(decrypted.prefix(decrypted.count - Int(padLength)))
        }
        
        return decrypted
    }
}

// MARK: - Main View Controller
class MainViewController: NSViewController {
    let appState: AppState
    private var statusLabel: NSTextField!
    private var espButton: NSButton!
    private var aimButton: NSButton!
    private var skinButton: NSButton!
    private var systemButton: NSButton!
    
    init(appState: AppState) {
        self.appState = appState
        super.init(nibName: nil, bundle: nil)
    }
    
    required init?(coder: NSCoder) {
        fatalError("init(coder:) has not been implemented")
    }
    
    override func loadView() {
        view = NSView(frame: NSRect(x: 0, y: 0, width: 400, height: 600))
    }
    
    override func viewDidLoad() {
        super.viewDidLoad()
        setupUI()
    }
    
    func setupUI() {
        // Status label
        statusLabel = NSTextField(labelWithString: "Status: \(appState.connectionStatus)")
        statusLabel.frame = NSRect(x: 20, y: 550, width: 360, height: 20)
        statusLabel.font = NSFont.systemFont(ofSize: 12)
        view.addSubview(statusLabel)
        
        // Connect button
        let connectBtn = NSButton(title: "Connect", target: self, action: #selector(connectTapped))
        connectBtn.frame = NSRect(x: 20, y: 500, width: 170, height: 30)
        connectBtn.bezelStyle = .rounded
        view.addSubview(connectBtn)
        
        // Disconnect button
        let disconnectBtn = NSButton(title: "Disconnect", target: self, action: #selector(disconnectTapped))
        disconnectBtn.frame = NSRect(x: 210, y: 500, width: 170, height: 30)
        disconnectBtn.bezelStyle = .rounded
        view.addSubview(disconnectBtn)
        
        // ESP Button
        espButton = NSButton(title: "ESP Settings", target: self, action: #selector(showESP))
        espButton.frame = NSRect(x: 20, y: 450, width: 170, height: 30)
        espButton.bezelStyle = .rounded
        view.addSubview(espButton)
        
        // Aim Button
        aimButton = NSButton(title: "Aim Settings", target: self, action: #selector(showAim))
        aimButton.frame = NSRect(x: 210, y: 450, width: 170, height: 30)
        aimButton.bezelStyle = .rounded
        view.addSubview(aimButton)
        
        // Skin Button
        skinButton = NSButton(title: "Skin Unlock", target: self, action: #selector(showSkin))
        skinButton.frame = NSRect(x: 20, y: 400, width: 170, height: 30)
        skinButton.bezelStyle = .rounded
        view.addSubview(skinButton)
        
        // System Button
        systemButton = NSButton(title: "System Settings", target: self, action: #selector(showSystem))
        systemButton.frame = NSRect(x: 210, y: 400, width: 170, height: 30)
        systemButton.bezelStyle = .rounded
        view.addSubview(systemButton)
        
        // Info label
        let infoLabel = NSTextField(labelWithString: "Press Home in Valorant to toggle overlay")
        infoLabel.frame = NSRect(x: 20, y: 350, width: 360, height: 20)
        infoLabel.font = NSFont.systemFont(ofSize: 11)
        infoLabel.textColor = .gray
        view.addSubview(infoLabel)
    }
    
    @objc func connectTapped() {
        appState.connect()
    }
    
    @objc func disconnectTapped() {
        appState.disconnect()
    }
    
    @objc func showESP() {
        let alert = NSAlert()
        alert.messageText = "ESP Settings"
        alert.informativeText = "ESP: \(appState.espEnabled ? "ON" : "OFF")\nOpacity: \(Int(appState.espOpacity * 100))%\nHealth Bars: \(appState.healthBars ? "ON" : "OFF")\nNames: \(appState.names ? "ON" : "OFF")"
        alert.addButton(withTitle: "OK")
        alert.runModal()
    }
    
    @objc func showAim() {
        let alert = NSAlert()
        alert.messageText = "Aim Settings"
        alert.informativeText = "Aim: \(appState.aimEnabled ? "ON" : "OFF")\nHeadshot: \(Int(appState.headshotPercent))%\nSmoothing: \(String(format: "%.2f", appState.smoothingFactor))\nStrength: \(String(format: "%.2f", appState.aimStrength))"
        alert.addButton(withTitle: "OK")
        alert.runModal()
    }
    
    @objc func showSkin() {
        let alert = NSAlert()
        alert.messageText = "Skin Unlock"
        alert.informativeText = "Enter skin ID to unlock or use 'unlockAll' for all skins"
        alert.addButton(withTitle: "OK")
        alert.runModal()
    }
    
    @objc func showSystem() {
        let alert = NSAlert()
        alert.messageText = "System Settings"
        alert.informativeText = "FPS Boost: \(appState.fpsBoostEnabled ? "ON" : "OFF")\nPolling Rate: \(appState.pollingRate)Hz\nAcceleration: \(appState.accelerationOff ? "OFF" : "ON")\nShield Mode: \(appState.shieldModeEnabled ? "ON" : "OFF")"
        alert.addButton(withTitle: "OK")
        alert.runModal()
    }
}