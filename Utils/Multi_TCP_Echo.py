#!/usr/bin/env python3
# -*- coding: utf-8 -*-
#
# Multiple TCP Echo Server
#
# For the SparkFun Iridium 9604 Library examples:
#   Example10_SocketPingPong, Example10_SocketPingPong_BinaryTCP and Example10_SocketPingPong_MultipleTCP
#
# Choose "Ping" on the Iridium 9604 and enter your computer's public IP address. The 9604 sends "Ping", this server
# echoes it back, the 9604 replies "Pong", this server echoes that back, and so on.
#
# This server listens on NUM_PORTS consecutive TCP ports, starting at PORT_BASE. Each client connection is handled
# in its own thread. A connection is closed when the client closes it, when the client sends "quit", or after
# SOCKET_TIMEOUT seconds of inactivity.
#
# Based on the third example from: https://rosettacode.org/wiki/Echo_server#Python
#
# Requires Python 3.6 or later. No extra packages are needed.
#
# Usage:
#   python Multi_TCP_Echo.py                    (listen on ports 1200-1204, on all network interfaces)
#   python Multi_TCP_Echo.py --ports 1          (listen on port 1200 only)
#   python Multi_TCP_Echo.py --allow 203.0.113.0/24
#                                               (only accept connections from these addresses)
#   python Multi_TCP_Echo.py --help             (show all the options)
# Press Ctrl-C to stop.
#
# Security:
#   Forwarding a port on your router exposes this server to the whole internet - not only to your Iridium 9604.
#   Only forward the ports while you are testing, and remove the forwarding rule when you are done.
#   Use --allow to restrict which addresses may connect, if you know your mobile operator's public address range.
#   The server only echoes data back. It never executes, stores or forwards anything it receives.

import argparse
import datetime
import ipaddress
import socket
import sys
import threading
import time

PORT_BASE = 1200      # The first TCP port. Change this with --base if required
NUM_PORTS = 5         # Listen on this many consecutive ports. Change this with --ports if required
SOCKET_TIMEOUT = 30   # Close a connection after this many seconds of inactivity. Change this with --timeout
MAX_CLIENTS = 16      # Refuse new connections when this many are already open
RECV_SIZE = 1024      # Read up to this many bytes at a time

clientCount = 0
clientCountLock = threading.Lock()
clients = set()  # The open client connections and their threads, so they can be closed when the server stops
printLock = threading.Lock()
stopEvent = threading.Event()  # Set when the server is stopping. The threads then exit quietly


def log(message):
    # Print a time-stamped message. The lock stops messages from different threads getting mixed up
    with printLock:
        print('{} {}'.format(datetime.datetime.now().strftime('%H:%M:%S.%f')[:-3], message), flush=True)


def describe(data):
    # Show the data as text if it is printable, otherwise as HEX (for the binary examples)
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


def closeConnection(connection):
    try:
        connection.shutdown(socket.SHUT_RDWR)
    except OSError:
        pass  # The client may have closed the connection already
    connection.close()


def handleEcho(connection, clientAddress, port, timeout):
    # Read the data sent by one client and echo it back. Runs in its own thread (one thread per client)
    global clientCount
    client = '{}:{} -> port {}'.format(clientAddress[0], clientAddress[1], port)
    connection.settimeout(timeout)
    try:
        while True:
            data = connection.recv(RECV_SIZE)
            if not data:  # recv returns no data when the client has closed the connection
                if not stopEvent.is_set():
                    log('{} : disconnected by client'.format(client))
                break
            if data.strip().lower() == b'quit':  # Close the connection if "quit" is received
                log('{} : quit received - disconnecting'.format(client))
                break
            log('{} : {} bytes : {}'.format(client, len(data), describe(data)))
            connection.sendall(data)  # Echo the data back to the client. sendall sends all of it
    except socket.timeout:
        log('{} : no data for {} seconds - disconnecting'.format(client, timeout))
    except OSError as e:  # E.g. the connection was reset
        if not stopEvent.is_set():  # (When the server is stopping, the connection is closed deliberately)
            log('{} : connection error : {}'.format(client, e))
    finally:
        closeConnection(connection)
        with clientCountLock:
            clientCount -= 1
            clients.discard((connection, threading.current_thread()))


