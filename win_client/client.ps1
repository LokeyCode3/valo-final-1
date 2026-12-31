# Valorant Stealth Client - PowerShell Version
# Connects to Windows Daemon on port 5000
# Shows connection status and sends/receives encrypted data

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

# Encryption keys (must match daemon's config.json)
$EncryptionKey = "ValorantStealth2026SecretKey!"
$EncryptionIV = "SecureIV1234567890"

Write-Host "========================================"
Write-Host "  Valorant Stealth Client - PowerShell"
Write-Host "========================================"
Write-Host ""

function ConvertTo-HexByte {
    param([string]$char)
    $val = [Convert]::ToByte($char, 16)
    return $val
}

function ConvertTo-Binary {
    param([string]$hexString)
    $bytes = @()
    $i = 0
    $hexString = $hexString -replace "\s", ""
    while ($i -lt $hexString.Length) {
        $highNibble = [Convert]::ToInt32($hexString.Substring($i, 1), 16)
        $lowNibble = [Convert]::ToInt32($hexString.Substring($i + 1, 1), 16)
        $byteVal = ($highNibble -band 0xF0) -shl 4 -bor ($lowNibble -band 0x0F)
        $bytes += $byteVal
        $i += 2
    }
    return $bytes
}

function ConvertTo-String {
    param([byte[]]$bytes)
    $result = ""
    for ($i = 0; $i -lt $bytes.Length; $i++) {
        if ($bytes[$i] -le 127 -and $bytes[$i] -ge 32) {
            $result += [char]$bytes[$i]
        } else {
            $result += "?"
        }
    }
    return $result
}

function ConvertFrom-String {
    param([string]$str)
    $result = [byte[]]($str)
    return $result
}

# Packet structures
function New-HandshakePacket {
    $magic = 0x56414C4F  # "VALO"
    $type = 0  # HANDSHAKE
    
    $packet = New-Object byte[] 16
    [BitConverter]::SetBytes($packet, 0, 4, $magic, False)
    [BitConverter]::SetBytes($packet, 4, 1, $type, False)
    [BitConverter]::SetBytes($packet, 5, 1, 0, False)  # player_count
    
    return $packet
}

function New-ESPDataPacket {
    param([int]$playerCount)
    
    $magic = 0x56414C4F  # "VALO"
    $type = 1  # ESP_DATA
    
    $packet = New-Object byte[] 32
    [BitConverter]::SetBytes($packet, 0, 4, $magic, False)
    [BitConverter]::SetBytes($packet, 4, 1, $type, False)
    [BitConverter]::SetBytes($packet, 5, 1, $playerCount, False)
    
    return $packet
}

function New-AIMDataPacket {
    $magic = 0x56414C4F  # "VALO"
    $type = 2  # AIM_DATA
    
    $packet = New-Object byte[] 24
    [BitConverter]::SetBytes($packet, 0, 4, $magic, False)
    [BitConverter]::SetBytes($packet, 4, 1, $type, False)
    [BitConverter]::SetBytes($packet, 5, 1, 85, False)  # headshot_percent
    [BitConverter]::SetBytes($packet, 6, 1, 15, False)  # smoothing_factor
    [BitConverter]::SetBytes($packet, 7, 4, 1200, False) # target_x
    [BitConverter]::SetBytes($packet, 11, 4, 900, False) # target_y
    
    return $packet
}

function New-FEEDBACKPacket {
    $fps = 144
    $latency = 5
    
    $packet = New-Object byte[] 12
    [BitConverter]::SetBytes($packet, 0, 4, 0x56414C4F, False)  # magic
    [BitConverter]::SetBytes($packet, 4, 1, 5, False)  # type (FEEDBACK)
    [BitConverter]::SetBytes($packet, 5, 4, $fps, False)
    [BitConverter]::SetBytes($packet, 9, 4, $latency, False)
    
    return $packet
}

function CreatePing {
    $tickCount = [System.Diagnostics.Stopwatch]::GetTimestamp()
    $packet = "PING:" + $tickCount
    
    return $packet
}

function CreatePong {
    $respTime = [System.Diagnostics.Stopwatch]::GetTimestamp()
    $packet = "PONG:" + $respTime
    
    return $packet
}

# Connect to daemon
Write-Host "[*] Connecting to daemon at $DaemonHost:$DaemonPort..."

try {
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    
    $networkStream = $client.GetStream()
    $encoder = New-Object System.Text.ASIIEncoding
    
    Write-Host "[+] Connected successfully!"
    Write-Host ""
    
    # Test connection
    $testPacket = "TEST:Hello from Client"
    $bytes = $encoder.GetBytes($testPacket)
    
    $networkStream.Write($bytes, 0, $bytes.Length)
    Write-Host "[*] Sent test packet: $testPacket"
    
    # Read response
    $buffer = New-Object byte[] 1024
    $bytesRead = $networkStream.Read($buffer, 0, $buffer.Length)
    $response = $encoder.GetString($buffer, 0, $bytesRead)
    
    Write-Host "[*] Response: $response"
    
} catch {
    Write-Host "ERROR: Failed to connect to daemon" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
    exit 1
}
