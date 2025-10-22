# Python Packet Analysis Tutorial with Scapy

## Overview

This tutorial walks through the `basic_scapy.py` example, demonstrating how to perform network packet capture and analysis using Python and the Scapy library. This example provides a foundation for network monitoring, security analysis, and traffic engineering.

## Learning Objectives

After completing this tutorial, you will understand:
- How to capture network packets programmatically
- Protocol layer analysis using Scapy
- Statistical analysis of network traffic
- Conversation tracking and flow analysis
- HTTP and DNS traffic inspection
- Data export and reporting techniques

## Prerequisites

- Python 3.7 or higher
- Basic understanding of network protocols (TCP/IP, HTTP, DNS)
- Linux/macOS system (Windows may have limitations)
- Root/administrator privileges for packet capture

## Step 1: Understanding Scapy

Scapy is a powerful Python library for network packet manipulation:
- **Packet Creation**: Craft custom packets for testing
- **Packet Capture**: Capture and analyze live network traffic
- **Protocol Support**: Support for hundreds of network protocols
- **Flexible Analysis**: Programmable packet analysis

### Installation

```bash
# Install Scapy
pip install scapy

# Or install full requirements
pip install -r requirements.txt
```

## Step 2: Program Structure Analysis

### Main Components:

1. **PacketAnalyzer Class**: Core analysis engine
2. **Packet Handler**: Processes individual packets
3. **Protocol Analyzers**: Extract protocol-specific information
4. **Statistics Collection**: Gathers and organizes metrics
5. **Report Generation**: Produces comprehensive analysis reports

### Key Data Structures:

```python
class PacketAnalyzer:
    def __init__(self, interface=None, filter_expr=None):
        self.interface = interface          # Network interface
        self.filter_expr = filter_expr      # BPF filter
        self.packets = []                   # Captured packets
        self.stats = {                      # Statistics dictionary
            'total_packets': 0,
            'protocols': Counter(),
            'sources': Counter(),
            'destinations': Counter(),
            'ports': Counter(),
            'packet_sizes': [],
            'conversations': defaultdict(list),
            'http_requests': [],
            'dns_queries': []
        }
```

## Step 3: Packet Capture Setup

### Interface Selection:
```python
# Automatic interface detection
sniff(iface=None, ...)  # Let Scapy choose best interface

# Specific interface
sniff(iface="eth0", ...)  # Use specific interface
```

### Packet Filtering:
```python
# BPF (Berkeley Packet Filter) expressions
filter_expr = "tcp port 80"        # HTTP traffic only
filter_expr = "host 192.168.1.1"   # Traffic to/from specific host
filter_expr = "not port 22"        # All traffic except SSH
```

### Capture Parameters:
```python
packets = sniff(
    iface=interface,      # Network interface
    filter=filter_expr,   # BPF filter
    count=packet_count,   # Number of packets (0 = unlimited)
    timeout=30,           # Timeout in seconds
    prn=packet_handler,   # Packet processing function
    store=False           # Don't store packets (save memory)
)
```

## Step 4: Packet Processing Pipeline

### Main Handler Function:
```python
def packet_handler(self, packet):
    """Process individual packets and extract relevant information."""

    # Basic statistics
    self.stats['total_packets'] += 1
    packet_size = len(packet)
    self.stats['packet_sizes'].append(packet_size)

    # Protocol analysis
    self._analyze_protocols(packet)

    # Conversation tracking
    self._track_conversations(packet)

    # Layer-specific analysis
    if packet.haslayer(IP):
        self._analyze_ip_layer(packet)

    if packet.haslayer(TCP):
        self._analyze_tcp_layer(packet)
```

### Protocol Detection:
```python
def _analyze_protocols(self, packet):
    """Identify and count different protocols in the packet."""

    if packet.haslayer(Ether):
        self.stats['protocols']['Ethernet'] += 1

    if packet.haslayer(IP):
        self.stats['protocols']['IPv4'] += 1
    elif packet.haslayer(IPv6):
        self.stats['protocols']['IPv6'] += 1

    if packet.haslayer(TCP):
        self.stats['protocols']['TCP'] += 1
    elif packet.haslayer(UDP):
        self.stats['protocols']['UDP'] += 1
```

## Step 5: Layer-Specific Analysis

### IP Layer Analysis:
```python
def _analyze_ip_layer(self, packet):
    """Extract IP layer information."""
    ip_layer = packet[IP]

    # Track source and destination addresses
    self.stats['sources'][ip_layer.src] += 1
    self.stats['destinations'][ip_layer.dst] += 1

    # Store IP-level information
    packet.info = {
        'src_ip': ip_layer.src,
        'dst_ip': ip_layer.dst,
        'ttl': ip_layer.ttl,
        'proto': ip_layer.proto,
        'id': ip_layer.id
    }
```

