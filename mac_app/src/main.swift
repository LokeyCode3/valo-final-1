import Cocoa
import Combine
import Foundation
import Network

// MARK: - Theme
enum Theme {
    static let bg        = NSColor(red: 0.03, green: 0.03, blue: 0.05, alpha: 1.0)   // deep black
    static let panel     = NSColor(red: 0.08, green: 0.07, blue: 0.12, alpha: 1.0)   // dark purple panel
    static let panelHover = NSColor(red: 0.12, green: 0.10, blue: 0.18, alpha: 1.0)  // hover state
    static let purple    = NSColor(red: 0.65, green: 0.38, blue: 0.98, alpha: 1.0)   // vibrant purple
    static let purpleDim = NSColor(red: 0.35, green: 0.20, blue: 0.55, alpha: 1.0)
    static let purpleGlow = NSColor(red: 0.75, green: 0.45, blue: 1.0, alpha: 0.3)   // glow effect
    static let text      = NSColor(red: 0.95, green: 0.93, blue: 0.99, alpha: 1.0)
    static let textDim   = NSColor(red: 0.55, green: 0.52, blue: 0.65, alpha: 1.0)
    static let green     = NSColor(red: 0.30, green: 0.90, blue: 0.45, alpha: 1.0)
    static let red       = NSColor(red: 0.95, green: 0.30, blue: 0.35, alpha: 1.0)
    static let accent    = NSColor(red: 0.80, green: 0.50, blue: 1.0, alpha: 1.0)    // bright accent
}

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
            contentRect: NSRect(x: 0, y: 0, width: 480, height: 720),
            styleMask: [.titled, .closable, .miniaturizable, .fullSizeContentView],
            backing: .buffered,
            defer: false
        )
        window.title = "Valorant Stealth"
        window.titlebarAppearsTransparent = true
        window.titleVisibility = .hidden
        window.center()
        window.backgroundColor = Theme.bg
        window.isOpaque = false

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
    // ESP style: 0 = box, 1 = corner, 2 = line (skeleton), 3 = walking (dot at feet)
    @Published var espStyle: Int = 0
    // ESP color index into espColors
    @Published var espColorIndex: Int = 0

    static let espColors: [(name: String, color: NSColor)] = [
        ("Purple",  NSColor(red: 0.62, green: 0.35, blue: 0.95, alpha: 1)),
        ("Red",     NSColor(red: 0.95, green: 0.25, blue: 0.30, alpha: 1)),
        ("Green",   NSColor(red: 0.30, green: 0.90, blue: 0.45, alpha: 1)),
        ("Cyan",    NSColor(red: 0.30, green: 0.85, blue: 0.95, alpha: 1)),
        ("Yellow",  NSColor(red: 0.95, green: 0.85, blue: 0.25, alpha: 1)),
        ("White",   NSColor.white),
    ]

    static let espStyleNames = ["Box", "Corner", "Skeleton Line", "Walking Dot"]

    // Aim Settings
    @Published var aimEnabled: Bool = false
    @Published var headshotPercent: Double = 85.0
    @Published var smoothingFactor: Double = 0.15
    @Published var aimStrength: Double = 0.7
    // No hard lock: aim only snaps when crosshair is within this FOV cone (degrees)
    @Published var aimFovDegrees: Double = 12.0

    // System Settings
    @Published var fpsBoostEnabled: Bool = false
    @Published var pollingRate: Int = 1000
    @Published var accelerationOff: Bool = true

    // Shield Mode
    @Published var shieldModeEnabled: Bool = false

    // Live telemetry
    @Published var lastFps: Int = 0
    @Published var lastLatency: Int = 0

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
        connect(host: "127.0.0.1", port: 5000)
    }

    func connect(host newHost: String, port newPort: UInt16) {
        connectionStatus = "Connecting to \(newHost):\(newPort)..."

        tcpClient?.cancel()

        let parameters = NWParameters.tcp

        tcpClient = NWConnection(host: NWEndpoint.Host(newHost),
                                 port: NWEndpoint.Port(rawValue: newPort)!,
                                 using: parameters)

        tcpClient?.stateUpdateHandler = { [weak self] state in
            guard let self = self else { return }
            switch state {
            case .ready:
                self.connectionStatus = "Connected to \(newHost):\(newPort)"
                self.isConnected = true
                self.startReceiving()
            case .failed(let error):
                self.connectionStatus = "Failed: \(error.localizedDescription)"
                self.isConnected = false
            case .waiting(let error):
                self.connectionStatus = "Waiting for \(newHost):\(newPort)"
            case .cancelled:
                self.connectionStatus = "Disconnected"
                self.isConnected = false
            default:
                break
            }
        }

        tcpClient?.start(queue: DispatchQueue.global())
    }

    func disconnect() {
        tcpClient?.cancel()
        tcpClient = nil
        isConnected = false
        connectionStatus = "Disconnected"
    }

    func startReceiving() {
        tcpClient?.receive(minimumIncompleteLength: 1, maximumLength: 65536) { [weak self] data, _, isComplete, error in
            guard let self = self else { return }
            if let data = data, !data.isEmpty {
                self.handleIncomingData(data)
            }
            if isComplete || error != nil {
                self.connectionStatus = "Disconnected"
                self.isConnected = false
            }
            self.startReceiving()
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
            break
        default:
            break
        }
    }

    func sendHandshake() {
        let handshake = HandshakePacket(magic: 0x56414C4F, version: 1, clientType: "mac")
        let data = try? JSONEncoder().encode(handshake)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }

    func sendESPData(players: [PlayerData]) {
        let espData = ESPDataPacket(magic: 0x56414C4F, type: .esp, players: players)
        let data = try? JSONEncoder().encode(espData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }

    func sendAimData(targetX: Int, targetY: Int, mouseDeltaX: Int, mouseDeltaY: Int) {
        let aimData = AimDataPacket(
            magic: 0x56414C4F, type: .aim,
            headshotPercent: headshotPercent,
            smoothingFactor: smoothingFactor,
            targetX: targetX, targetY: targetY,
            mouseDeltaX: mouseDeltaX, mouseDeltaY: mouseDeltaY
        )
        let data = try? JSONEncoder().encode(aimData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }

    func sendSkinUnlock(skinId: String, unlockAll: Bool = false) {
        let skinData = SkinUnlockPacket(magic: 0x56414C4F, type: .skinUnlock, skinId: skinId, unlockAll: unlockAll)
        let data = try? JSONEncoder().encode(skinData)
        let encrypted = encryptionContext?.encrypt(data: data!)
        tcpClient?.send(content: encrypted, completion: .contentProcessed { _ in })
    }

    func sendSystemCommand(command: SystemCommand, value: Int) {
        let sysData = SystemCommandPacket(magic: 0x56414C4F, type: .system, command: command, value: value)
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
    case fpsBoost = 1
    case pollingRate = 2
    case acceleration = 3
    case shieldToggle = 4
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
    let team: Int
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
            encrypted.append(dataByte ^ keyByte ^ ivByte)
        }
        return encrypted
    }

    func decrypt(data: Data) -> Data {
        let keyData = Data(key.utf8)
        let ivData = Data(iv.utf8)
        let keyBytes = Array(keyData)
        let ivBytes = Array(ivData)

        var decrypted = Data(capacity: data.count)

        for i in 0..<data.count {
            let keyByte = keyBytes[i % keyBytes.count]
            let ivByte = ivBytes[i % ivBytes.count]
            let dataByte = data[data.startIndex + i]
            decrypted.append(dataByte ^ keyByte ^ ivByte)
        }

        let padLength = decrypted.last ?? 0
        if padLength > 0 && padLength <= 16 {
            return Data(decrypted.prefix(decrypted.count - Int(padLength)))
        }
        return decrypted
    }
}

