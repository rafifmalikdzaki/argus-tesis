# Argus System Architecture Diagrams

## Overview

This document contains comprehensive diagrams illustrating the Argus network monitoring system architecture, component interactions, and data flow patterns.

## High-Level System Architecture

```mermaid
graph TB
    subgraph "External Inputs"
        NETWORK[Network Traffic<br/>Physical Interfaces]
        PACKET_FILES[Packet Files<br/>.pcap, .dmp]
        CONFIG[Configuration<br/>argus.conf]
    end

    subgraph "Argus Server Core"
        subgraph "Capture Layer"
            LIBPCAP[libpcap Library<br/>Packet Capture Engine]
            CAPTURE[ArgusSource<br/>Capture Manager]
        end

        subgraph "Processing Layer"
            MODELER[ArgusModeler<br/>Flow Processing Engine]
            PARSERS[Protocol Parsers<br/>TCP, UDP, ICMP, etc.]
            HASHTABLE[Flow Hash Table<br/>O(1) Lookup]
        end

        subgraph "Output Layer"
            OUTPUT[ArgusOutput<br/>Output Manager]
            CLIENTS[Client Connections<br/>TCP/UDP/Unix Sockets]
        end
    end

    subgraph "Client Ecosystem"
        RA[ra - Flow Reader]
        RACLUSTER[racluster - Aggregation]
        RACOUNT[racount - Statistics]
        PYTHON[Python Interface]
        WEB[Web Interface]
    end

    subgraph "Storage & Analysis"
        FILES[Argus Data Files<br/>.argus format]
        DATABASE[Time Series DB<br/>InfluxDB/Prometheus]
        SIEM[SIEM Systems<br/>Security Analysis]
    end

    %% Data Flow Connections
    NETWORK --> LIBPCAP
    PACKET_FILES --> LIBPCAP
    CONFIG --> CAPTURE

    LIBPCAP --> CAPTURE
    CAPTURE --> MODELER
    MODELER --> PARSERS
    PARSERS --> HASHTABLE
    HASHTABLE --> OUTPUT
    OUTPUT --> CLIENTS

    CLIENTS --> RA
    CLIENTS --> RACLUSTER
    CLIENTS --> RACOUNT
    CLIENTS --> PYTHON
    CLIENTS --> WEB

    OUTPUT --> FILES
    FILES --> DATABASE
    FILES --> SIEM
    PYTHON --> DATABASE

    classDef core fill:#e1f5fe,stroke:#01579b,stroke-width:3px
    classDef client fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef storage fill:#fff3e0,stroke:#e65100,stroke-width:2px
    classDef input fill:#f3e5f5,stroke:#4a148c,stroke-width:2px

    class LIBPCAP,CAPTURE,MODELER,PARSERS,HASHTABLE,OUTPUT,CLIENTS core
    class RA,RACLUSTER,RACOUNT,PYTHON,WEB client
    class FILES,DATABASE,SIEM storage
    class NETWORK,PACKET_FILES,CONFIG input
```

## Packet Processing Pipeline

```mermaid
flowchart LR
    subgraph "Stage 1: Input"
        PACKET[Raw Network Packet]
        HDR[Packet Headers<br/>L2-L7]
    end

    subgraph "Stage 2: Analysis"
        PARSE[Protocol Parsing]
        KEY[Flow Key Generation<br/>5-tuple + metadata]
    end

    subgraph "Stage 3: Management"
        LOOKUP[Hash Table Lookup<br/>O(1) complexity]
        FLOW[Flow Object Management]
    end

    subgraph "Stage 4: Processing"
        STATE[State Machine Updates]
        STATS[Statistics Aggregation]
        TIMEOUT[Flow Timeout Management]
    end

    subgraph "Stage 5: Output"
        RECORD[Flow Record Generation]
        SERIALIZE[Binary Serialization]
        DISTRIBUTE[Client Distribution]
    end

    PACKET --> HDR
    HDR --> PARSE
    PARSE --> KEY
    KEY --> LOOKUP
    LOOKUP --> FLOW
    FLOW --> STATE
    STATE --> STATS
    STATS --> TIMEOUT
    TIMEOUT --> RECORD
    RECORD --> SERIALIZE
    SERIALIZE --> DISTRIBUTE

    classDef stage fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef data fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px

    class PACKET,HDR,PARSE,KEY,LOOKUP,FLOW,STATE,STATS,TIMEOUT,RECORD,SERIALIZE,DISTRIBUTE stage
```

## Protocol Parser Hierarchy

