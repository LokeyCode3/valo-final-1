#!/usr/bin/env python3
# Valorant Stealth Client - Python Simple Protocol Version
# Sends properly formatted packets (4-byte length header + data)

import socket
import struct
import sys
import time
from typing import Optional

# Protocol constants
PROTOCOL_MAGIC = 0x56414C4F  # "VALO"
DAEMON_HOST = "127.0.0.1"
DAEMON_PORT = 5000

class ValorantClient:
    def __init__(self, host: str, port: int):
        self.host = host
        self.port = port
        self.sock: Optional[socket.socket] = None
        self.connected = False

    def connect(self) -> bool:
        """Establish connection to daemon"""
        try:
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.sock.settimeout(5.0)
            self.sock.connect((self.host, self.port))
            self.connected = True
            print(f"[+] Connected to {self.host}:{self.port}")
            return True
        except Exception as e:
            print(f"[-] Connection failed: {e}")
            return False

    def send_packet(self, data: bytes) -> Optional[bytes]:
        """Send packet with 4-byte length header (little-endian)"""
        if not self.sock or not self.connected:
            return None

        try:
            # Create packet: 4-byte length + data
            length = len(data)
            packet = struct.pack('<I', length) + data
            
            self.sock.sendall(packet)
            
            # Receive response
            try:
                self.sock.settimeout(1.0)
                buffer = self.sock.recv(4096)
                if len(buffer) >= 4:
                    resp_len = struct.unpack('<I', buffer[:4])[0]
                    if resp_len > 0:
                        response = buffer[4:4+resp_len]
                        return response
            except socket.timeout:
                pass
            return None
            
        except Exception as e:
            print(f"[-] Send failed: {e}")
            return None

    def send_text_packet(self, text: str) -> Optional[bytes]:
        """Convenience method to send UTF-8 encoded text"""
        return self.send_packet(text.encode('utf-8'))

    def run(self):
        """Main client loop"""
        print("=" * 50)
        print("  Valorant Stealth Client - Binary Protocol")
        print("=" * 50)
        print()

        if not self.connect():
            return

        # Send handshake
        print("[*] Sending handshake...")
        self.send_text_packet("HANDSHAKE:VALO_CLIENT_V1")
        response = self.send_packet(b'')
        if response:
            print(f"[+] Daemon responded: {response}")

        print()
        print("==========================================")
        print("  Interactive Mode - Enter commands")
        print("==========================================")
        print()
        print("Commands:")
        print("  ESP [count]  - Send ESP data")
        print("  AIM          - Send AIM data")
        print("  SYSTEM       - Toggle FPS boost")
        print("  SKIN         - Send skin unlock")
        print("  PING         - Send ping")
        print("  QUIT         - Exit")
        print()

        while True:
            try:
                cmd = input("> ").strip().upper()
                
                if cmd == "QUIT":
                    print()
                    print("[*] Disconnecting...")
                    break
                
                elif cmd.startswith("ESP "):
                    count = int(cmd[4:])
                    response = self.send_text_packet(f"ESP_DATA:{count}")
                    if response:
                        print(f"[+] Response: {response[:50]}")
                    print(f"[+] Sent ESP data for {count} players")
                
                elif cmd == "AIM":
                    response = self.send_text_packet("AIM_DATA:HEADSHOT_85%:SMOOTH_15")
                    print("[+] Sent AIM data")
                
                elif cmd == "SYSTEM":
                    response = self.send_text_packet("SYSTEM_CMD:FPS_BOOST:1")
                    print("[+] Sent SYSTEM command")
                
                elif cmd == "SKIN":
                    response = self.send_text_packet("SKIN_UNLOCK:WEAPON_CHICKEN")
                    print("[+] Sent skin unlock")
                
                elif cmd == "PING":
                    timestamp = int(time.time())
                    response = self.send_text_packet(f"PING:{timestamp}")
                    print("[+] Sent ping")
                
                else:
                    print(f"[-] Unknown command: {cmd}")
                    
            except KeyboardInterrupt:
                print()
                print("[*] Interrupted")
                break
            except Exception as e:
                print(f"[-] Error: {e}")

        # Cleanup
        if self.sock:
            self.sock.close()
        print("[*] Goodbye!")


if __name__ == "__main__":
    client = ValorantClient(DAEMON_HOST, DAEMON_PORT)
    client.run()