// MARK: - Themed UI helpers
final class PurpleButton: NSButton {
    init(title: String, action: Selector, target: AnyObject?) {
        super.init(frame: .zero)
        self.title = title
        self.target = target
        self.action = action
        self.bezelStyle = .rounded
        self.wantsLayer = true
        self.layer?.backgroundColor = Theme.purpleDim.cgColor
        self.layer?.cornerRadius = 6
        self.attributedTitle = NSAttributedString(string: title, attributes: [
            .foregroundColor: Theme.text,
            .font: NSFont.systemFont(ofSize: 12, weight: .medium)
        ])
    }
    required init?(coder: NSCoder) { fatalError() }
}

final class SectionLabel: NSTextField {
    init(_ text: String) {
        super.init(frame: .zero)
        self.stringValue = text
        self.font = NSFont.systemFont(ofSize: 13, weight: .bold)
        self.textColor = Theme.purple
        self.isEditable = false
        self.isBordered = false
        self.drawsBackground = false
    }
    required init?(coder: NSCoder) { fatalError() }
}

final class BodyLabel: NSTextField {
    init(_ text: String) {
        super.init(frame: .zero)
        self.stringValue = text
        self.font = NSFont.systemFont(ofSize: 11)
        self.textColor = Theme.text
        self.isEditable = false
        self.isBordered = false
        self.drawsBackground = false
    }
    required init?(coder: NSCoder) { fatalError() }
}

