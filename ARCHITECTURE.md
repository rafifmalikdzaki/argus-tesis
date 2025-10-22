# Argus Network Monitoring System Architecture

## Overview

Argus is a comprehensive IP network transaction auditing tool that generates structured flow data from raw network traffic streams. This document provides a high-level architectural overview of the Argus 5.0.3 system.

## System Components

### Core Architecture

Argus follows a **pipeline processing architecture** designed for high-throughput network monitoring:

```
Network Packets → Packet Capture → Protocol Parsing → Flow Modeling → Output Distribution
```

### Main Components

1. **Argus Server (argus-tesis/)**
   - Network sensor that processes raw packets
   - Generates comprehensive flow records
   - Supports real-time and batch processing

2. **Argus Clients (argus-clients-tesis/)**
   - Tools for reading, analyzing, and managing Argus data
   - Command-line utilities and Python interface

3. **Protocol Parsers**
   - Modular protocol handlers for network protocols
   - Support for L2-L7 protocol analysis

## Architectural Principles

### 1. High Performance Design
- **Hash Table Lookup**: O(1) flow identification using custom hash tables
- **Memory Pool Management**: Pre-allocated memory pools for high-frequency objects
- **Pipeline Processing**: Parallel processing stages for maximum throughput
- **Zero-Copy Operations**: Minimize data copying between components

### 2. Scalability
- **Thread Safety**: Multi-threaded architecture with proper synchronization
- **Resource Management**: Configurable limits for memory and flow tables
- **Load Balancing**: Work distribution across multiple processing threads
- **Modular Design**: Easy addition of new protocols and output formats

### 3. Reliability
- **State Machine Implementation**: Accurate protocol state tracking
- **Timeout Management**: Automatic cleanup of expired flows
- **Error Handling**: Comprehensive error detection and recovery
- **Graceful Degradation**: Performance optimization under load

## Data Flow Architecture

### Packet Processing Pipeline

```
1. Packet Capture (libpcap)
   └── Raw network packet ingestion

2. Protocol Header Parsing
   ├── Ethernet frame processing
   ├── IP packet handling
   └── Transport layer processing

3. Flow Identification
   ├── 5-tuple hash key generation
   ├── Hash table lookup
   └── Flow object management

4. State Processing
   ├── Protocol state machine updates
   ├── Statistical aggregation
   └── Performance metrics calculation

5. Record Generation
   ├── DSR (Data Structure Records) creation
   ├── Binary serialization
   └── Output formatting

6. Distribution
   ├── Client connection management
   ├── Filter application
   └── Record transmission
```

### Core Data Structures

#### Flow Objects
```c
struct ArgusFlowStruct {
    struct ArgusQueueHeader qhdr;        // Queue management
    struct ArgusHashTableHeader htblbuf; // Hash table integration
    unsigned int state, status;          // Flow state and status
    struct ArgusTimeStat stime, dtime;   // Time-based statistics
    struct ArgusCanonRecord canon;       // Canonical flow data
    struct ArgusDSRHeader *dsrs[ARGUSMAXDSRTYPE]; // DSR array
};
```

#### Hash Table
```c
struct ArgusHashTable {
    unsigned int size;                   // Number of buckets
    int bins, items;                    // Bucket and item counts
    struct ArgusHashTableHeader **array; // Bucket array
    pthread_mutex_t lock;               // Thread safety
};
```

#### Memory Management
```c
struct ArgusMemoryList {
    struct ArgusMemoryHeader *start, *end; // Pool boundaries
    int count, size, total, out, in;       // Usage statistics
    pthread_mutex_t lock;                  // Thread safety
};
```

## Protocol Support

### Layer 2 Protocols
- **Ethernet**: Standard IEEE 802.3 frames
- **ARP**: Address Resolution Protocol
- **802.11**: Wireless networking frames
- **VLAN**: IEEE 802.1Q tagging

### Layer 3 Protocols
- **IPv4**: Internet Protocol version 4
- **IPv6**: Internet Protocol version 6
- **ICMP**: Internet Control Message Protocol
- **IGMP**: Internet Group Management Protocol

### Layer 4 Protocols
- **TCP**: Transmission Control Protocol with full state machine
- **UDP**: User Datagram Protocol
- **SCTP**: Stream Control Transmission Protocol

### Tunneling and Encapsulation
- **GRE**: Generic Routing Encapsulation
- **VXLAN**: Virtual Extensible LAN
- **Geneve**: Generic Network Virtualization Encapsulation
- **IP-in-IP**: IP tunneling protocol

## Client-Server Architecture

### Server Components
- **ArgusSource**: Packet capture and preprocessing
- **ArgusModeler**: Flow modeling and state management
- **ArgusOutput**: Output processing and client management
- **ArgusEvents**: Event handling and system monitoring

### Client Tools
- **ra**: Basic Argus data reader
- **racluster**: Flow clustering and aggregation
- **racount**: Flow counting and statistics
- **radium**: Real-time data collection
- **ramanage**: Data management utilities

### Communication Protocols
- **Binary Protocol**: Custom binary format for efficiency
- **TCP Sockets**: Reliable client communication
- **UDP Sockets**: Real-time streaming capability
- **Unix Domain Sockets**: Local process communication

## Performance Characteristics

### Throughput Optimization
- **Pipeline Parallelism**: Multiple processing stages operating concurrently
- **Batch Processing**: Group operations for I/O efficiency
- **Memory Alignment**: Cache-friendly data structures
- **Lock-free Operations**: Atomic operations for high-throughput paths

### Latency Minimization
- **Direct Memory Access**: Minimal data copying
- **Asynchronous I/O**: Non-blocking operations
- **Preemptive Scheduling**: Priority-based task scheduling
- **Resource Pooling**: Reusable objects and buffers

### Scalability Features
- **Thread Pool Management**: Configurable worker threads
- **Flow Table Sharding**: Distributed hash tables
- **Memory Limits**: Configurable resource constraints
- **Load Balancing**: Dynamic work distribution

## Configuration and Extensibility

### Configuration System
- **Resource Files**: `/etc/argus.conf` for system configuration
- **Command-line Options**: Runtime parameter specification
- **Environment Variables**: Path and behavioral settings
- **Runtime Reconfiguration**: Dynamic parameter updates

### Extensibility Points
- **Protocol Parsers**: Modular protocol handler framework
- **Output Formats**: Pluggable output modules
- **Filter Expressions**: Custom packet filtering language
- **Client Plugins**: Custom client tool development

## Security Considerations

### Privilege Requirements
- **Root Privileges**: Required for packet capture
- **Capability-based**: Fine-grained permission control
- **Drop Privileges**: Post-initialization privilege reduction

### Data Protection
- **Anonymization**: Built-in data anonymization capabilities
- **Authentication**: Optional SASL authentication for clients
- **Access Control**: Client-based filtering and access control
- **Encryption**: SSL/TLS support for secure communication

## Integration Points

### External Systems
- **SNMP Integration**: Network device monitoring
- **Syslog**: System logging integration
- **Database**: Persistent storage support
- **SIEM Systems**: Security information and event management

### API Interfaces
- **C Library**: Native C API for integration
- **Python Bindings**: SWIG-based Python interface
- **REST API**: HTTP-based access (via client tools)
- **Streaming Interfaces**: Real-time data streaming

This architecture provides a robust, scalable, and high-performance foundation for network traffic monitoring and analysis, suitable for enterprise-scale deployments and research applications.