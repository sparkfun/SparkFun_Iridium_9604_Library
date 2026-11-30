#!/usr/bin/env python3
# -*- coding: utf-8 -*-
#
# Multiple UDP Echo Server
#
# For the SparkFun Iridium 9604 Library example Example10_SocketPingPong_MultipleUDP
#
# Enter your computer's public IP address on the Iridium 9604. The 9604 sends "Ping" (binary 0x00 0x01 0x02 0x03),
# this server echoes it back, the 9604 replies "Pong" (binary 0x04 0x05 0x06 0x07), this server echoes that back,
# and so on.
#
# This server listens on NUM_PORTS consecutive UDP ports, starting at PORT_BASE, with one thread per port.
# Each datagram is sent back - unchanged - to the address and port it came from.
#
# Based on code by David Manouchehri. Threading added by PaulZC
#
# Requires Python 3.6 or later. No extra packages are needed.
#
# Usage:
#   python Multi_UDP_Echo.py                    (listen on ports 1200-1204, on all network interfaces)
#   python Multi_UDP_Echo.py --allow 203.0.113.0/24
#                                               (only echo datagrams from these addresses)
#   python Multi_UDP_Echo.py --help             (show all the options)
# Press Ctrl-C to stop.
#
# Security:
#   Forwarding a port on your router exposes this server to the whole internet - not only to your Iridium 9604.
#   Only forward the ports while you are testing, and remove the forwarding rule when you are done.
#   Use --allow to restrict which addresses are answered, if you know your mobile operator's public address range.
#   Each reply is never larger than the datagram that caused it, and datagrams larger than MAX_DATAGRAM are ignored.
#   The server only echoes data back. It never executes, stores or forwards anything it receives.

import argparse
import datetime
import ipaddress
import socket
import sys
import threading
import time

PORT_BASE = 1200      # The first UDP port. Change this with --base if required
NUM_PORTS = 5         # Listen on this many consecutive ports. Change this with --ports if required
MAX_DATAGRAM = 1024   # Datagrams larger than this are ignored. The Iridium 9604 examples send 4 bytes
RECV_SIZE = 65535     # Read the whole datagram. (On Windows, a too-small buffer causes an error)

printLock = threading.Lock()
stopEvent = threading.Event()  # Set when the server is stopping. The threads then exit quietly


def log(message):
    # Print a time-stamped message. The lock stops messages from different threads getting mixed up
    with printLock:
        print('{} {}'.format(datetime.datetime.now().strftime('%H:%M:%S.%f')[:-3], message), flush=True)


def describe(data):
    # Show the data as text if it is printable, otherwise as HEX (the Iridium 9604 example sends binary)
    if all((32 <= b < 127) or b in (9, 10, 13) for b in data):
        return repr(data.decode('ascii'))
    return 'HEX ' + ' '.join('{:02X}'.format(b) for b in data)


def isAllowed(address, allowedNetworks):
    if not allowedNetworks:
        return True
    try:
        ip = ipaddress.ip_address(address)
    except ValueError:
        return False
    return any(ip in network for network in allowedNetworks)


def echo(sock, port, allowedNetworks):
    # Receive datagrams on one port and send each one back to where it came from. Runs in its own thread
    while not stopEvent.is_set():
        try:
            payload, clientAddress = sock.recvfrom(RECV_SIZE)
            if stopEvent.is_set():
                return
        except ConnectionResetError:
            # Windows reports an ICMP "port unreachable" (from an earlier reply) as an error on the next receive.
            # It does not affect this socket. Ignore it and carry on
            continue
        except OSError as e:
            if stopEvent.is_set():  # The socket was closed because the server is stopping
                return
            log('Port {} : receive error : {}'.format(port, e))
            time.sleep(1)
            continue
        client = '{}:{} -> port {}'.format(clientAddress[0], clientAddress[1], port)
        if not isAllowed(clientAddress[0], allowedNetworks):
            log('{} : address not allowed - ignored'.format(client))
            continue
        if len(payload) > MAX_DATAGRAM:
            log('{} : {} bytes is too large - ignored'.format(client, len(payload)))
            continue
        log('{} : {} bytes : {} : echoing'.format(client, len(payload), describe(payload)))
        try:
            sock.sendto(payload, clientAddress)
        except OSError as e:
            log('{} : send error : {}'.format(client, e))


def openSocket(host, port):
    # Create the UDP socket (IPv4)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    if sys.platform == 'win32':
        # On Windows, SO_REUSEADDR would let another program take over the port. Ask for exclusive use instead
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
        # Stop Windows reporting ICMP "port unreachable" messages as receive errors
        if hasattr(socket, 'SIO_UDP_CONNRESET'):
            sock.ioctl(socket.SIO_UDP_CONNRESET, False)
    sock.bind((host, port))
    return sock


def main():
    parser = argparse.ArgumentParser(description='Multiple UDP Echo Server for the Iridium 9604 socket ping-pong example')
    parser.add_argument('--host', default='0.0.0.0',
                        help='local IP address to listen on (default: 0.0.0.0 = all network interfaces)')
    parser.add_argument('--base', type=int, default=PORT_BASE, help='first UDP port (default: %(default)s)')
    parser.add_argument('--ports', type=int, default=NUM_PORTS, help='number of consecutive ports (default: %(default)s)')
    parser.add_argument('--allow', default='',
                        help='only echo datagrams from these addresses or networks, separated by commas '
                             '(e.g. 203.0.113.7,198.51.100.0/24). Default: echo all')
    args = parser.parse_args()

    if not 1 <= args.ports <= 16 or not 1 <= args.base or args.base + args.ports - 1 > 65535:
        parser.error('the ports must be in the range 1-65535, and --ports must be 1-16')
    try:
        allowedNetworks = [ipaddress.ip_network(a.strip(), strict=False) for a in args.allow.split(',') if a.strip()]
    except ValueError as e:
        parser.error('--allow: {}'.format(e))

    # Open all the sockets first, so any error (e.g. port already in use) is reported straight away
    sockets = []
    for port in range(args.base, args.base + args.ports):
        try:
            sockets.append((openSocket(args.host, port), port))
        except OSError as e:
            sys.exit('Could not listen on {}:{} : {}'.format(args.host, port, e))

    threads = []
    for sock, port in sockets:
        thread = threading.Thread(target=echo, args=(sock, port, allowedNetworks), daemon=True)
        thread.start()
        threads.append(thread)

    log('UDP echo server listening on {} ports {}-{}'.format(args.host, args.base, args.base + args.ports - 1))
    if allowedNetworks:
        log('Only echoing datagrams from: {}'.format(', '.join(str(n) for n in allowedNetworks)))
    log('Press Ctrl-C to stop')

    # Keep the main thread alive. (The echo threads are daemon threads: they stop when the main thread ends.)
    # time.sleep lets Ctrl-C work on Windows too
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        # Stop the threads before Python shuts down. (A thread still printing during shutdown can crash Python)
        stopEvent.set()
        for sock, port in sockets:
            try:
                sock.shutdown(socket.SHUT_RDWR)  # Wakes the blocked recvfrom on Linux / macOS
            except OSError:
                pass
            sock.close()  # Wakes the blocked recvfrom on Windows
        for thread in threads:
            thread.join(timeout=2)
        log('Stopped')


if __name__ == '__main__':
    main()
