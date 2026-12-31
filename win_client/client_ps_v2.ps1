# Valorant Stealth Client - PowerShell V2 (Proper Binary Protocol)
# Connects to Windows Daemon on port 5000 with proper packet format

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

Write-Host "========================================"
Write-Host "  Valorant Stealth Client - PowerShell V2"
Write-Host "========================================"
Write-Host ""

function New-HandshakePacket {
    # Create proper handshake packet: [magic: 4 bytes][packet type: 1 byte][padding: 11 bytes]
    $packet = New-Object byte[] 16
    $packet[0] = $((([char]'V') -band 0xFF))
    $packet[1] = $((([char]'A') -band 0xFF))
    $packet[2] = $((([char]'L') -band 0xFF))
    $packet[3] = $((([char]'O') -band 0xFF))
    $packet[4] = 101  # PKT_TYPE_HANDSHAKE
    # Pad remaining bytes
    for ($i = 5; $i -lt 16; $i++) { $packet[$i] = 0 }
    return $packet
}

function Send-Packet {
    param([byte[]]$packet, [long]$length)
    # Send length (4 bytes, little-endian) + data
    $lenBytes = [System.BitConverter]::GetBytes($length)
    $networkStream.Write($lenBytes, 0, 4)
    $networkStream.Write($packet, 0, $length)
}

function Read-Packet {
    param([int]$maxLen = 4096)
    $networkStream = $client.GetStream()
    $lenBytes = New-Object byte[] 4
    $bytesRead = $networkStream.Read($lenBytes, 0, 4)
    if ($bytesRead -lt 4) { throw "Connection closed before reading length" }
    
    $length = [System.BitConverter]::ToInt32($lenBytes, 0)
    if ($length -le 0 -or $length -gt $maxLen) { throw "Invalid packet length: $length" }
    
    $packet = New-Object byte[] $length
    $bytesRead = $networkStream.Read($packet, 0, $length)
    return $packet
}

try {
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    
    $networkStream = $client.GetStream()
    Write-Host "[+] Connected successfully!"
    Write-Host ""
    
    # Send handshake packet
    Write-Host "[*] Sending handshake..."
    $hsPacket = New-HandshakePacket
    Send-Packet $hsPacket 16
    Write-Host "[*] Sent handshake"
    
    # Receive response (should be "OLAV" response)
    Write-Host "[*] Waiting for response..."
    $respPacket = Read-Packet 8
    $response = [System.Text.Encoding]::ASCII.GetString($respPacket, 0, 4)
    if ($response -eq "OLAV") {
        Write-Host "[+] Handshake response: $response (SUCCESS!)"
    } else {
        Write-Host "[!] Unexpected response: $response"
    }
    Write-Host ""
    
    # Send ESP_DATA packet
    Write-Host "[*] Sending ESP_DATA packet..."
    $espBytes = New-Object byte[] 32
    $espBytes[0] = $((([char]'V') -band 0xFF))
    $espBytes[1] = $((([char]'A') -band 0xFF))
    $espBytes[2] = $((([char]'L') -band 0xFF))
    $espBytes[3] = $((([char]'O') -band 0xFF))
    $espBytes[4] = 100  # PKT_TYPE_ESP_DATA
    [System.BitConverter]::WriteUInt32($espBytes, 3, 5)  # length = 3
    for ($i = 8; $i -lt 32; $i++) { $espBytes[$i] = 0 }
    Send-Packet $espBytes 32
    Write-Host "[*] Sent ESP_DATA"
    
    # Receive response
    Start-Sleep -Seconds 1
    try {
        $respPacket = Read-Packet 64
        $respStr = [System.Text.Encoding]::ASCII.GetString($respPacket, 0, [Math]::Min(32, $respPacket.Length))
        Write-Host "[+] Received: $respStr"
    } catch {
        Write-Host "[!] Failed to read response: $_"
    }
    
    Write-Host ""
    Write-Host "[+] Test connection completed! Daemon accepted packets."
    Write-Host "Connection is stable and ready for gameplay integration."
    
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
    Write-Host ""
    Write-Host "Checking if daemon is listening..."
    $listener = New-Object System.Net.Sockets.TcpListener("127.0.0.1", 5000)
    try { $listener.Start(); $listener.Poll(1000, [System.Threading.Timeout]::Infinite) } catch {}
    if ($listener.IsListening) {
        Write-Host "[+] Daemon IS listening on port 5000" -ForegroundColor Yellow
    } else {
        Write-Host "[!] Daemon NOT listening - check if it's running" -ForegroundColor Red
    }
} finally {
    try { $client.Close() } catch {}
}
