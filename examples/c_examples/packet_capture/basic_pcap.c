/*
 * Basic Packet Capture Example using libpcap
 *
 * This example demonstrates the fundamental concepts of network packet capture
 * using the libpcap library. It shows how to:
 * - Open a network interface for packet capture
 * - Set up basic capture parameters
 * - Process captured packets
 * - Extract basic packet information
 *
 * This is the starting point for understanding network monitoring programming.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pcap.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <net/ethernet.h>
#include <time.h>
#include <signal.h>

/* Global variables for graceful shutdown */
static pcap_t *handle = NULL;
static int packet_count = 0;
static int running = 1;

/* Signal handler for graceful shutdown */
void signal_handler(int signum) {
    printf("\nReceived signal %d, shutting down gracefully...\n", signum);
    running = 0;
    if (handle) {
        pcap_breakloop(handle);
    }
}

/* Structure to store packet statistics */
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

/* Initialize packet statistics */
void init_stats(packet_stats_t *stats) {
    memset(stats, 0, sizeof(packet_stats_t));
    stats->start_time = time(NULL);
}

/* Print packet statistics */
void print_stats(packet_stats_t *stats) {
    stats->end_time = time(NULL);
    double duration = difftime(stats->end_time, stats->start_time);

    printf("\n=== Packet Capture Statistics ===\n");
    printf("Capture Duration: %.2f seconds\n", duration);
    printf("Total Packets: %d\n", stats->total_packets);
    printf("TCP Packets: %d (%.1f%%)\n", stats->tcp_packets,
           stats->total_packets ? (100.0 * stats->tcp_packets / stats->total_packets) : 0);
    printf("UDP Packets: %d (%.1f%%)\n", stats->udp_packets,
           stats->total_packets ? (100.0 * stats->udp_packets / stats->total_packets) : 0);
    printf("ICMP Packets: %d (%.1f%%)\n", stats->icmp_packets,
           stats->total_packets ? (100.0 * stats->icmp_packets / stats->total_packets) : 0);
    printf("Other Packets: %d (%.1f%%)\n", stats->other_packets,
           stats->total_packets ? (100.0 * stats->other_packets / stats->total_packets) : 0);
    printf("Total Bytes: %zu bytes\n", stats->total_bytes);
    if (duration > 0) {
        printf("Average Packet Rate: %.2f packets/second\n", stats->total_packets / duration);
        printf("Average Throughput: %.2f bytes/second\n", stats->total_bytes / duration);
    }
    printf("================================\n");
}

/* Convert Ethernet address to string */
char* ether_to_string(const u_char *ether_addr) {
    static char ether_str[18];
    snprintf(ether_str, sizeof(ether_str), "%02x:%02x:%02x:%02x:%02x:%02x",
             ether_addr[0], ether_addr[1], ether_addr[2],
             ether_addr[3], ether_addr[4], ether_addr[5]);
    return ether_str;
}

/* Convert IP address to string */
char* ip_to_string(struct in_addr ip_addr) {
    static char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ip_addr, ip_str, INET_ADDRSTRLEN);
    return ip_str;
}

/* Process Ethernet header */
void process_ethernet_header(const struct ether_header *ethernet, packet_stats_t *stats) {
    printf("  Ethernet Header:\n");
    printf("    Destination MAC: %s\n", ether_to_string(ethernet->ether_dhost));
    printf("    Source MAC: %s\n", ether_to_string(ethernet->ether_shost));

    /* Determine Ethernet type */
    uint16_t ether_type = ntohs(ethernet->ether_type);
    printf("    Ether Type: 0x%04x (", ether_type);

    switch (ether_type) {
        case ETHERTYPE_IP:
            printf("IPv4)\n");
            break;
        case ETHERTYPE_IPV6:
            printf("IPv6)\n");
            break;
        case ETHERTYPE_ARP:
            printf("ARP)\n");
            break;
        default:
            printf("Unknown)\n");
            break;
    }
}

