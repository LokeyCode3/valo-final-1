# Valorant Stealth Client - PowerShell Version (Simplified)
# Connects to Windows Daemon on port 5000

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

Write-Host "========================================"
Write-Host "  Valorant Stealth Client - PowerShell"
Write-Host "========================================"
Write-Host ""

# Packet structures (simplified for testing)
function New-HandshakePacket {
    $packet = New-Object byte[] 16
    [byte[]](0x56, 0x41, 0x4C, 0x4F, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) | ForEach-Object {
        [Array]::Copy($packet, 0, 16, 0, 16)
    }
    return $packet
}

# Connect to daemon
Write-Host "[*] Connecting to daemon at ${DaemonHost}:${DaemonPort}..."

try {
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    
    $networkStream = $client.GetStream()
    $encoding = New-Object System.Text.UTF8Encoding
    
    Write-Host "[+] Connected successfully!"
    Write-Host ""
    
    # Send simple test message
    Write-Host "[*] Sending test message..."
    $testMessage = "Client Connected"
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($testMessage)
    
    $networkStream.Write($bytes, 0, $bytes.Length)
    Write-Host "[*] Sent: $testMessage"
    
    # Receive response
    $receiveBuffer = New-Object byte[] 1024
    $bytesReceived = $networkStream.Read($receiveBuffer, 0, $receiveBuffer.Length)
    
    if ($bytesReceived -gt 0) {
        $response = [System.Text.Encoding]::UTF8.GetString($receiveBuffer, 0, $bytesReceived)
        Write-Host "[*] Received: $response"
    } else {
        Write-Host "[!] No response from daemon"
    }
    
    # Send packet type test
    Write-Host ""
    Write-Host "[*] Sending ESP data packet..."
    $espMessage = "ESP_DATA:3_players"
    $bytes = [System.Text.Encoding]::UTF8.GetBytes($espMessage)
    $networkStream.Write($bytes, 0, $bytes.Length)
    Write-Host "[*] Sent: $espMessage"
    
    # Receive response
    Start-Sleep -Seconds 1
    $bytesReceived = $networkStream.Read($receiveBuffer, 0, $receiveBuffer.Length)
    if ($bytesReceived -gt 0) {
        $response = [System.Text.Encoding]::UTF8.GetString($receiveBuffer, 0, $bytesReceived)
        Write-Host "[*] Received: $response"
    }
    
    Write-Host ""
    Write-Host "[+] Connection test completed successfully!"
    
} catch {
    Write-Host "ERROR: Failed to connect to daemon" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
    Write-Host "Error: $($_.Exception.Message)"
    exit 1
} finally {
    try {
        $client.Close()
    } catch {}
}
