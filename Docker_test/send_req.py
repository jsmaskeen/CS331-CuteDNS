#!/usr/bin/env python3
import socket, random

def build_dns_query(name="example.com"):
    txid = random.randint(0, 0xffff)
    header = txid.to_bytes(2,'big') + (0x0100).to_bytes(2,'big') + (1).to_bytes(2,'big') + (0).to_bytes(2,'big') + (0).to_bytes(2,'big') + (0).to_bytes(2,'big')
    labels = b''.join((len(lbl).to_bytes(1,'big') + lbl.encode() for lbl in name.split('.')))
    qname = labels + b'\x00'
    question = qname + (1).to_bytes(2,'big') + (1).to_bytes(2,'big')
    return header + question, txid

pkt, txid = build_dns_query("example.com")
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.settimeout(2.0)
target = ("127.0.0.1", 1053)   # <-- host port we mapped above
sock.sendto(pkt, target)
try:
    resp, addr = sock.recvfrom(4096)
    print("Got response", len(resp), "bytes from", addr)
except socket.timeout:
    print("No response (but packet was sent).")
sock.close()
