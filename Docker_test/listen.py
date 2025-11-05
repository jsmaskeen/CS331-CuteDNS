import socket

HOST = "0.0.0.0"   # Listen on all interfaces
PORT = 53          # DNS port

# Create UDP socket
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((HOST, PORT))

print(f"[*] Listening for UDP packets on {HOST}:{PORT}")

while True:
    data, addr = sock.recvfrom(512)  # typical DNS packet size
    print(f"[+] Received {len(data)} bytes from {addr}")
    print(data.hex())  # show packet contents in hex
