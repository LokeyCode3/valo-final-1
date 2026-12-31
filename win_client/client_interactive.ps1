# Valorant Stealth Client - Interactive Version (Binary Protocol)
# Sends properly formatted packets with 4-byte length header

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  Valorant Stealth Client - Binary Protocol" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

try {
    Write-Host "[*] Connecting to daemon at ${DaemonHost}:${DaemonPort}..." -ForegroundColor Yellow
    
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    $networkStream = $client.GetStream()
    $encoding = New-Object System.Text.UTF8Encoding
    
    Write-Host "[+] Connected successfully!" -ForegroundColor Green
    Write-Host "[*] Connection is persistent - Press Ctrl+C to exit" -ForegroundColor Yellow
    Write-Host ""
    
    function Send-Packet {
        param([string]$Text)
        $bytes = $encoding.GetBytes($Text)
        $packetLen = 4 + $bytes.Length
        $packet = New-Object byte[] $packetLen
        
        # Pack length as 4-byte little-endian integer
        $len = [System.Int32]$bytes.Length
        $packet[0] = [Byte]($len -band 0xFF)
        $packet[1] = [Byte]((($len -shl 8) -band 0xFF))
        $packet[2] = [Byte]((($len -shl 16) -band 0xFF))
        $packet[3] = [Byte]((($len -shl 24) -band 0xFF))
        
        $bytes.CopyTo($packet, 4)
        $networkStream.Write($packet, 0, $packetLen)
    }
    
    function Send-Command {
        param([string]$Command)
        Send-Packet -Text $Command
        
        Start-Sleep -Milliseconds 100
        
        $buffer = New-Object byte[] 512
        try {
            $read = $networkStream.Read($buffer, 0, $buffer.Length)
            if ($read -gt 4) {
                $respLen = 0
                for ($i = 0; $i -lt 4; $i++) {
                    $respLen += [byte]($buffer[$i]) * [Math]::Pow(256, $i)
                }
                if ($respLen -gt 0) {
                    $responseData = $buffer[4..($read-1)]
                    $responseText = $encoding.GetString($responseData).Trim()
                    if ($responseText) {
                        Write-Host "[+] Response: $responseText" -ForegroundColor Green
                    }
                }
            }
        } catch {}
    }
    
    # Send handshake
    Write-Host "[*] Sending handshake..." -ForegroundColor Yellow
    Send-Packet -Text "HANDSHAKE:VALO_CLIENT_V1"
    Write-Host "[*] Sent: HANDSHAKE:VALO_CLIENT_V1"
    
    Write-Host "[*] Waiting for daemon response..." -ForegroundColor Yellow
    Start-Sleep -Milliseconds 500
    $buffer = New-Object byte[] 512
    $read = $networkStream.Read($buffer, 0, $buffer.Length)
    if ($read -gt 4) {
        $respLen = 0
        for ($i = 0; $i -lt 4; $i++) {
            $respLen += [byte]($buffer[$i]) * [Math]::Pow(256, $i)
        }
        if ($respLen -gt 0) {
            $responseBytes = $buffer[4..($read-1)]
            $responseText = $encoding.GetString($responseBytes).Trim()
            Write-Host "[+] Server response: $responseText" -ForegroundColor Green
        }
    }
    
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "  Interactive Mode" -ForegroundColor Cyan
    Write-Host "  Type commands to send to server" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "Available commands:" -ForegroundColor White
    Write-Host "  HANDSHAKE    - Send handshake" -ForegroundColor Gray
    Write-Host "  ESP_DATA n   - Send ESP with n players" -ForegroundColor Gray
    Write-Host "  AIM          - Send AIM data" -ForegroundColor Gray
    Write-Host "  SKIN         - Send skin unlock" -ForegroundColor Gray
    Write-Host "  PING         - Send ping" -ForegroundColor Gray
    Write-Host "  QUIT         - Disconnect" -ForegroundColor Gray
    Write-Host ""
    
    while ($true) {
        Write-Host "> " -NoNewline
        $command = Read-Host
        
        if ($command -eq "QUIT" -or $command -eq "exit") {
            Write-Host ""
            Write-Host "[*] Disconnecting..." -ForegroundColor Yellow
            break
        }
        
        if ($command -eq "HANDSHAKE") {
            $msg = "HANDSHAKE:VALO_CLIENT_V1"
        }
        elseif ($command -match "^(ESP_DATA)\s+(\d+)$") {
            $count = $matches[2]
            $msg = "ESP_DATA:$count"
        }
        elseif ($command -eq "AIM") {
            $msg = "AIM_DATA:HEADSHOT_85%:SMOOTH_15"
        }
        elseif ($command -eq "SKIN") {
            $msg = "SKIN_UNLOCK:WEAPON_CHICKEN"
        }
        elseif ($command -eq "PING") {
            $timestamp = Get-Date -Format "yyyyMMddHHmmss"
            $msg = "PING:" + $timestamp
        }
        else {
            $msg = $command
        }
        
        Send-Command -Command $msg
        Write-Host ""
    }
    
    Write-Host "[*] Goodbye!" -ForegroundColor Cyan
    
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
} finally {
    try {
        if ($client.Connected) { $client.Close() }
    } catch {}
}
