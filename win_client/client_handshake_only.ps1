# Valorant Stealth Client - Handshake Only Test

$DaemonHost = "127.0.0.1"
$DaemonPort = 5000

Write-Host "========================================"
Write-Host "  Valorant Stealth Client - Handshake Test"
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
    Start-Sleep -Milliseconds 100
    $buffer = New-Object byte[] 256
    $bytesReceived = $networkStream.Read($buffer, 0, $buffer.Length)
    
    if ($bytesReceived -gt 0) {
        $response = $encoding.GetString($buffer, 0, $bytesReceived).Trim()
        Write-Host "[+] Received: $response"
        
        if ($response -like "OLAV*" -or $response -like "VALO*") {
            Write-Host "[+] Handshake response matches! Protocol working."
            Write-Host ""
            Write-Host "[+] Connection test: SUCCESS!"
            Write-Host "Daemon is ready for client commands."
            return
        } else {
            Write-Host "[!] Response format unexpected"
        }
    } else {
        Write-Host "[!] No response from daemon"
        return
    }
    
} catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host "Make sure ValorantDaemon.exe is running on port 5000"
} finally {
    try { $client.Close() } catch {}
}