### TCP Layer Analysis:
```python
def _analyze_tcp_layer(self, packet):
    """Extract TCP layer information."""
    tcp_layer = packet[TCP]

    # Track port usage
    self.stats['ports'][f"{tcp_layer.sport}->{tcp_layer.dport}"] += 1

    # Store TCP-specific information
    packet.info.update({
        'src_port': tcp_layer.sport,
        'dst_port': tcp_layer.dport,
        'flags': str(tcp_layer.flags),
        'seq': tcp_layer.seq,
        'ack': tcp_layer.ack,
        'window': tcp_layer.window
    })
```

## Step 6: Application Protocol Analysis

### HTTP Request Analysis:
```python
def _analyze_http_request(self, packet):
    """Extract HTTP request information."""
    http_layer = packet[HTTPRequest]

    request_info = {
        'timestamp': packet.time,
        'method': http_layer.Method.decode() if http_layer.Method else 'UNKNOWN',
        'host': http_layer.Host.decode() if http_layer.Host else 'UNKNOWN',
        'path': http_layer.Path.decode() if http_layer.Path else '/',
        'user_agent': http_layer.User_Agent.decode() if http_layer.User_Agent else 'UNKNOWN',
        'src_ip': packet[IP].src if packet.haslayer(IP) else 'UNKNOWN',
        'dst_ip': packet[IP].dst if packet.haslayer(IP) else 'UNKNOWN'
    }

    self.stats['http_requests'].append(request_info)
```

### DNS Query Analysis:
```python
def _analyze_dns_packet(self, packet):
    """Extract DNS query and response information."""
    dns_layer = packet[DNS]

    if dns_layer.qr == 0:  # DNS Query
        for i in range(dns_layer.qdcount):
            qd = dns_layer.qd[i]
            query_info = {
                'timestamp': packet.time,
                'query_name': qd.qname.decode() if qd.qname else 'UNKNOWN',
                'query_type': qd.qtype,
                'src_ip': packet[IP].src if packet.haslayer(IP) else 'UNKNOWN'
            }
            self.stats['dns_queries'].append(query_info)
```

## Step 7: Conversation Tracking

### Conversation Identification:
```python
def _track_conversations(self, packet):
    """Track network conversations between endpoints."""

    if packet.haslayer(IP) and (packet.haslayer(TCP) or packet.haslayer(UDP)):
        ip_layer = packet[IP]

        if packet.haslayer(TCP):
            transport_layer = packet[TCP]
        else:
            transport_layer = packet[UDP]

        # Create unique conversation key
        key = (ip_layer.src, transport_layer.sport,
               ip_layer.dst, transport_layer.dport,
               ip_layer.proto)

        self.stats['conversations'][key].append(packet)
```

### Conversation Analysis:
- **Endpoint Pairs**: Track communication between hosts
- **Protocol**: TCP, UDP, or ICMP
- **Packet Count**: Measure conversation volume
- **Duration**: Track conversation lifespan

## Step 8: Statistical Analysis

### Basic Statistics:
```python
def print_basic_stats(self):
    """Print basic packet statistics."""

    total = self.stats['total_packets']
    duration = self.end_time - self.start_time

    print(f"Total Packets: {total}")
    print(f"Capture Duration: {duration:.2f} seconds")

    if duration > 0:
        print(f"Average Rate: {total/duration:.2f} packets/sec")

    if self.stats['packet_sizes']:
        avg_size = sum(self.stats['packet_sizes']) / len(self.stats['packet_sizes'])
        print(f"Average Packet Size: {avg_size:.1f} bytes")
```

### Protocol Distribution:
```python
def print_protocol_stats(self):
    """Print protocol distribution statistics."""

    total = sum(self.stats['protocols'].values())

    for protocol, count in self.stats['protocols'].most_common():
        percentage = (count / total) * 100
        print(f"{protocol:12}: {count:6} ({percentage:5.1f}%)")
```

## Step 9: Running the Example

### Basic Usage:
```bash
# Basic capture (requires root)
sudo python basic_scapy.py

# Capture on specific interface
sudo python basic_scapy.py -i eth0

# Capture specific traffic
sudo python basic_scapy.py -f "tcp port 80" -c 100
```

### Command Line Options:
```bash
# Show help
python basic_scapy.py --help

# Capture HTTP traffic
sudo python basic_scapy.py -f "tcp port 80 or tcp port 443" -c 50

# Capture traffic to/from specific host
sudo python basic_scapy.py -f "host 192.168.1.100" -t 60

# Export results to JSON
sudo python basic_scapy.py -c 200 -o network_stats.json

# Quiet mode (minimal output)
sudo python basic_scapy.py -c 100 -q
```