```mermaid
graph TD
    ROOT[ArgusProcessPacketHdrs<br/>Main Dispatcher]

    subgraph "Layer 2 Protocols"
        ETHER[ArgusProcessEtherHdr<br/>Ethernet Frames]
        VLAN[ArgusProcessVlanHdr<br/>802.1Q VLAN]
        MPLS[ArgusProcessMplsHdr<br/>MPLS Labels]
        PPP[ArgusProcessPPPHdr<br/>PPP Protocol]
        DOT11[ArgusProcess80211Hdr<br/>802.11 Wireless]
    end

    subgraph "Layer 3 Protocols"
        IPV4[ArgusProcessIPPacket<br/>IPv4 Processing]
        IPV6[ArgusProcessIPv6Packet<br/>IPv6 Processing]
        ARP[ArgusProcessArpHdr<br/>ARP Protocol]
        ICMP[ArgusProcessIcmpHdr<br/>ICMP v4]
        ICMPV6[ArgusProcessIcmpv6Hdr<br/>ICMP v6]
        IGMP[ArgusProcessIgmpHdr<br/>IGMP Protocol]
    end

    subgraph "Layer 4 Protocols"
        TCP[ArgusProcessTcpHdr<br/>TCP State Machine]
        UDP[ArgusProcessUdpHdr<br/>UDP Processing]
        SCTP[ArgusProcessSctpHdr<br/>SCTP Protocol]
    end

    subgraph "Tunneling Protocols"
        GRE[ArgusProcessGreHdr<br/>GRE Tunneling]
        VXLAN[ArgusProcessVxlanHdr<br/>VXLAN]
        GENEVE[ArgusProcessGeneveHdr<br/>Geneve]
        IPSEC[ArgusProcessEspHdr<br/>IPsec ESP]
    end

    ROOT --> ETHER
    ROOT --> PPP
    ROOT --> DOT11

    ETHER --> VLAN
    ETHER --> MPLS
    ETHER --> IPV4
    ETHER --> IPV6
    ETHER --> ARP

    IPV4 --> TCP
    IPV4 --> UDP
    IPV4 --> ICMP
    IPV4 --> IGMP
    IPV4 --> GRE
    IPV4 --> IPSEC

    IPV6 --> TCP
    IPV6 --> UDP
    IPV6 --> ICMPV6
    IPV6 --> GRE

    GRE --> VXLAN
    GRE --> GENEVE

    classDef l2 fill:#e8f5e8,stroke:#2e7d32,stroke-width:2px
    classDef l3 fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef l4 fill:#fff3e0,stroke:#ef6c00,stroke-width:2px
    classDef tunnel fill:#f3e5f5,stroke:#6a1b9a,stroke-width:2px

    class ETHER,VLAN,MPLS,PPP,DOT11 l2
    class IPV4,IPV6,ARP,ICMP,ICMPV6,IGMP l3
    class TCP,UDP,SCTP l4
    class GRE,VXLAN,GENEVE,IPSEC tunnel
```

## Memory Management Architecture

```mermaid
graph TB
    subgraph "Memory Pools"
        FLOW_POOL[Flow Object Pool<br/>ArgusFlowStruct]
        PACKET_POOL[Packet Buffer Pool<br/>ArgusPacketStruct]
        RECORD_POOL[Record Pool<br/>ArgusRecordStruct]
        CLIENT_POOL[Client Pool<br/>ArgusClientStruct]
    end

    subgraph "Memory Manager"
        ALLOCATOR[ArgusCalloc/ArgusMalloc<br/>Tracked Allocation]
        REFERENCE[Reference Counting<br/>Automatic Cleanup]
        GARBAGE[Garbage Collector<br/>Periodic Cleanup]
        THRESHOLDS[Memory Thresholds<br/>Low/High Water Marks]
    end

    subgraph "Data Structures"
        HASHTABLE_MEM[Hash Table Memory<br/>Dynamic Buckets]
        QUEUE_MEM[Queue Memory<br/>Linked Lists]
        BUFFER_MEM[Buffer Memory<br/>Circular Buffers]
        FRAGMENT_MEM[Fragment Memory<br/>Reassembly Buffers]
    end

    subgraph "Synchronization"
        MUTEX[Mutex Locks<br/>Critical Sections]
        ATOMIC[Atomic Operations<br/>Lock-free Paths]
        BARRIERS[Memory Barriers<br/>Ordering Guarantees]
    end

    %% Memory Flow
    FLOW_POOL --> ALLOCATOR
    PACKET_POOL --> ALLOCATOR
    RECORD_POOL --> ALLOCATOR
    CLIENT_POOL --> ALLOCATOR

    ALLOCATOR --> REFERENCE
    REFERENCE --> GARBAGE
    GARBAGE --> THRESHOLDS

    ALLOCATOR --> HASHTABLE_MEM
    ALLOCATOR --> QUEUE_MEM
    ALLOCATOR --> BUFFER_MEM
    ALLOCATOR --> FRAGMENT_MEM

    THRESHOLDS --> MUTEX
    MUTEX --> ATOMIC
    ATOMIC --> BARRIERS

    classDef pool fill:#e1f5fe,stroke:#01579b,stroke-width:2px
    classDef manager fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef struct fill:#fff3e0,stroke:#e65100,stroke-width:2px
    classDef sync fill:#f3e5f5,stroke:#4a148c,stroke-width:2px

    class FLOW_POOL,PACKET_POOL,RECORD_POOL,CLIENT_POOL pool
    class ALLOCATOR,REFERENCE,GARBAGE,THRESHOLDS manager
    class HASHTABLE_MEM,QUEUE_MEM,BUFFER_MEM,FRAGMENT_MEM struct
    class MUTEX,ATOMIC,BARRIERS sync
```

