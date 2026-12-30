"""Network boot server for Raspberry Pi 3 Model B+ (ProxyDHCP + read-only TFTP).

The router keeps assigning IP addresses. This script only tells the Pi where to
download its boot files, so the LAN configuration does not have to change.

Usage: python tools/netboot.py [--ip PC_ADDRESS]
"""
import argparse
import socket
import struct
import sys
import threading
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FIRMWARE_DIR = ROOT / "rpi3_sd"
KERNEL = ROOT / "build" / "rpi3" / "kernel7.img"

# MAC prefixes used by Raspberry Pi boards; other PXE clients are ignored.
PI_MAC_PREFIXES = {bytes.fromhex(p) for p in ("b827eb", "dca632", "e45f01")}
DHCP_MAGIC = b"\x63\x82\x53\x63"

# PXE options the Pi boot ROM looks for: the menu entry "Raspberry Pi Boot".
_MENU = b"\x00\x00\x11Raspberry Pi Boot"
PXE_VENDOR_OPTIONS = (
    b"\x06\x01\x03" + b"\x0a\x04\x00PXE" + b"\x09" + bytes([len(_MENU)]) + _MENU + b"\xff"
)


def log(message):
    print(time.strftime("%H:%M:%S"), message, flush=True)


def parse_dhcp_options(packet):
    options = {}
    i = 240
    while i < len(packet) and packet[i] != 255:
        if packet[i] == 0:
            i += 1
            continue
        if i + 1 >= len(packet):
            break
        length = packet[i + 1]
        options[packet[i]] = packet[i + 2:i + 2 + length]
        i += 2 + length
    return options


def build_offer(packet, server_ip):
    """Return a ProxyDHCP offer for a Raspberry Pi PXE DISCOVER, otherwise None."""
    if len(packet) < 240 or packet[0] != 1 or packet[236:240] != DHCP_MAGIC:
        return None
    if packet[28:31] not in PI_MAC_PREFIXES:
        return None
    options = parse_dhcp_options(packet)
    if options.get(53) != b"\x01" or not options.get(60, b"").startswith(b"PXEClient"):
        return None

    server = socket.inet_aton(server_ip)
    reply = bytearray(240)
    reply[0:3] = b"\x02\x01\x06"       # BOOTREPLY, Ethernet, 6-byte MAC
    reply[4:8] = packet[4:8]           # Transaction ID
    reply[10:12] = b"\x80\x00"         # Broadcast flag
    reply[20:24] = server              # siaddr: the TFTP server
    reply[28:44] = packet[28:44]       # Client MAC
    reply[236:240] = DHCP_MAGIC

    def option(code, value):
        reply.extend(bytes([code, len(value)]) + value)

    option(53, b"\x02")                # DHCPOFFER
    option(54, server)
    option(60, b"PXEClient")
    if 97 in options:
        option(97, options[97])        # Echo the client UUID
    option(43, PXE_VENDOR_OPTIONS)
    reply.append(255)
    return bytes(reply).ljust(300, b"\x00")


def serve_dhcp(sock, server_ip):
    while True:
        try:
            packet, _ = sock.recvfrom(2048)
            offer = build_offer(packet, server_ip)
            if offer:
                sock.sendto(offer, ("255.255.255.255", 68))
                log(f"DHCP  boot offer sent to {packet[28:34].hex(':')}")
        except OSError as error:       # Windows reports ICMP errors here
            log(f"DHCP  {error}")


def resolve(name):
    """Map a requested TFTP name to a file, or None if it is not served."""
    name = name.replace("\\", "/").lstrip("/")
    if name == KERNEL.name:
        return KERNEL if KERNEL.is_file() else None
    base = FIRMWARE_DIR.resolve()
    path = (base / name).resolve()
    if base in path.parents and path.is_file():
        return path
    return None


def tftp_error(code, message):
    return struct.pack("!HH", 5, code) + message.encode() + b"\x00"


def send_and_wait(sock, client, packet, block):
    """Send a packet until the client acknowledges the block."""
    for _ in range(6):
        sock.sendto(packet, client)
        deadline = time.monotonic() + 1
        while (remaining := deadline - time.monotonic()) > 0:
            sock.settimeout(remaining)
            try:
                reply, sender = sock.recvfrom(2048)
            except socket.timeout:
                break
            if sender != client or len(reply) < 4:
                continue
            opcode, number = struct.unpack("!HH", reply[:4])
            if opcode == 5:
                return False           # Normal when the client only wants the size
            if opcode == 4 and number == block:
                return True
    raise TimeoutError("no acknowledgement")


def handle_read(server_ip, client, request):
    try:
        fields = request[2:].split(b"\x00")
        name = fields[0].decode("ascii", "replace")
        raw = [f.decode("ascii", "replace").lower() for f in fields[2:-1]]
        requested = dict(zip(raw[::2], raw[1::2]))

        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.bind((server_ip, 0))
            path = resolve(name)
            if path is None:
                sock.sendto(tftp_error(1, "File not found"), client)
                log(f"TFTP  not found: {name}")
                return
            data = path.read_bytes()   # Read every time, so new builds are picked up

            block_size = 512
            accepted = {}
            if "blksize" in requested:
                block_size = max(8, min(int(requested["blksize"]), 1468))
                accepted["blksize"] = block_size
            if "tsize" in requested:
                accepted["tsize"] = len(data)
            if accepted:
                oack = struct.pack("!H", 6) + b"".join(
                    f"{key}\0{value}\0".encode() for key, value in accepted.items())
                if not send_and_wait(sock, client, oack, 0):
                    return

            for index in range(len(data) // block_size + 1):
                block = (index + 1) & 0xFFFF
                chunk = data[index * block_size:(index + 1) * block_size]
                if not send_and_wait(sock, client, struct.pack("!HH", 3, block) + chunk, block):
                    log(f"TFTP  aborted by client: {name}")
                    return
            log(f"TFTP  sent {name} ({len(data)} bytes) to {client[0]}")
    except (OSError, ValueError) as error:
        log(f"TFTP  failed for {client[0]}: {error}")


def serve_tftp(sock, server_ip):
    while True:
        try:
            packet, client = sock.recvfrom(2048)
        except OSError as error:
            log(f"TFTP  {error}")
            continue
        if packet[:2] == b"\x00\x01":
            threading.Thread(
                target=handle_read, args=(server_ip, client, packet), daemon=True).start()
        elif packet[:2] == b"\x00\x02":
            sock.sendto(tftp_error(2, "Read only"), client)


def default_ip():
    """Address of the interface with the default route (sends no traffic)."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.connect(("192.0.2.1", 9))
        return sock.getsockname()[0]


def open_socket(ip, port):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    try:
        sock.bind((ip, port))
    except OSError as error:
        sys.exit(f"Cannot use UDP port {port} on {ip}: {error}")
    return sock


def main():
    parser = argparse.ArgumentParser(description="Raspberry Pi 3B+ network boot server")
    parser.add_argument("--ip", help="address of this PC on the Pi's LAN (default: auto)")
    server_ip = parser.parse_args().ip or default_ip()

    if not KERNEL.is_file():
        log(f"WARNING: {KERNEL} does not exist. Run build.bat first.")
    dhcp = open_socket(server_ip, 67)
    tftp = open_socket(server_ip, 69)
    threading.Thread(target=serve_dhcp, args=(dhcp, server_ip), daemon=True).start()
    threading.Thread(target=serve_tftp, args=(tftp, server_ip), daemon=True).start()
    log(f"Ready on {server_ip}. Power on the Raspberry Pi. Press Ctrl+C to stop.")
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        log("Stopped")


if __name__ == "__main__":
    main()
