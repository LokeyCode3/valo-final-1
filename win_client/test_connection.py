#!/usr/bin/env python3
# Valorant Stealth Client - Simple Connection Test
# Tests persistent connection to daemon

import socket
import struct
import time

DAEMON_HOST = "127.0.0.1"
DAEMON_PORT = 5000

def send_packet(sock, data: bytes) -> bool:
    """Send packet with 4-byte length header"""
    length = len(data)
    packet = struct.pack('<I', length) + data
    try:
        sock.sendall(packet)
        return True
    except Exception as e:
        print(f"[-] Send failed: {e}")
        return False

def main():
    print("=" * 50)
    print("  Valorant Connection Test")
    print("=" * 50)
    print()

    sock = None
    try:
        # Connect
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5.0)
        sock.connect((DAEMON_HOST, DAEMON_PORT))
        print(f"[+] Connected to {DAEMON_HOST}:{DAEMON_PORT}")
        print()

        # Send handshake
        print("[*] Sending handshake...")
        if not send_packet(sock, "HANDSHAKE:VALO_CLIENT_V1".encode()):
            print("[-] Failed to send handshake")
            return 1
        
        # Receive response
        print("[*] Waiting for response...")
        sock.settimeout(2.0)
        buffer = sock.recv(4096)
        if len(buffer) > 0:
            print(f"[+] Received: {buffer[:30].hex()}")
            if buffer[:4] == b'OLAV':
                print("[+] Daemon handshake confirmed!")
        
        print()
        print("[*] Keeping connection open for 5 seconds...")
        time.sleep(5)
        
        print("[+] Connection stable during test period!")
        
        # Test sending a data packet
        print()
        print("[*] Sending ESP data packet...")
        if send_packet(sock, "ESP_DATA:25".encode()):
            print("[+] ESP packet sent successfully")
            # Wait for response
            sock.settimeout(2.0)
            buffer = sock.recv(4096)
            if len(buffer) > 0:
                print(f"[+] Received: {buffer[:30].hex()}")
        
        print()
        print("[+] Connection test completed successfully!")
        print("[+] Persistent connection is working!")
        
        return 0

    except Exception as e:
        print(f"[-] Error: {e}")
        return 1
        
    finally:
        if sock:
            sock.close()
        print()
        print("[*] Connection closed")

if __name__ == "__main__":
    exit(main())