/* Process IP header */
void process_ip_header(const struct ip *ip_header, packet_stats_t *stats) {
    printf("    IP Header:\n");
    printf("      Version: %d\n", ip_header->ip_v);
    printf("      Header Length: %d bytes\n", ip_header->ip_hl * 4);
    printf("      Type of Service: 0x%02x\n", ip_header->ip_tos);
    printf("      Total Length: %d bytes\n", ntohs(ip_header->ip_len));
    printf("      Identification: 0x%04x\n", ntohs(ip_header->ip_id));
    printf("      TTL: %d\n", ip_header->ip_ttl);
    printf("      Protocol: %d (", ip_header->ip_p);

    switch (ip_header->ip_p) {
        case IPPROTO_TCP:
            printf("TCP)\n");
            stats->tcp_packets++;
            break;
        case IPPROTO_UDP:
            printf("UDP)\n");
            stats->udp_packets++;
            break;
        case IPPROTO_ICMP:
            printf("ICMP)\n");
            stats->icmp_packets++;
            break;
        default:
            printf("Unknown)\n");
            stats->other_packets++;
            break;
    }

    printf("      Source IP: %s\n", ip_to_string(ip_header->ip_src));
    printf("      Destination IP: %s\n", ip_to_string(ip_header->ip_dst));
}

/* Process TCP header */
void process_tcp_header(const struct tcphdr *tcp_header) {
    printf("      TCP Header:\n");
    printf("        Source Port: %d\n", ntohs(tcp_header->th_sport));
    printf("        Destination Port: %d\n", ntohs(tcp_header->th_dport));
    printf("        Sequence Number: %u\n", ntohl(tcp_header->th_seq));
    printf("        Acknowledgment Number: %u\n", ntohl(tcp_header->th_ack));
    printf("        Flags: ");

    if (tcp_header->th_flags & TH_FIN) printf("FIN ");
    if (tcp_header->th_flags & TH_SYN) printf("SYN ");
    if (tcp_header->th_flags & TH_RST) printf("RST ");
    if (tcp_header->th_flags & TH_PUSH) printf("PSH ");
    if (tcp_header->th_flags & TH_ACK) printf("ACK ");
    if (tcp_header->th_flags & TH_URG) printf("URG ");

    printf("\n        Window Size: %d\n", ntohs(tcp_header->th_win));
}

/* Process UDP header */
void process_udp_header(const struct udphdr *udp_header) {
    printf("      UDP Header:\n");
    printf("        Source Port: %d\n", ntohs(udp_header->uh_sport));
    printf("        Destination Port: %d\n", ntohs(udp_header->uh_dport));
    printf("        Length: %d bytes\n", ntohs(udp_header->uh_ulen));
    printf("        Checksum: 0x%04x\n", ntohs(udp_header->uh_sum));
}

/* Main packet processing callback function */
void packet_handler(u_char *user_data, const struct pcap_pkthdr *pkthdr, const u_char *packet) {
    packet_stats_t *stats = (packet_stats_t *)user_data;
    packet_count++;

    /* Update statistics */
    stats->total_packets++;
    stats->total_bytes += pkthdr->len;

    /* Print packet header information */
    printf("\n=== Packet #%d ===\n", packet_count);
    printf("Timestamp: %s", ctime(&pkthdr->ts.tv_sec));
    printf("Capture Length: %d bytes\n", pkthdr->caplen);
    printf("Actual Length: %d bytes\n", pkthdr->len);

    /* Process Ethernet header */
    if (pkthdr->len >= sizeof(struct ether_header)) {
        const struct ether_header *ethernet = (const struct ether_header *)packet;
        process_ethernet_header(ethernet, stats);

        /* Process IP header if present */
        uint16_t ether_type = ntohs(ethernet->ether_type);
        if (ether_type == ETHERTYPE_IP &&
            pkthdr->len >= sizeof(struct ether_header) + sizeof(struct ip)) {

            const struct ip *ip_header = (const struct ip *)(packet + sizeof(struct ether_header));
            process_ip_header(ip_header, stats);

            /* Process transport layer header */
            size_t ip_header_len = ip_header->ip_hl * 4;
            const u_char *transport_header = packet + sizeof(struct ether_header) + ip_header_len;

            switch (ip_header->ip_p) {
                case IPPROTO_TCP:
                    if (pkthdr->len >= sizeof(struct ether_header) + ip_header_len + sizeof(struct tcphdr)) {
                        const struct tcphdr *tcp_header = (const struct tcphdr *)transport_header;
                        process_tcp_header(tcp_header);
                    }
                    break;

                case IPPROTO_UDP:
                    if (pkthdr->len >= sizeof(struct ether_header) + ip_header_len + sizeof(struct udphdr)) {
                        const struct udphdr *udp_header = (const struct udphdr *)transport_header;
                        process_udp_header(udp_header);
                    }
                    break;

                default:
                    /* No additional processing for other protocols */
                    break;
            }
        }
    }

    /* Limit output for readability */
    if (packet_count >= 10) {
        printf("\n... (output limited to first 10 packets) ...\n");
        pcap_breakloop(handle);
    }
}