def listen(listener, port, timeout, allowedNetworks):
    # Wait for connections on one port. Each new connection is handed to its own thread, so the listening socket
    # is not blocked and can accept new clients
    global clientCount
    while not stopEvent.is_set():
        try:
            connection, clientAddress = listener.accept()
        except OSError as e:
            if stopEvent.is_set():  # The listening socket was closed because the server is stopping
                return
            log('Port {} : accept failed : {}'.format(port, e))
            time.sleep(1)
            continue
        if not isAllowed(clientAddress[0], allowedNetworks):
            log('{}:{} -> port {} : address not allowed - connection refused'.format(clientAddress[0], clientAddress[1], port))
            closeConnection(connection)
            continue
        with clientCountLock:
            tooMany = clientCount >= MAX_CLIENTS
            if not tooMany:
                clientCount += 1
        if tooMany:
            log('{}:{} -> port {} : too many connections - connection refused'.format(clientAddress[0], clientAddress[1], port))
            closeConnection(connection)
            continue
        log('{}:{} -> port {} : connected'.format(clientAddress[0], clientAddress[1], port))
        # daemon=True makes sure the thread stops when the main program stops
        thread = threading.Thread(target=handleEcho, args=(connection, clientAddress, port, timeout), daemon=True)
        with clientCountLock:
            clients.add((connection, thread))
        thread.start()


def openListener(host, port):
    # Create the listening socket (IPv4, TCP)
    listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    if sys.platform == 'win32':
        # On Windows, SO_REUSEADDR would let another program take over the port. Ask for exclusive use instead
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
    else:
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    listener.bind((host, port))
    listener.listen(10)  # Allow up to 10 clients waiting to be accepted
    return listener


def main():
    parser = argparse.ArgumentParser(description='Multiple TCP Echo Server for the Iridium 9604 socket ping-pong examples')
    parser.add_argument('--host', default='0.0.0.0',
                        help='local IP address to listen on (default: 0.0.0.0 = all network interfaces)')
    parser.add_argument('--base', type=int, default=PORT_BASE, help='first TCP port (default: %(default)s)')
    parser.add_argument('--ports', type=int, default=NUM_PORTS, help='number of consecutive ports (default: %(default)s)')
    parser.add_argument('--timeout', type=float, default=SOCKET_TIMEOUT,
                        help='close a connection after this many seconds of inactivity (default: %(default)s)')
    parser.add_argument('--allow', default='',
                        help='only accept connections from these addresses or networks, separated by commas '
                             '(e.g. 203.0.113.7,198.51.100.0/24). Default: accept all')
    args = parser.parse_args()

    if not 1 <= args.ports <= 16 or not 1 <= args.base or args.base + args.ports - 1 > 65535:
        parser.error('the ports must be in the range 1-65535, and --ports must be 1-16')
    try:
        allowedNetworks = [ipaddress.ip_network(a.strip(), strict=False) for a in args.allow.split(',') if a.strip()]
    except ValueError as e:
        parser.error('--allow: {}'.format(e))

    # Open all the listening sockets first, so any error (e.g. port already in use) is reported straight away
    listeners = []
    for port in range(args.base, args.base + args.ports):
        try:
            listeners.append((openListener(args.host, port), port))
        except OSError as e:
            sys.exit('Could not listen on {}:{} : {}'.format(args.host, port, e))

    threads = []
    for listener, port in listeners:
        thread = threading.Thread(target=listen, args=(listener, port, args.timeout, allowedNetworks), daemon=True)
        thread.start()
        threads.append(thread)

    log('TCP echo server listening on {} ports {}-{}'.format(args.host, args.base, args.base + args.ports - 1))
    if allowedNetworks:
        log('Only accepting connections from: {}'.format(', '.join(str(n) for n in allowedNetworks)))
    else:
        log('WARNING: {} any address. If a router port is forwarded to this computer, anyone on the internet'.format('Accepting connections from'))
        log('         can reach this server - internet scanners usually find an open port within minutes or hours.')
        log('         Use --allow to restrict this (e.g. --allow 203.0.113.0/24), and delete the port forwarding rule')
        log('         when you are done.')
    log('Press Ctrl-C to stop')

    # Keep the main thread alive. (The listening threads are daemon threads: they stop when the main thread ends.)
    # time.sleep lets Ctrl-C work on Windows too
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        pass
    finally:
        # Stop the threads before Python shuts down. (A thread still printing during shutdown can crash Python)
        stopEvent.set()
        for listener, port in listeners:
            try:
                listener.shutdown(socket.SHUT_RDWR)  # Wakes the blocked accept on Linux
            except OSError:
                pass
            listener.close()  # Wakes the blocked accept on Windows
        with clientCountLock:
            openClients = list(clients)
        for connection, thread in openClients:
            closeConnection(connection)  # This makes the blocked recv return
        for thread in threads + [thread for connection, thread in openClients]:
            thread.join(timeout=2)
        log('Stopped')


if __name__ == '__main__':
    main()
