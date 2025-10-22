# Packet Capture Tutorial

## Overview

This tutorial walks through the `basic_pcap.c` example, demonstrating how to capture network packets using the libpcap library. This is the foundation for network monitoring and analysis.

## Learning Objectives

After completing this tutorial, you will understand:
- How to open network interfaces for packet capture
- Basic packet structure and headers
- How to parse Ethernet, IP, TCP, and UDP headers
- Error handling in network programming
- Packet statistics and performance measurement

## Prerequisites

- Basic understanding of C programming
- Fundamental knowledge of network protocols (TCP/IP)
- Linux/Unix system with root privileges for packet capture

## Step-by-Step Guide

### Step 1: Understanding libpcap

libpcap is a portable C library for network traffic capture. It provides:
- Platform-independent packet capture API
- Packet filtering capabilities (BPF)
- High-performance packet processing

### Step 2: Program Structure Analysis

#### Main Components:
1. **Global Variables** - Handle shutdown and statistics
2. **Signal Handler** - Graceful shutdown on Ctrl+C
3. **Statistics Structure** - Track packet counts and types
4. **Header Processing Functions** - Parse different protocol layers
5. **Packet Handler Callback** - Main packet processing function
6. **Main Function** - Setup and capture loop

#### Key Data Structures:

```c
/* Packet statistics tracking */
typedef struct {
    int total_packets;
    int tcp_packets;
    int udp_packets;
    int icmp_packets;
    int other_packets;
    size_t total_bytes;
    time_t start_time;
    time_t end_time;
} packet_stats_t;
```

### Step 3: Setting Up Packet Capture

#### Device Selection:
```c
/* Find network device if not specified */
device = pcap_lookupdev(errbuf);
```

#### Opening Device:
```c
/* Open the device for packet capture */
handle = pcap_open_live(device, BUFSIZ, 1, 1000, errbuf);
```

**Parameters explained:**
- `device`: Network interface name
- `BUFSIZ`: Snapshot length (bytes to capture per packet)
- `1`: Promiscuous mode (capture all packets)
- `1000`: Read timeout (milliseconds)
- `errbuf`: Error buffer for messages

### Step 4: Packet Filtering (Optional)

libpcap supports Berkeley Packet Filter (BPF) for efficient packet filtering:

```c
/* Compile and apply filter if specified */
if (pcap_compile(handle, &fp, filter_expr, 0, mask) == -1) {
    fprintf(stderr, "Error compiling filter: %s\n", pcap_geterr(handle));
}

if (pcap_setfilter(handle, &fp) == -1) {
    fprintf(stderr, "Error setting filter: %s\n", pcap_geterr(handle));
}
```

**Example filters:**
- `"tcp port 80"` - HTTP traffic only
- `"host 192.168.1.1"` - Traffic to/from specific host
- `"not port 22"` - All traffic except SSH

### Step 5: The Packet Handler Callback

The callback function processes each captured packet:

```c
void packet_handler(u_char *user_data, const struct pcap_pkthdr *pkthdr, const u_char *packet)
```

**Parameters:**
- `user_data`: User-defined data (statistics structure)
- `pkthdr`: Packet header information
- `packet`: Raw packet data

### Step 6: Parsing Protocol Headers

#### Ethernet Header:
```c
struct ether_header {
    u_int8_t ether_dhost[6];  // Destination MAC
    u_int8_t ether_shost[6];  // Source MAC
    u_int16_t ether_type;     // Protocol type
};
```

#### IP Header:
```c
struct ip {
    u_int8_t ip_v;        // Version
    u_int8_t ip_hl;       // Header length
    u_int8_t ip_tos;      // Type of service
    u_short ip_len;       // Total length
    u_short ip_id;        // Identification
    u_short ip_off;       // Fragment offset
    u_int8_t ip_ttl;      // Time to live
    u_int8_t ip_p;        // Protocol
    u_short ip_sum;       // Checksum
    struct in_addr ip_src; // Source IP
    struct in_addr ip_dst; // Destination IP
};
```

#### TCP Header:
```c
struct tcphdr {
    u_short th_sport;    // Source port
    u_short th_dport;    // Destination port
    tcp_seq th_seq;      // Sequence number
    tcp_seq th_ack;      // Acknowledgment number
    u_int8_t th_off;     // Data offset
    u_int8_t th_flags;   // Control flags
    u_short th_win;      // Window size
    u_short th_sum;      // Checksum
    u_short th_urp;      // Urgent pointer
};
```