## Client-Server Communication

```mermaid
sequenceDiagram
    participant C as Client
    participant S as Argus Server
    participant H as Hash Table
    participant O as Output Manager
    participant F as Filter Engine

    %% Connection Phase
    C->>S: TCP Connect Request
    S->>C: Connection Accept
    C->>S: Authentication (if enabled)
    S->>C: Auth Response

    %% Data Request Phase
    C->>S: Filter Expression
    S->>F: Compile Filter
    F->>S: Filter Compiled
    S->>C: Filter Ready

    %% Data Transfer Phase
    loop Real-time Streaming
        S->>H: Flow Record Ready
        H->>S: Flow Data
        S->>F: Apply Filter
        F->>S: Filter Match (Yes/No)
        alt Filter Match
            S->>O: Queue Record
            O->>S: Record Serialized
            S->>C: Send Record
        end
    end

    %% Control Messages
    C->>S: Status Request
    S->>C: Status Response
    C->>S: Disconnect
    S->>C: Connection Close
```

## Threading Model

```mermaid
graph TB
    subgraph "Main Thread"
        MAIN[Main Process<br/>argus.c main()]
        CONFIG[Configuration<br/>argus.conf parsing]
        INIT[Initialization<br/>Component setup]
    end

    subgraph "Capture Thread"
        CAPTURE[Capture Thread<br/>pthread_capture]
        LIBPCAP_THREAD[libpcap Thread<br/>Packet capture]
        PACKET_QUEUE[Packet Queue<br/>Producer]
    end

    subgraph "Processing Thread Pool"
        PROC1[Processing Thread 1<br/>Packet processing]
        PROC2[Processing Thread 2<br/>Packet processing]
        PROC3[Processing Thread N<br/>Packet processing]
        WORK_QUEUE[Work Queue<br/>Consumer]
    end

    subgraph "Output Thread"
        OUTPUT[Output Thread<br/>Record distribution]
        CLIENT_QUEUE[Client Queue<br/>Flow records]
        SOCKET_IO[Socket I/O<br/>Client communication]
    end

    subgraph "Management Thread"
        MANAGE[Management Thread<br/>System monitoring]
        TIMEOUT[Timeout Processing<br/>Flow expiration]
        STATS[Statistics<br/>Performance metrics]
    end

    %% Thread Communication
    MAIN --> CONFIG
    CONFIG --> INIT
    INIT --> CAPTURE
    INIT --> PROC1
    INIT --> OUTPUT
    INIT --> MANAGE

    CAPTURE --> LIBPCAP_THREAD
    LIBPCAP_THREAD --> PACKET_QUEUE
    PACKET_QUEUE --> WORK_QUEUE
    WORK_QUEUE --> PROC1
    WORK_QUEUE --> PROC2
    WORK_QUEUE --> PROC3

    PROC1 --> CLIENT_QUEUE
    PROC2 --> CLIENT_QUEUE
    PROC3 --> CLIENT_QUEUE
    CLIENT_QUEUE --> OUTPUT
    OUTPUT --> SOCKET_IO

    MANAGE --> TIMEOUT
    MANAGE --> STATS
    TIMEOUT --> PROC1
    TIMEOUT --> PROC2
    TIMEOUT --> PROC3

    classDef main fill:#e1f5fe,stroke:#01579b,stroke-width:3px
    classDef capture fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef process fill:#fff3e0,stroke:#e65100,stroke-width:2px
    classDef output fill:#f3e5f5,stroke:#4a148c,stroke-width:2px
    classDef manage fill:#fce4ec,stroke:#880e4f,stroke-width:2px

    class MAIN,CONFIG,INIT main
    class CAPTURE,LIBPCAP_THREAD,PACKET_QUEUE capture
    class PROC1,PROC2,PROC3,WORK_QUEUE process
    class OUTPUT,CLIENT_QUEUE,SOCKET_IO output
    class MANAGE,TIMEOUT,STATS manage
```

