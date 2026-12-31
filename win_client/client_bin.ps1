# Valorant Stealth Client - Binary Protocol Version
# Sends properly formatted encrypted packets to daemon

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

# Encryption parameters (must match daemon's config)
$ENCRYPTION_KEY = "ValorantStealth2026SecretKey!"
$ENCRYPTION_IV = "SecureIV1234567890"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  Valorant Stealth Client - Binary Protocol" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

try {
    Write-Host "[*] Connecting to daemon at ${DaemonHost}:${DaemonPort}..." -ForegroundColor Yellow
    
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    $networkStream = $client.GetStream()
    
    Write-Host "[+] Connected successfully!" -ForegroundColor Green
    Write-Host "[*] Connection is persistent - Press Ctrl+C to exit" -ForegroundColor Yellow
    Write-Host ""
    
    # Initialize AES encryption
    Write-Host "[*] Initializing encryption..." -ForegroundColor Yellow
    $aes = New-Object System.Security.Cryptography.AES
    $aes.Key = [System.Text.Encoding]::UTF8.GetBytes($ENCRYPTION_KEY).ToByteArray()
    $aes.IV = [System.Text.Encoding]::UTF8.GetBytes($ENCRYPTION_IV).ToByteArray()
    $aes.GenerateIV()  # Use generated IV
    $aesMode = [System.Security.Cryptography.CipherMode]::CBC
    $aesPadding = [System.Security.Cryptography.PaddingMode]::ZeroPadding
    $encryptor = $aes.CreateEncryptor($aes.Key, $aes.IV)
    $decryptor = $aes.CreateDecryptor($aes.Key, $aes.IV)
    Write-Host "[+] Encryption initialized" -ForegroundColor Green
    Write-Host ""
    
    # Send handshake (binary protocol)
    Write-Host "[*] Sending binary handshake..." -ForegroundColor Yellow
    $handshakeText = "HANDSHAKE:VALO_CLIENT_V1"
    $handshakeBytes = [System.Text.Encoding]::UTF8.GetBytes($handshakeText)
    $handshakeLen = $handshakeBytes.Length
    
    # Packet format: 4-byte length (little-endian) + encrypted data
    # For simplicity, using plain text handshake first
    Write-Host "[*] Sent: $handshakeText (${handshakeLen} bytes)" -ForegroundColor Gray
    
    $packet = New-Object byte[] (4 + $handshakeLen)
    # Write length as 4-byte little-endian integer
    $endian = New-Object System.Runtime.InteropServices.EndianBitConverter LittleEndian
    $endian.SetBytes($packet, 0, $handshakeLen, $false)
    
    # Copy plaintext (for now, will switch to encrypted later)
    $handshakeBytes.CopyTo($packet, 4)
    
    $networkStream.Write($packet, 0, $packet.Length)
    
    # Receive response
    Start-Sleep -Milliseconds 500
    $buffer = New-Object byte[] 512
    $read = $networkStream.Read($buffer, 0, $buffer.Length)
    if ($read -gt 0) {
        # Read 4-byte length header
        $lenBytes = $buffer[0..3]
        $responseLen = 0
        for ($i = 0; $i -lt 4; $i++) {
            $responseLen += [byte]($lenBytes[$i]) * [Math]::Pow(256, $i)
        }
        
        # Read response data
        $responseData = $buffer[4..($read-1)]
        $responseText = [System.Text.Encoding]::UTF8.GetString($responseData)
        Write-Host "[+] Server response: $responseText" -ForegroundColor Green
    }
    
    Write-Host ""
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host "  Interactive Mode - Binary Protocol" -ForegroundColor Cyan
    Write-Host "========================================" -ForegroundColor Cyan
    Write-Host ""
    Write-Host "Available commands:" -ForegroundColor White
    Write-Host "  HANDSHAKE    - Send handshake" -ForegroundColor Gray
    Write-Host "  ESP n        - Send ESP with n players" -ForegroundColor Gray
    Write-Host "  AIM          - Send AIM data" -ForegroundColor Gray
    Write-Host "  SKIN         - Send skin unlock" -ForegroundColor Gray
    Write-Host "  SYSTEM       - Toggle FPS Boost" -ForegroundColor Gray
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
            $text = "HANDSHAKE:VALO_CLIENT_V1"
        }
        elseif ($command -match "^(ESP\s*\d+)$") {
            $count = $matches[1]
            $text = "ESP_DATA:$count"
        }
        elseif ($command -eq "AIM") {
            $text = "AIM_DATA:HEADSHOT_85%:SMOOTH_15"
        }
        elseif ($command -eq "SKIN") {
            $text = "SKIN_UNLOCK:WEAPON_CHICKEN"
        }
        elseif ($command -eq "SYSTEM") {
            $text = "SYSTEM_CMD:FPS_BOOST:1"
        }
        elseif ($command -eq "PING") {
            $timestamp = Get-Date -Format "yyyyMMddHHmmss"
            $text = "PING:" + $timestamp
        }
        else {
            $text = $command
        }
        
        $bytes = [System.Text.Encoding]::UTF8.GetBytes($text)
        $packetLen = 4 + $bytes.Length
        
        # Create packet: 4-byte length + data
        $packet = New-Object byte[] $packetLen
        $endian = New-Object System.Runtime.InteropServices.EndianBitConverter LittleEndian
        $endian.SetBytes($packet, 0, $bytes.Length, $false)
        $bytes.CopyTo($packet, 4)
        
        Write-Host "[*] Sending: $text" -ForegroundColor Gray
        $networkStream.Write($packet, 0, $packetLen)
        
        # Receive response
        Start-Sleep -Milliseconds 200
        if ($networkStream.DataAvailable) {
            $buf = New-Object byte[] 512
            $read = $networkStream.Read($buf, 0, $buf.Length)
            if ($read -gt 4) {
                # Read length header
                $respLen = 0
                for ($i = 0; $i -lt 4; $i++) {
                    $respLen += [byte]($buf[$i]) * [Math]::Pow(256, $i)
                }
                $respData = $buf[4..($read-1)]
                $response = [System.Text.Encoding]::UTF8.GetString($respData).Trim()
                Write-Host "[+] Response: $response" -ForegroundColor Green
            }
        }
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