### Step 7: Starting Packet Capture

```c
/* Start packet capture loop */
int result = pcap_loop(handle, max_packets, packet_handler, (u_char *)&stats);
```

**Parameters:**
- `handle`: pcap handle
- `max_packets`: Maximum packets to capture (0 = unlimited)
- `packet_handler`: Callback function
- `&stats`: User data passed to callback

### Step 8: Error Handling and Cleanup

Proper error handling is crucial:
```c
if (handle == NULL) {
    fprintf(stderr, "Error opening device %s: %s\n", device, errbuf);
    return 1;
}

/* Clean up */
pcap_close(handle);
```

## Compiling and Running

### Compilation:
```bash
# Compile with libpcap
gcc -o basic_pcap basic_pcap.c -lpcap

# Or use the provided Makefile
make basic_pcap
```

### Running Examples:

#### Basic Capture:
```bash
# Need root privileges for packet capture
sudo ./basic_pcap

# Capture on specific interface
sudo ./basic_pcap -i eth0

# Capture more packets
sudo ./basic_pcap -c 50
```

#### With Filtering:
```bash
# Capture only HTTP traffic
sudo ./basic_pcap -f "tcp port 80"

# Capture traffic to/from specific host
sudo ./basic_pcap -f "host 192.168.1.100"

# Capture all traffic except SSH
sudo ./basic_pcap -f "not port 22"
```

## Understanding the Output

### Sample Output:
```
=== Basic Packet Capture Example ===
Using device: eth0
Successfully opened device for capture
Starting packet capture (max 10 packets)...

=== Packet #1 ===
Timestamp: Thu Jan 11 15:30:45 2024
Capture Length: 74 bytes
Actual Length: 74 bytes
  Ethernet Header:
    Destination MAC: 00:11:22:33:44:55
    Source MAC: aa:bb:cc:dd:ee:ff
    Ether Type: 0x0800 (IPv4)
    IP Header:
      Version: 4
      Header Length: 20 bytes
      Type of Service: 0x00
      Total Length: 60 bytes
      Identification: 0x1234
      TTL: 64
      Protocol: 6 (TCP)
      Source IP: 192.168.1.100
      Destination IP: 192.168.1.1
      TCP Header:
        Source Port: 54321
        Destination Port: 80
        Sequence Number: 1001
        Acknowledgment Number: 2002
        Flags: SYN ACK
        Window Size: 64240
```

### Statistics Output:
```
=== Packet Capture Statistics ===
Capture Duration: 2.15 seconds
Total Packets: 10
TCP Packets: 6 (60.0%)
UDP Packets: 3 (30.0%)
ICMP Packets: 1 (10.0%)
Other Packets: 0 (0.0%)
Total Bytes: 1247 bytes
Average Packet Rate: 4.65 packets/second
Average Throughput: 580.00 bytes/second
```

## Common Issues and Solutions

### Permission Denied:
```bash
# Solution: Run with sudo or set capabilities
sudo ./basic_pcap
# Or:
sudo setcap cap_net_raw,cap_net_admin=eip ./basic_pcap
```

### Device Not Found:
```bash
# List available devices
tcpdump -D
# Or:
ip link show
```

### libpcap Not Found:
```bash
# Ubuntu/Debian:
sudo apt-get install libpcap-dev

# CentOS/RHEL:
sudo yum install libpcap-devel
```

## Performance Considerations

1. **Packet Loss**: Increase buffer size or use more efficient filtering
2. **CPU Usage**: Consider multi-threading for high-speed networks
3. **Memory Usage**: Process packets quickly to avoid buffer overflow
4. **Disk I/O**: Be careful when logging large amounts of packet data

## Next Steps

After mastering this basic example:
1. Study `filter_pcap.c` for advanced filtering
2. Learn about `threaded_capture.c` for multi-threaded processing
3. Explore protocol parsers for deeper packet analysis
4. Understand flow tracking and state management

## Exercises

1. **Modify the filter**: Add support for multiple filter expressions
2. **Add protocol support**: Implement parsing for additional protocols (ICMP, ARP)
3. **Performance measurement**: Add microsecond timing for processing
4. **Output formatting**: Implement JSON or XML output formats
5. **Error recovery**: Add retry logic for transient errors

This tutorial provides the foundation for network monitoring programming. Master these concepts before moving to more advanced topics.