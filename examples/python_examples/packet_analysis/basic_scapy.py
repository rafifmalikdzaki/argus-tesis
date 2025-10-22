#!/usr/bin/env python3
"""
Basic Network Packet Analysis with Scapy

This example demonstrates fundamental packet capture and analysis using Scapy.
It shows how to:
- Capture network packets programmatically
- Parse different protocol layers
- Extract meaningful information from packets
- Perform basic traffic analysis
- Visualize packet statistics

This is the foundation for network monitoring and security analysis using Python.
"""

from scapy.all import *
from scapy.layers.http import HTTPRequest, HTTPResponse
from scapy.layers.dns import DNS, DNSQR, DNSRR
import time
import json
from collections import defaultdict, Counter
from datetime import datetime
import argparse
import sys

class PacketAnalyzer:
    """
    Comprehensive packet analyzer for network traffic monitoring.

    This class provides methods for capturing, analyzing, and reporting
    on network traffic using Scapy.
    """

    def __init__(self, interface=None, filter_expr=None):
        """
        Initialize the packet analyzer.

        Args:
            interface (str): Network interface to capture on (None for any)
            filter_expr (str): BPF filter expression for packet filtering
        """
        self.interface = interface
        self.filter_expr = filter_expr
        self.packets = []
        self.stats = {
            'total_packets': 0,
            'protocols': Counter(),
            'sources': Counter(),
            'destinations': Counter(),
            'ports': Counter(),
            'packet_sizes': [],
            'timestamps': [],
            'conversations': defaultdict(list),
            'http_requests': [],
            'dns_queries': []
        }
        self.start_time = None
        self.end_time = None

    def packet_handler(self, packet):
        """
        Process individual packets and extract relevant information.

        This method is called for each captured packet and performs
        protocol-specific parsing and statistics collection.

        Args:
            packet: Scapy packet object
        """
        if not self.start_time:
            self.start_time = time.time()

        self.end_time = time.time()
        self.stats['total_packets'] += 1

        # Store packet for later analysis
        self.packets.append(packet)

        # Extract basic packet information
        packet_size = len(packet)
        self.stats['packet_sizes'].append(packet_size)
        self.stats['timestamps'].append(packet.time)

        # Protocol analysis
        self._analyze_protocols(packet)

        # Conversation tracking
        self._track_conversations(packet)

        # Layer-specific analysis
        if packet.haslayer(IP):
            self._analyze_ip_layer(packet)

        if packet.haslayer(TCP):
            self._analyze_tcp_layer(packet)

        if packet.haslayer(UDP):
            self._analyze_udp_layer(packet)

        if packet.haslayer(HTTPRequest):
            self._analyze_http_request(packet)

        if packet.haslayer(HTTPResponse):
            self._analyze_http_response(packet)

        if packet.haslayer(DNS):
            self._analyze_dns_packet(packet)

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
        elif packet.haslayer(ICMP):
            self.stats['protocols']['ICMP'] += 1

        if packet.haslayer(HTTPRequest) or packet.haslayer(HTTPResponse):
            self.stats['protocols']['HTTP'] += 1

        if packet.haslayer(DNS):
            self.stats['protocols']['DNS'] += 1

    def _analyze_ip_layer(self, packet):
        """Extract IP layer information."""
        ip_layer = packet[IP]

        # Track source and destination addresses
        self.stats['sources'][ip_layer.src] += 1
        self.stats['destinations'][ip_layer.dst] += 1

        # Track IP-level information
        packet.info = {
            'src_ip': ip_layer.src,
            'dst_ip': ip_layer.dst,
            'ttl': ip_layer.ttl,
            'proto': ip_layer.proto,
            'id': ip_layer.id
        }

    def _analyze_tcp_layer(self, packet):
        """Extract TCP layer information."""
        tcp_layer = packet[TCP]

        # Track port usage
        self.stats['ports'][f"{tcp_layer.sport}->{tcp_layer.dport}"] += 1

        # Store TCP-specific information
        if hasattr(packet, 'info'):
            packet.info.update({
                'src_port': tcp_layer.sport,
                'dst_port': tcp_layer.dport,
                'flags': str(tcp_layer.flags),
                'seq': tcp_layer.seq,
                'ack': tcp_layer.ack,
                'window': tcp_layer.window
            })

    def _analyze_udp_layer(self, packet):
        """Extract UDP layer information."""
        udp_layer = packet[UDP]

        # Track port usage
        self.stats['ports'][f"{udp_layer.sport}->{udp_layer.dport}"] += 1

        # Store UDP-specific information
        if hasattr(packet, 'info'):
            packet.info.update({
                'src_port': udp_layer.sport,
                'dst_port': udp_layer.dport,
                'len': udp_layer.len
            })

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

    def _analyze_http_response(self, packet):
        """Extract HTTP response information."""
        http_layer = packet[HTTPResponse]

        response_info = {
            'timestamp': packet.time,
            'status_code': http_layer.Status_Code.decode() if http_layer.Status_Code else 'UNKNOWN',
            'reason': http_layer.Reason_Phrase.decode() if http_layer.Reason_Phrase else 'UNKNOWN',
            'server': http_layer.Server.decode() if http_layer.Server else 'UNKNOWN'
        }

        # Store response info (could be linked to requests in a real implementation)
        if hasattr(packet, 'info'):
            packet.info['http_response'] = response_info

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
                    'src_ip': packet[IP].src if packet.haslayer(IP) else 'UNKNOWN',
                    'dst_ip': packet[IP].dst if packet.haslayer(IP) else 'UNKNOWN'
                }
                self.stats['dns_queries'].append(query_info)

        elif dns_layer.qr == 1:  # DNS Response
            # Process DNS responses (could be linked to queries)
            pass

    def _track_conversations(self, packet):
        """Track network conversations between endpoints."""
        if packet.haslayer(IP) and (packet.haslayer(TCP) or packet.haslayer(UDP)):
            ip_layer = packet[IP]

            if packet.haslayer(TCP):
                transport_layer = packet[TCP]
            else:
                transport_layer = packet[UDP]

            # Create conversation key
            key = (ip_layer.src, transport_layer.sport,
                   ip_layer.dst, transport_layer.dport,
                   ip_layer.proto)

            self.stats['conversations'][key].append(packet)

    def capture_packets(self, count=0, timeout=30):
        """
        Capture packets based on configured parameters.

        Args:
            count (int): Number of packets to capture (0 for unlimited)
            timeout (int): Timeout in seconds

        Returns:
            int: Number of packets captured
        """
        print(f"Starting packet capture...")
        print(f"Interface: {self.interface or 'any'}")
        print(f"Filter: {self.filter_expr or 'none'}")
        print(f"Packet limit: {count or 'unlimited'}")
        print(f"Timeout: {timeout} seconds")
        print("-" * 50)

        try:
            # Use sniff to capture packets
            self.packets = sniff(
                iface=self.interface,
                filter=self.filter_expr,
                count=count,
                timeout=timeout,
                prn=self.packet_handler,
                store=False  # Don't store packets twice
            )

        except KeyboardInterrupt:
            print("\nCapture interrupted by user")
        except Exception as e:
            print(f"Error during capture: {e}")
            return 0

        print(f"\nCaptured {len(self.packets)} packets")
        return len(self.packets)

    def print_basic_stats(self):
        """Print basic packet statistics."""
        print("\n" + "=" * 50)
        print("BASIC PACKET STATISTICS")
        print("=" * 50)

        if not self.stats['total_packets']:
            print("No packets captured")
            return

        duration = self.end_time - self.start_time if self.end_time and self.start_time else 0

        print(f"Total Packets: {self.stats['total_packets']}")
        print(f"Capture Duration: {duration:.2f} seconds")

        if duration > 0:
            print(f"Average Rate: {self.stats['total_packets']/duration:.2f} packets/sec")

        if self.stats['packet_sizes']:
            avg_size = sum(self.stats['packet_sizes']) / len(self.stats['packet_sizes'])
            min_size = min(self.stats['packet_sizes'])
            max_size = max(self.stats['packet_sizes'])
            print(f"Packet Size: Min={min_size}, Avg={avg_size:.1f}, Max={max_size} bytes")

    def print_protocol_stats(self):
        """Print protocol distribution statistics."""
        print("\n" + "=" * 50)
        print("PROTOCOL DISTRIBUTION")
        print("=" * 50)

        if not self.stats['protocols']:
            print("No protocol data available")
            return

        total = sum(self.stats['protocols'].values())
        for protocol, count in self.stats['protocols'].most_common():
            percentage = (count / total) * 100
            print(f"{protocol:12}: {count:6} ({percentage:5.1f}%)")

    def print_top_talkers(self, limit=10):
        """Print top source and destination addresses."""
        print("\n" + "=" * 50)
        print("TOP TALKERS")
        print("=" * 50)

        print("\nTop Sources:")
        for ip, count in self.stats['sources'].most_common(limit):
            print(f"  {ip:15}: {count:6} packets")

        print("\nTop Destinations:")
        for ip, count in self.stats['destinations'].most_common(limit):
            print(f"  {ip:15}: {count:6} packets")

        print("\nTop Port Combinations:")
        for port, count in self.stats['ports'].most_common(limit):
            print(f"  {port:20}: {count:6} packets")

    def print_conversation_stats(self):
        """Print conversation statistics."""
        print("\n" + "=" * 50)
        print("CONVERSATION STATISTICS")
        print("=" * 50)

        if not self.stats['conversations']:
            print("No conversations detected")
            return

        print(f"Total Conversations: {len(self.stats['conversations'])}")

        # Show top conversations by packet count
        sorted_conversations = sorted(
            self.stats['conversations'].items(),
            key=lambda x: len(x[1]),
            reverse=True
        )

        print("\nTop Conversations:")
        for i, (conv, packets) in enumerate(sorted_conversations[:10]):
            src_ip, src_port, dst_ip, dst_port, proto = conv
            proto_name = {1: 'ICMP', 6: 'TCP', 17: 'UDP'}.get(proto, f'Proto-{proto}')
            print(f"  {src_ip}:{src_port} -> {dst_ip}:{dst_port} ({proto_name}): {len(packets)} packets")

    def print_http_stats(self):
        """Print HTTP traffic statistics."""
        print("\n" + "=" * 50)
        print("HTTP TRAFFIC STATISTICS")
        print("=" * 50)

        if not self.stats['http_requests']:
            print("No HTTP requests captured")
            return

        print(f"Total HTTP Requests: {len(self.stats['http_requests'])}")

        # Analyze HTTP methods
        methods = [req['method'] for req in self.stats['http_requests']]
        method_counts = Counter(methods)
        print("\nHTTP Methods:")
        for method, count in method_counts.most_common():
            print(f"  {method:8}: {count:6} requests")

        # Analyze top hosts
        hosts = [req['host'] for req in self.stats['http_requests'] if req['host'] != 'UNKNOWN']
        host_counts = Counter(hosts)
        print("\nTop HTTP Hosts:")
        for host, count in host_counts.most_common(10):
            print(f"  {host:30}: {count:6} requests")

    def print_dns_stats(self):
        """Print DNS query statistics."""
        print("\n" + "=" * 50)
        print("DNS QUERY STATISTICS")
        print("=" * 50)

        if not self.stats['dns_queries']:
            print("No DNS queries captured")
            return

        print(f"Total DNS Queries: {len(self.stats['dns_queries'])}")

        # Analyze queried domains
        domains = [query['query_name'] for query in self.stats['dns_queries']
                  if query['query_name'] != 'UNKNOWN']
        domain_counts = Counter(domains)
        print("\nTop Queried Domains:")
        for domain, count in domain_counts.most_common(10):
            print(f"  {domain:40}: {count:6} queries")

    def export_to_json(self, filename):
        """Export statistics to JSON file."""
        export_data = {
            'capture_info': {
                'interface': self.interface,
                'filter': self.filter_expr,
                'start_time': self.start_time,
                'end_time': self.end_time,
                'total_packets': self.stats['total_packets']
            },
            'statistics': {
                'protocols': dict(self.stats['protocols']),
                'sources': dict(self.stats['sources']),
                'destinations': dict(self.stats['destinations']),
                'ports': dict(self.stats['ports'])
            },
            'packet_sizes': self.stats['packet_sizes'],
            'http_requests': self.stats['http_requests'],
            'dns_queries': self.stats['dns_queries']
        }

        with open(filename, 'w') as f:
            json.dump(export_data, f, indent=2, default=str)

        print(f"\nStatistics exported to {filename}")

    def generate_report(self):
        """Generate a comprehensive analysis report."""
        print("\n" + "=" * 60)
        print("COMPREHENSIVE NETWORK ANALYSIS REPORT")
        print(f"Generated at: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print("=" * 60)

        self.print_basic_stats()
        self.print_protocol_stats()
        self.print_top_talkers()
        self.print_conversation_stats()
        self.print_http_stats()
        self.print_dns_stats()

        print("\n" + "=" * 60)
        print("END OF REPORT")
        print("=" * 60)


def main():
    """Main function with command-line interface."""
    parser = argparse.ArgumentParser(
        description="Basic Network Packet Analysis with Scapy",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  %(prog)s                                    # Capture on default interface
  %(prog)s -i eth0                           # Capture on specific interface
  %(prog)s -f "tcp port 80" -c 100           # Capture 100 HTTP packets
  %(prog)s -i wlan0 -f "host 192.168.1.1"    # Capture traffic to/from specific host
        """
    )

    parser.add_argument('-i', '--interface',
                       help='Network interface to capture on')
    parser.add_argument('-f', '--filter',
                       help='BPF filter expression')
    parser.add_argument('-c', '--count', type=int, default=50,
                       help='Number of packets to capture (default: 50)')
    parser.add_argument('-t', '--timeout', type=int, default=30,
                       help='Capture timeout in seconds (default: 30)')
    parser.add_argument('-o', '--output',
                       help='Export statistics to JSON file')
    parser.add_argument('-q', '--quiet', action='store_true',
                       help='Run in quiet mode (minimal output)')

    args = parser.parse_args()

    # Check for root privileges (required for packet capture)
    if os.geteuid() != 0:
        print("Warning: Packet capture typically requires root privileges")
        print("Consider running with 'sudo' if capture fails")
        print()

    try:
        # Create analyzer instance
        analyzer = PacketAnalyzer(
            interface=args.interface,
            filter_expr=args.filter
        )

        # Capture packets
        captured = analyzer.capture_packets(
            count=args.count,
            timeout=args.timeout
        )

        if captured > 0:
            # Generate report
            if not args.quiet:
                analyzer.generate_report()

            # Export to JSON if requested
            if args.output:
                analyzer.export_to_json(args.output)
        else:
            print("No packets captured")
            return 1

    except KeyboardInterrupt:
        print("\nCapture interrupted by user")
        return 1
    except Exception as e:
        print(f"Error: {e}")
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())