# Multi-Building Campus Network and Client-Server Communication

Computer Networks project covering campus network design and routing in Cisco Packet Tracer, TCP/UDP socket programming in C, and traffic analysis in Wireshark.

## Features

### Campus network (Cisco Packet Tracer)
- Three-building topology on the base network `172.20.2.0/24`
- VLSM addressing, VLANs 10, 20, 30 and 40, 802.1Q trunks and inter-VLAN routing
- Three routing stages: Static, RIPv2 and OSPF (with cost and alternate-path failover tests)
- Centralized DHCP relay, Static NAT and PAT

### TCP client-server (port 5000)
A multi-threaded server that handles several clients at once, with a mutex-protected request counter.

| Command | Result |
| --- | --- |
| `ECHO <text>` | Returns the text |
| `UPPER <text>` | Returns the text in uppercase |
| `TIME` | Returns the server date and time |
| `COUNT` | Returns the number of requests served |
| `QUIT` | Closes the client connection |

### UDP client-server (port 6000)
- Application-level sequence numbers and ACKs
- Detection of repeated and missing sequence numbers
- Simulated packet loss (every 4th sequence gets no reply)
- 2-second receive timeout on the client

## Project structure

```
CN_Proj/
├── Source_Files/      # TCP and UDP client/server code in C
├── Wireshark_files/   # TCP and UDP packet captures
├── Code_Outputs/      # Screenshots of outputs and topologies
├── CISCO Files/              # Packet Tracer files (Static, RIPv2, OSPF)
└── *.txt              # Router configuration commands
```

## Build and run

Requires Linux (e.g. Ubuntu) and GCC.

```bash
cd Source_Files
gcc -pthread tcp_server.c -o tcp_server
gcc tcp_client.c -o tcp_client
gcc udp_server.c -o udp_server
gcc udp_client.c -o udp_client
```

Start a server in one terminal and its client in another:

```bash
./tcp_server    # then ./tcp_client
./udp_server    # then ./udp_client
```

Restart the UDP server before each client run, because it remembers the highest sequence number it has seen.

Open the `.pkt` files with Cisco Packet Tracer and the `.pcapng` files with Wireshark. Useful filters: `tcp.port == 5000` and `udp.port == 6000`.

## Wireshark observations

| Feature | TCP | UDP |
| --- | --- | --- |
| Connection | 3-way handshake and FIN/ACK close | No setup or close |
| Reliability | Reliable, ordered byte stream | Best effort |
| Sequencing and timeouts | Handled by TCP | Handled by the application |
| Header size | 20+ bytes | 8 bytes |