/* Print usage information */
void print_usage(const char *program_name) {
    printf("Usage: %s [options]\n", program_name);
    printf("Options:\n");
    printf("  -i <interface>   Network interface to listen on (default: any)\n");
    printf("  -c <count>       Number of packets to capture (default: 10)\n");
    printf("  -f <filter>      BPF filter expression (default: none)\n");
    printf("  -h               Show this help message\n");
    printf("\nExamples:\n");
    printf("  %s                          # Capture 10 packets on any interface\n", program_name);
    printf("  %s -i eth0 -c 50            # Capture 50 packets on eth0\n", program_name);
    printf("  %s -f \"tcp port 80\"          # Capture HTTP traffic only\n", program_name);
}

/* Main function */
int main(int argc, char *argv[]) {
    char *device = NULL;           /* Network device name */
    char errbuf[PCAP_ERRBUF_SIZE]; /* Error buffer */
    bpf_u_int32 net;              /* Network address */
    bpf_u_int32 mask;             /* Subnet mask */
    struct bpf_program fp;         /* Compiled filter program */
    char *filter_expr = NULL;      /* Filter expression */
    int max_packets = 10;          /* Maximum packets to capture */
    int opt;                       /* Option character */

    /* Set up signal handlers */
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    /* Parse command line arguments */
    while ((opt = getopt(argc, argv, "i:c:f:h")) != -1) {
        switch (opt) {
            case 'i':
                device = optarg;
                break;
            case 'c':
                max_packets = atoi(optarg);
                if (max_packets <= 0) {
                    fprintf(stderr, "Error: Invalid packet count\n");
                    return 1;
                }
                break;
            case 'f':
                filter_expr = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }

    printf("=== Basic Packet Capture Example ===\n");

    /* Find network device if not specified */
    if (device == NULL) {
        device = pcap_lookupdev(errbuf);
        if (device == NULL) {
            fprintf(stderr, "Error finding device: %s\n", errbuf);
            return 1;
        }
    }

    printf("Using device: %s\n", device);

    /* Get network address and mask */
    if (pcap_lookupnet(device, &net, &mask, errbuf) == -1) {
        fprintf(stderr, "Warning: couldn't get netmask for device %s: %s\n", device, errbuf);
        net = 0;
        mask = 0;
    }

    /* Open the device for packet capture */
    handle = pcap_open_live(device, BUFSIZ, 1, 1000, errbuf);
    if (handle == NULL) {
        fprintf(stderr, "Error opening device %s: %s\n", device, errbuf);
        return 1;
    }

    printf("Successfully opened device for capture\n");

    /* Check if we're capturing on Ethernet */
    if (pcap_datalink(handle) != DLT_EN10MB) {
        fprintf(stderr, "Error: %s is not an Ethernet device\n", device);
        pcap_close(handle);
        return 1;
    }

    /* Compile and apply filter if specified */
    if (filter_expr != NULL) {
        printf("Applying filter: %s\n", filter_expr);

        if (pcap_compile(handle, &fp, filter_expr, 0, mask) == -1) {
            fprintf(stderr, "Error compiling filter: %s\n", pcap_geterr(handle));
            pcap_close(handle);
            return 1;
        }

        if (pcap_setfilter(handle, &fp) == -1) {
            fprintf(stderr, "Error setting filter: %s\n", pcap_geterr(handle));
            pcap_freecode(&fp);
            pcap_close(handle);
            return 1;
        }

        printf("Filter applied successfully\n");
        pcap_freecode(&fp);
    }

    /* Initialize statistics */
    packet_stats_t stats;
    init_stats(&stats);

    printf("Starting packet capture (max %d packets)...\n", max_packets);
    printf("Press Ctrl+C to stop early\n\n");

    /* Start packet capture loop */
    int result = pcap_loop(handle, max_packets, packet_handler, (u_char *)&stats);

    /* Print statistics */
    print_stats(&stats);

    /* Clean up */
    if (result == -2) {
        printf("\nCapture interrupted by user\n");
    } else if (result == -1) {
        fprintf(stderr, "Error during packet capture: %s\n", pcap_geterr(handle));
    } else {
        printf("\nCapture completed successfully\n");
    }

    pcap_close(handle);
    printf("Packet capture session ended\n");

    return 0;
}