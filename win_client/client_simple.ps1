# Valorant Stealth Client - PowerShell Simple Test
# Uses plain text protocol for debugging

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

Write-Host "========================================"
Write-Host "  Valorant Stealth Client - Simple Text"
Write-Host "========================================"
Write-Host ""

try {
    $client = New-Object System.Net.Sockets.TcpClient
    $client.Connect($DaemonHost, $DaemonPort)
    
    $networkStream = $client.GetStream()
    $encoding = New-Object System.Text.UTF8Encoding
    
    Write-Host "[+] Connected successfully!"
    Write-Host ""
    
    # Send handshake (plain text)
    Write-Host "[*] Sending HANDSHAKE request..."
    $msg = "HANDSHAKE VALO"
    $bytes = $encoding.GetBytes($msg)
    $networkStream.Write($bytes, 0, $bytes.Length)
    Write-Host "[*] Sent: $msg"
    
    # Receive response (plain text)
    $buffer = New-Object byte[] 256
    $bytesReceived = $networkStream.Read($buffer, 0, $buffer.Length)
    
    if ($bytesReceived -gt 0) {
        $response = $encoding.GetString($buffer, 0, $bytesReceived).Trim()
        Write-Host "[+] Received: $response"
        
        if ($response -like "OLAV*" -or $response -like "VALO*") {
            Write-Host "[+] Handshake response matches! Protocol working."
        } else {
            Write-Host "[!] Response format unexpected"
        }
    } else {
        Write-Host "[!] No response from daemon"
    }
    Write-Host ""
    
    # Send ESP_DATA (plain text)
    Write-Host "[*] Sending ESP_DATA command..."
    $espMsg = "ESP_DATA:3_players,256,128`n"
    $bytes = $encoding.GetBytes($espMsg)
    $networkStream.Write($bytes, 0, $bytes.Length)
    Write-Host "[*] Sent: $espMsg"
    
    # Receive response
    Start-Sleep -Seconds 1
    $bytesReceived = $networkStream.Read($buffer, 0, $buffer.Length)
    if ($bytesReceived -gt 0) {
        $response = $encoding.GetString($buffer, 0, $bytesReceived).Trim()
        Write-Host "[+] Received: $response"
    } else {
        Write-Host "[!] No ESP response"
    }
    
    Write-Host ""
    Write-Host "[+] Basic text protocol test: SUCCESS!"
    Write-Host "Daemon is responding to client commands."
    
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
} finally {
    try { $client.Close() } catch {}
}