## Step 10: Understanding the Output

### Sample Output:
```
=== COMPREHENSIVE NETWORK ANALYSIS REPORT ===
Generated at: 2024-01-11 15:30:45

==============================
BASIC PACKET STATISTICS
==============================
Total Packets: 150
Capture Duration: 25.34 seconds
Average Rate: 5.92 packets/sec
Packet Size: Min=60, Avg=512.3, Max=1500 bytes

==============================
PROTOCOL DISTRIBUTION
==============================
Ethernet    :    150 (100.0%)
IPv4        :    150 (100.0%)
TCP         :    120 ( 80.0%)
UDP         :     25 ( 16.7%)
ICMP        :      5 (  3.3%)

==============================
TOP TALKERS
==============================
Top Sources:
  192.168.1.100:     45 packets
  192.168.1.1  :     30 packets
  8.8.8.8      :     20 packets

Top Destinations:
  192.168.1.1  :     50 packets
  192.168.1.100:     35 packets
  8.8.4.4      :     15 packets

Top Port Combinations:
  192.168.1.100:54321->192.168.1.1:53:     15 packets
  192.168.1.100:54322->192.168.1.1:80:     12 packets
```

## Step 11: Data Export

### JSON Export:
```python
def export_to_json(self, filename):
    """Export statistics to JSON file."""

    export_data = {
        'capture_info': {
            'interface': self.interface,
            'filter': self.filter_expr,
            'start_time': self.start_time,
            'total_packets': self.stats['total_packets']
        },
        'statistics': {
            'protocols': dict(self.stats['protocols']),
            'sources': dict(self.stats['sources']),
            'destinations': dict(self.stats['destinations'])
        },
        'http_requests': self.stats['http_requests'],
        'dns_queries': self.stats['dns_queries']
    }

    with open(filename, 'w') as f:
        json.dump(export_data, f, indent=2, default=str)
```

### Export Usage:
```bash
# Capture and export
sudo python basic_scapy.py -c 100 -o analysis_results.json

# View exported data
cat analysis_results.json | python -m json.tool
```

## Common Issues and Solutions

### Permission Denied:
```bash
# Solution: Run with sudo
sudo python basic_scapy.py

# Or set capabilities (Linux)
sudo setcap cap_net_raw,cap_net_admin=eip /usr/bin/python3
```

### Interface Not Found:
```bash
# List available interfaces
python -c "from scapy.all import *; print(conf.ifaces)"

# Or use system tools
ip link show
# or
ifconfig -a
```

### Scapy Installation Issues:
```bash
# Install system dependencies (Ubuntu/Debian)
sudo apt-get install python3-dev libpcap-dev

# Install Scapy with all dependencies
pip install scapy[complete]
```

## Performance Considerations

### Memory Usage:
- **Store=False**: Don't store packets in memory
- **Limited Capture**: Use count parameter to limit packets
- **Selective Processing**: Only process needed protocols

### Processing Speed:
- **Filter Early**: Use BPF filters to reduce packet volume
- **Optimize Handlers**: Keep packet processing functions efficient
- **Asynchronous Processing**: Consider threading for heavy analysis

## Advanced Extensions

### Real-time Monitoring:
```python
# Add real-time alerts
def check_anomalies(packet):
    if len(packet) > 8000:  # Jumbo packet
        print(f"ALERT: Large packet detected: {len(packet)} bytes")

# Use in packet handler
sniff(prn=lambda pkt: (packet_handler(pkt), check_anomalies(pkt)))
```

### Database Integration:
```python
import sqlite3

def save_to_database(stats):
    conn = sqlite3.connect('network_stats.db')
    cursor = conn.cursor()

    # Create tables
    cursor.execute('''CREATE TABLE IF NOT EXISTS packets
                      (timestamp REAL, src_ip TEXT, dst_ip TEXT, protocol TEXT)''')

    # Insert data
    # ... (database insertion logic)

    conn.commit()
    conn.close()
```

## Next Steps

After mastering this example:

1. **Advanced Filtering**: Learn complex BPF expressions
2. **Protocol Reversing**: Analyze custom protocols
3. **Security Analysis**: Implement threat detection
4. **Performance Monitoring**: Create network health dashboards
5. **Machine Learning**: Apply ML to traffic analysis

## Exercises

1. **Custom Protocols**: Add support for additional protocols
2. **Visualization**: Create real-time graphs with Matplotlib
3. **Alerting**: Implement threshold-based alerting
4. **Database**: Store results in SQLite or PostgreSQL
5. **Web Interface**: Create a Flask web dashboard
6. **Performance**: Profile and optimize packet processing

This tutorial provides a solid foundation for network packet analysis with Python and Scapy. Master these concepts before moving to more advanced network monitoring and security analysis topics.