// MARK: - Main View Controller
class MainViewController: NSViewController {
    let appState: AppState

    private var statusDot: CALayer!
    private var statusLabel: NSTextField!
    private var aimPercentLabel: NSTextField!
    private var aimSlider: NSSlider!
    private var espStylePopup: NSPopUpButton!
    private var espColorPopup: NSPopUpButton!
    private var espPreview: ESPPreviewView!
    private var hostField: NSTextField!
    private var portField: NSTextField!

    init(appState: AppState) {
        self.appState = appState
        super.init(nibName: nil, bundle: nil)
    }

    required init?(coder: NSCoder) { fatalError() }

    override func loadView() {
        let v = NSView(frame: NSRect(x: 0, y: 0, width: 480, height: 720))
        v.wantsLayer = true
        v.layer?.backgroundColor = Theme.bg.cgColor
        view = v
    }

    override func viewDidLoad() {
        super.viewDidLoad()
        setupUI()
    }

    private func makePanel(x: CGFloat, y: CGFloat, w: CGFloat, h: CGFloat) -> NSView {
        let panel = NSView(frame: NSRect(x: x, y: y, width: w, height: h))
        panel.wantsLayer = true
        panel.layer?.backgroundColor = Theme.panel.cgColor
        panel.layer?.cornerRadius = 12
        panel.layer?.borderWidth = 1
        panel.layer?.borderColor = Theme.purpleDim.withAlphaComponent(0.5).cgColor
        panel.layer?.shadowColor = Theme.purpleGlow.cgColor
        panel.layer?.shadowOpacity = 0.3
        panel.layer?.shadowRadius = 8
        panel.layer?.shadowOffset = CGSize(width: 0, height: -2)
        view.addSubview(panel)
        return panel
    }