## Data Flow Through Components

```mermaid
flowchart TD
    INPUT([Network Input])

    subgraph "Processing Stages"
        STAGE1[Stage 1: Packet Capture<br/>libpcap integration]
        STAGE2[Stage 2: Protocol Parsing<br/>Multi-layer analysis]
        STAGE3[Stage 3: Flow Identification<br/>Hash table lookup]
        STAGE4[Stage 4: State Management<br/>Protocol state machines]
        STAGE5[Stage 5: Statistics<br/>Performance metrics]
        STAGE6[Stage 6: Record Generation<br/>DSR serialization]
        STAGE7[Stage 7: Distribution<br/>Client delivery]
    end

    subgraph "Output Destinations"
        FILES([Argus Files])
        CLIENTS([Connected Clients])
        METRICS([Performance Metrics])
    end

    INPUT --> STAGE1
    STAGE1 --> STAGE2
    STAGE2 --> STAGE3
    STAGE3 --> STAGE4
    STAGE4 --> STAGE5
    STAGE5 --> STAGE6
    STAGE6 --> STAGE7

    STAGE7 --> FILES
    STAGE7 --> CLIENTS
    STAGE5 --> METRICS

    classDef stage fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,rx:10,ry:10
    classDef output fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px,rx:15,ry:15

    class STAGE1,STAGE2,STAGE3,STAGE4,STAGE5,STAGE6,STAGE7 stage
    class FILES,CLIENTS,METRICS output
```

## Component Dependencies

```mermaid
graph LR
    subgraph "Core Dependencies"
        ARGUS[argus.c<br/>Main Program]
        SOURCE[ArgusSource.c<br/>Packet Capture]
        MODELER[ArgusModeler.c<br/>Flow Processing]
        OUTPUT[ArgusOutput.c<br/>Output Management]
    end

    subgraph "Library Dependencies"
        LIBPCAP[libpcap<br/>Packet Capture]
        LIBM[Math Library<br/>Statistical Functions]
        LIBPTHREAD[pthread<br/>Threading Support]
        LIBSOCKET[Socket Library<br/>Network I/O]
    end

    subgraph "Protocol Modules"
        TCP[ArgusTcp.c<br/>TCP Processing]
        UDP[ArgusUdp.c<br/>UDP Processing]
        ICMP[ArgusIcmp.c<br/>ICMP Processing]
        ARP[ArgusArp.c<br/>ARP Processing]
    end

    subgraph "Utility Modules"
        UTIL[ArgusUtil.c<br/>Utilities]
        FILTER[ArgusFilter.c<br/>Filter Engine]
        MEMORY[ArgusMemory.c<br/>Memory Management]
        EVENTS[ArgusEvents.c<br/>Event System]
    end

    %% Dependency Relationships
    ARGUS --> SOURCE
    ARGUS --> MODELER
    ARGUS --> OUTPUT

    SOURCE --> LIBPCAP
    SOURCE --> LIBSOCKET

    MODELER --> LIBM
    MODELER --> LIBPTHREAD
    MODELER --> FILTER
    MODELER --> MEMORY

    OUTPUT --> LIBSOCKET
    OUTPUT --> LIBPTHREAD

    MODELER --> TCP
    MODELER --> UDP
    MODELER --> ICMP
    MODELER --> ARP

    ARGUS --> UTIL
    MODELER --> EVENTS
    OUTPUT --> EVENTS

    classDef core fill:#e1f5fe,stroke:#01579b,stroke-width:3px
    classDef lib fill:#fff3e0,stroke:#e65100,stroke-width:2px
    classDef protocol fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef util fill:#f3e5f5,stroke:#4a148c,stroke-width:2px

    class ARGUS,SOURCE,MODELER,OUTPUT core
    class LIBPCAP,LIBM,LIBPTHREAD,LIBSOCKET lib
    class TCP,UDP,ICMP,ARP protocol
    class UTIL,FILTER,MEMORY,EVENTS util
```

These diagrams provide a comprehensive visual representation of the Argus system architecture, showing how components interact, data flows through the system, and the relationships between different parts of the codebase. They serve as essential documentation for understanding the complex interactions within this high-performance network monitoring system.