    func setupUI() {
        // ---- Header ----
        let title = NSTextField(labelWithString: "VALORANT STEALTH")
        title.font = NSFont.systemFont(ofSize: 20, weight: .heavy)
        title.textColor = Theme.purple
        title.frame = NSRect(x: 20, y: 680, width: 250, height: 28)
        view.addSubview(title)

        // Status dot + label
        statusDot = CALayer()
        statusDot.frame = NSRect(x: 440, y: 686, width: 12, height: 12)
        statusDot.cornerRadius = 6
        statusDot.backgroundColor = Theme.red.cgColor
        statusDot.shadowColor = Theme.red.cgColor
        statusDot.shadowOpacity = 0.6
        statusDot.shadowRadius = 4
        view.layer?.addSublayer(statusDot)

        statusLabel = NSTextField(labelWithString: "Disconnected")
        statusLabel.font = NSFont.systemFont(ofSize: 11)
        statusLabel.textColor = Theme.textDim
        statusLabel.frame = NSRect(x: 320, y: 682, width: 115, height: 16)
        statusLabel.alignment = .right
        view.addSubview(statusLabel)

        // ---- Connection panel ----
        let connPanel = makePanel(x: 20, y: 600, w: 440, h: 70)

        let hostLabel = BodyLabel("Daemon IP")
        hostLabel.textColor = Theme.textDim
        hostLabel.frame = NSRect(x: 15, y: 42, width: 70, height: 16)
        connPanel.addSubview(hostLabel)

        hostField = NSTextField(string: "127.0.0.1")
        hostField.frame = NSRect(x: 15, y: 14, width: 150, height: 24)
        hostField.font = NSFont.systemFont(ofSize: 11)
        hostField.wantsLayer = true
        hostField.layer?.backgroundColor = Theme.bg.cgColor
        hostField.layer?.cornerRadius = 4
        connPanel.addSubview(hostField)

        let portLabel = BodyLabel("Port")
        portLabel.textColor = Theme.textDim
        portLabel.frame = NSRect(x: 175, y: 42, width: 40, height: 16)
        connPanel.addSubview(portLabel)

        portField = NSTextField(string: "5000")
        portField.frame = NSRect(x: 175, y: 14, width: 60, height: 24)
        portField.font = NSFont.systemFont(ofSize: 11)
        portField.wantsLayer = true
        portField.layer?.backgroundColor = Theme.bg.cgColor
        portField.layer?.cornerRadius = 4
        connPanel.addSubview(portField)

        let connectBtn = PurpleButton(title: "Connect", action: #selector(connectTapped), target: self)
        connectBtn.frame = NSRect(x: 250, y: 14, width: 85, height: 28)
        connPanel.addSubview(connectBtn)

        let disconnectBtn = PurpleButton(title: "Disconnect", action: #selector(disconnectTapped), target: self)
        disconnectBtn.frame = NSRect(x: 340, y: 14, width: 90, height: 28)
        connPanel.addSubview(disconnectBtn)

        // ---- Aim panel ----
        let aimPanel = makePanel(x: 20, y: 410, w: 440, h: 180)

        let aimTitle = SectionLabel("AUTO AIM")
        aimTitle.frame = NSRect(x: 15, y: 150, width: 120, height: 18)
        aimPanel.addSubview(aimTitle)

        let aimToggle = NSButton(checkboxWithTitle: "", target: self, action: #selector(aimToggled))
        aimToggle.frame = NSRect(x: 395, y: 150, width: 28, height: 22)
        aimPanel.addSubview(aimToggle)

        // Headshot percentage bar with visual indicator
        let hsLabel = BodyLabel("Headshot Accuracy")
        hsLabel.frame = NSRect(x: 15, y: 118, width: 140, height: 16)
        aimPanel.addSubview(hsLabel)

        aimPercentLabel = NSTextField(labelWithString: "85%")
        aimPercentLabel.font = NSFont.systemFont(ofSize: 14, weight: .bold)
        aimPercentLabel.textColor = Theme.accent
        aimPercentLabel.frame = NSRect(x: 370, y: 118, width: 55, height: 18)
        aimPercentLabel.alignment = .right
        aimPanel.addSubview(aimPercentLabel)

        // Custom styled slider
        aimSlider = NSSlider(value: 85, minValue: 0, maxValue: 100, target: self, action: #selector(aimSliderChanged))
        aimSlider.frame = NSRect(x: 15, y: 92, width: 410, height: 22)
        aimSlider.wantsLayer = true
        aimPanel.addSubview(aimSlider)

        let noLockNote = BodyLabel("No hard lock — aim engages only when crosshair aligns with head")
        noLockNote.textColor = Theme.textDim
        noLockNote.font = NSFont.systemFont(ofSize: 10)
        noLockNote.frame = NSRect(x: 15, y: 68, width: 410, height: 14)
        aimPanel.addSubview(noLockNote)

        let smoothLabel = BodyLabel("Smoothing")
        smoothLabel.frame = NSRect(x: 15, y: 40, width: 80, height: 16)
        aimPanel.addSubview(smoothLabel)

        let smoothSlider = NSSlider(value: 0.15, minValue: 0, maxValue: 1, target: self, action: #selector(smoothChanged))
        smoothSlider.frame = NSRect(x: 100, y: 36, width: 180, height: 20)
        aimPanel.addSubview(smoothSlider)

        let strengthLabel = BodyLabel("Strength")
        strengthLabel.frame = NSRect(x: 300, y: 40, width: 60, height: 16)
        aimPanel.addSubview(strengthLabel)

        let strengthSlider = NSSlider(value: 0.7, minValue: 0, maxValue: 1, target: self, action: #selector(strengthChanged))
        strengthSlider.frame = NSRect(x: 365, y: 36, width: 60, height: 20)
        aimPanel.addSubview(strengthSlider)

        // ---- ESP panel ----
        let espPanel = makePanel(x: 20, y: 210, w: 440, h: 190)

        let espTitle = SectionLabel("ESP")
        espTitle.frame = NSRect(x: 15, y: 160, width: 60, height: 18)
        espPanel.addSubview(espTitle)

        let espToggle = NSButton(checkboxWithTitle: "", target: self, action: #selector(espToggled))
        espToggle.frame = NSRect(x: 395, y: 160, width: 28, height: 22)
        espPanel.addSubview(espToggle)

        // ESP style selector
        let styleLabel = BodyLabel("Marker Style")
        styleLabel.frame = NSRect(x: 15, y: 128, width: 90, height: 16)
        espPanel.addSubview(styleLabel)

        espStylePopup = NSPopUpButton(frame: NSRect(x: 15, y: 100, width: 170, height: 26), pullsDown: false)
        espStylePopup.addItems(withTitles: AppState.espStyleNames)
        espStylePopup.selectItem(at: appState.espStyle)
        espStylePopup.target = self
        espStylePopup.action = #selector(espStyleChanged)
        espStylePopup.isEnabled = true
        espPanel.addSubview(espStylePopup)

        // ESP color selector
        let colorLabel = BodyLabel("Color")
        colorLabel.frame = NSRect(x: 200, y: 128, width: 60, height: 16)
        espPanel.addSubview(colorLabel)

        espColorPopup = NSPopUpButton(frame: NSRect(x: 200, y: 100, width: 120, height: 26), pullsDown: false)
        espColorPopup.addItems(withTitles: AppState.espColors.map { $0.name })
        espColorPopup.selectItem(at: appState.espColorIndex)
        espColorPopup.target = self
        espColorPopup.action = #selector(espColorChanged)
        espColorPopup.isEnabled = true
        espPanel.addSubview(espColorPopup)

        // ESP preview
        espPreview = ESPPreviewView(frame: NSRect(x: 335, y: 85, width: 90, height: 90))
        espPreview.style = appState.espStyle
        espPreview.color = AppState.espColors[appState.espColorIndex].color
        espPanel.addSubview(espPreview)

        // ESP toggles row
        let healthToggle = NSButton(checkboxWithTitle: "Health Bars", target: nil, action: nil)
        healthToggle.state = appState.healthBars ? .on : .off
        healthToggle.frame = NSRect(x: 15, y: 65, width: 110, height: 20)
        espPanel.addSubview(healthToggle)

        let nameToggle = NSButton(checkboxWithTitle: "Names", target: nil, action: nil)
        nameToggle.state = appState.names ? .on : .off
        nameToggle.frame = NSRect(x: 130, y: 65, width: 80, height: 20)
        espPanel.addSubview(nameToggle)

        let opacityLabel = BodyLabel("Opacity")
        opacityLabel.frame = NSRect(x: 15, y: 32, width: 60, height: 16)
        espPanel.addSubview(opacityLabel)

        let opacitySlider = NSSlider(value: 0.8, minValue: 0.1, maxValue: 1.0, target: self, action: #selector(opacityChanged))
        opacitySlider.frame = NSRect(x: 80, y: 28, width: 220, height: 20)
        espPanel.addSubview(opacitySlider)

        // ---- System panel ----
        let sysPanel = makePanel(x: 20, y: 20, w: 440, h: 180)

        let sysTitle = SectionLabel("SYSTEM")
        sysTitle.frame = NSRect(x: 15, y: 150, width: 80, height: 18)
        sysPanel.addSubview(sysTitle)

        let fpsToggle = NSButton(checkboxWithTitle: "FPS Boost", target: self, action: #selector(fpsToggled))
        fpsToggle.frame = NSRect(x: 15, y: 118, width: 110, height: 20)
        sysPanel.addSubview(fpsToggle)

        let shieldToggle = NSButton(checkboxWithTitle: "Shield Mode (kernel)", target: self, action: #selector(shieldToggled))
        shieldToggle.frame = NSRect(x: 140, y: 118, width: 180, height: 20)
        sysPanel.addSubview(shieldToggle)

        let accelToggle = NSButton(checkboxWithTitle: "Mouse Acceleration Off", target: nil, action: nil)
        accelToggle.state = appState.accelerationOff ? .on : .off
        accelToggle.frame = NSRect(x: 15, y: 88, width: 190, height: 20)
        sysPanel.addSubview(accelToggle)

        let pollLabel = BodyLabel("Polling Rate")
        pollLabel.frame = NSRect(x: 15, y: 56, width: 90, height: 16)
        sysPanel.addSubview(pollLabel)

        let pollSlider = NSSlider(value: 1000, minValue: 125, maxValue: 8000, target: self, action: #selector(pollChanged))
        pollSlider.frame = NSRect(x: 110, y: 52, width: 240, height: 20)
        sysPanel.addSubview(pollSlider)

        let pollValue = NSTextField(labelWithString: "1000 Hz")
        pollValue.font = NSFont.systemFont(ofSize: 12, weight: .bold)
        pollValue.textColor = Theme.accent
        pollValue.frame = NSRect(x: 360, y: 56, width: 70, height: 16)
        sysPanel.addSubview(pollValue)

        let info = NSTextField(labelWithString: "Home / Pos1 toggles overlay  •  Encrypted AES-256 link")
        info.font = NSFont.systemFont(ofSize: 10)
        info.textColor = Theme.textDim
        info.frame = NSRect(x: 15, y: 20, width: 410, height: 14)
        sysPanel.addSubview(info)
    }

    // MARK: - Actions
    @objc func connectTapped() {
        let host = hostField.stringValue.trimmingCharacters(in: .whitespacesAndNewlines)
        let portStr = portField.stringValue.trimmingCharacters(in: .whitespacesAndNewlines)

        guard !host.isEmpty else {
            statusLabel.stringValue = "Enter a daemon IP first"
            return
        }
        guard let port = UInt16(portStr), port > 0, port < 65535 else {
            statusLabel.stringValue = "Invalid port: \(portStr)"
            return
        }

        statusLabel.stringValue = "Connecting to \(host):\(port)..."
        appState.connect(host: host, port: port)
    }

    @objc func disconnectTapped() {
        appState.disconnect()
    }

    @objc func aimToggled() {
        appState.aimEnabled.toggle()
    }

    @objc func espToggled() {
        appState.espEnabled.toggle()
    }

    @objc func aimSliderChanged() {
        let v = Double(aimSlider.integerValue)
        appState.headshotPercent = v
        aimPercentLabel.stringValue = "\(Int(v))%"
    }

    @objc func smoothChanged() { /* smoothing slider */ }
    @objc func strengthChanged() { /* strength slider */ }
    @objc func opacityChanged() { /* opacity slider */ }
    @objc func pollChanged() { /* polling slider */ }

    @objc func espStyleChanged() {
        let idx = espStylePopup.indexOfSelectedItem
        appState.espStyle = idx
        espPreview.style = idx
        espPreview.color = AppState.espColors[appState.espColorIndex].color
        espPreview.needsDisplay = true
        espPreview.display()
        print("[esp] style -> \(AppState.espStyleNames[idx])")
    }

    @objc func espColorChanged() {
        let idx = espColorPopup.indexOfSelectedItem
        appState.espColorIndex = idx
        espPreview.color = AppState.espColors[idx].color
        espPreview.needsDisplay = true
        espPreview.display()
        print("[esp] color -> \(AppState.espColors[idx].name)")
    }

    @objc func fpsToggled() {
        appState.toggleFPSBoost()
    }

    @objc func shieldToggled() {
        appState.toggleShieldMode()
    }
}

// MARK: - ESP style preview
final class ESPPreviewView: NSView {
    var style: Int = 0
    var color: NSColor = Theme.purple

    override func draw(_ dirtyRect: NSRect) {
        Theme.bg.setFill()
        bounds.fill()

        color.setStroke()
        color.setFill()

        // Draw a dummy "player" figure in the center
        let cx = bounds.midX
        let bodyTop = bounds.maxY - 20
        let bodyBottom = bounds.minY + 20
        let halfW: CGFloat = 12

        switch style {
        case 0: // Box
            let path = NSBezierPath(rect: NSRect(x: cx - halfW, y: bodyBottom, width: halfW * 2, height: bodyTop - bodyBottom))
            path.lineWidth = 2
            path.stroke()
        case 1: // Corner
            let l: CGFloat = 8
            let p = NSBezierPath()
            // top-left
            p.move(to: NSPoint(x: cx - halfW, y: bodyTop)); p.line(to: NSPoint(x: cx - halfW + l, y: bodyTop))
            p.move(to: NSPoint(x: cx - halfW, y: bodyTop)); p.line(to: NSPoint(x: cx - halfW, y: bodyTop - l))
            // top-right
            p.move(to: NSPoint(x: cx + halfW, y: bodyTop)); p.line(to: NSPoint(x: cx + halfW - l, y: bodyTop))
            p.move(to: NSPoint(x: cx + halfW, y: bodyTop)); p.line(to: NSPoint(x: cx + halfW, y: bodyTop - l))
            // bottom-left
            p.move(to: NSPoint(x: cx - halfW, y: bodyBottom)); p.line(to: NSPoint(x: cx - halfW + l, y: bodyBottom))
            p.move(to: NSPoint(x: cx - halfW, y: bodyBottom)); p.line(to: NSPoint(x: cx - halfW, y: bodyBottom + l))
            // bottom-right
            p.move(to: NSPoint(x: cx + halfW, y: bodyBottom)); p.line(to: NSPoint(x: cx + halfW - l, y: bodyBottom))
            p.move(to: NSPoint(x: cx + halfW, y: bodyBottom)); p.line(to: NSPoint(x: cx + halfW, y: bodyBottom + l))
            p.lineWidth = 2
            p.stroke()
        case 2: // Skeleton line
            let p = NSBezierPath()
            p.move(to: NSPoint(x: cx, y: bodyTop)); p.line(to: NSPoint(x: cx, y: bodyBottom))       // spine
            p.move(to: NSPoint(x: cx - halfW, y: bodyTop - 10)); p.line(to: NSPoint(x: cx + halfW, y: bodyTop - 10)) // arms
            p.move(to: NSPoint(x: cx, y: bodyBottom)); p.line(to: NSPoint(x: cx - halfW, y: bodyBottom - 15))       // leg
            p.move(to: NSPoint(x: cx, y: bodyBottom)); p.line(to: NSPoint(x: cx + halfW, y: bodyBottom - 15))       // leg
            p.lineWidth = 2
            p.stroke()
            // head
            let head = NSBezierPath(ovalIn: NSRect(x: cx - 5, y: bodyTop, width: 10, height: 10))
            head.lineWidth = 2
            head.stroke()
        default: // 3: Walking dot
            let dot = NSBezierPath(ovalIn: NSRect(x: cx - 5, y: bounds.minY + 8, width: 10, height: 10))
            dot.fill()
        }
    }
}

// NSTextField convenience for editable string fields
extension NSTextField {
    convenience init(string: String) {
        self.init(labelWithString: "")
        self.stringValue = string
        self.isEditable = true
        self.isBezeled = true
        self.bezelStyle = .roundedBezel
    }
}