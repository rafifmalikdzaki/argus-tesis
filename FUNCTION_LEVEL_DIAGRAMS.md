# Function-Level Architecture Diagrams

## Overview

This document provides detailed function-level diagrams showing the exact call hierarchies, data structures, and algorithmic implementations within the Argus network monitoring system.

## Main Entry Point and Initialization

### Main Function Call Hierarchy

```mermaid
flowchart TD
    MAIN[main() in argus.c] --> INIT[ArgusInitialize()]
    MAIN --> PARSE[ArgusParseArgs()]
    MAIN --> SETUP[ArgusSetupComponents()]
    MAIN --> LOOP[ArgusMainLoop()]
    MAIN --> CLEANUP[ArgusCleanup()]

    subgraph "Initialization Phase"
        INIT --> MODEL[ArgusNewModeler()]
        INIT --> SOURCE[ArgusNewSource()]
        INIT --> OUTPUT[ArgusNewOutput()]
        INIT --> EVENTS[ArgusInitEvents()]
    end

    subgraph "Component Setup"
        SETUP --> FILTER[ArgusSetupFilter()]
        SETUP --> SOCKETS[ArgusSetupSockets()]
        SETUP --> THREADS[ArgusStartThreads()]
    end

    subgraph "Main Processing Loop"
        LOOP --> CAPTURE[ArgusCapturePackets()]
        CAPTURE --> PROCESS[ArgusProcessPacket()]
        PROCESS --> TIMEOUT[ArgusProcessTimeouts()]
        TIMEOUT --> STATS[ArgusUpdateStats()]
    end

    classDef entry fill:#e1f5fe,stroke:#01579b,stroke-width:3px
    classDef init fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef process fill:#fff3e0,stroke:#e65100,stroke-width:2px
    classDef cleanup fill:#f3e5f5,stroke:#4a148c,stroke-width:2px

    class MAIN entry
    class INIT,PARSE,SETUP init
    class LOOP,CAPTURE,PROCESS,TIMEOUT,STATS process
    class CLEANUP cleanup
```

### Component Initialization Functions

```mermaid
graph TB
    subgraph "Modeler Initialization"
        NEW_MODELER[ArgusNewModeler()] --> ALLOC_MODELER[calloc(sizeof(struct ArgusModelerStruct))]
        NEW_MODELER --> INIT_HASHTABLE[ArgusInitHashTable()]
        NEW_MODELER --> INIT_MEMORY[ArgusInitMemoryList()]
        NEW_MODELER --> INIT_STATS[ArgusInitStatistics()]
    end

    subgraph "Source Initialization"
        NEW_SOURCE[ArgusNewSource()] --> ALLOC_SOURCE[calloc(sizeof(struct ArgusSourceStruct))]
        NEW_SOURCE --> SETUP_PCAP[ArgusSetupPcap()]
        NEW_SOURCE --> INIT_BUFFERS[ArgusInitBuffers()]
    end

    subgraph "Output Initialization"
        NEW_OUTPUT[ArgusNewOutput()] --> ALLOC_OUTPUT[calloc(sizeof(struct ArgusOutputStruct))]
        NEW_OUTPUT --> SETUP_CLIENTS[ArgusInitClientManager()]
        NEW_OUTPUT --> INIT_QUEUE[ArgusInitOutputQueue()]
    end

    classDef function fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef alloc fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef setup fill:#fff3e0,stroke:#e65100,stroke-width:2px

    class NEW_MODELER,NEW_SOURCE,NEW_OUTPUT function
    class ALLOC_MODELER,ALLOC_SOURCE,ALLOC_OUTPUT alloc
    class INIT_HASHTABLE,INIT_MEMORY,INIT_STATS,SETUP_PCAP,INIT_BUFFERS,SETUP_CLIENTS,INIT_QUEUE setup
```

## Packet Processing Pipeline

### Detailed Packet Processing Flow

```mermaid
sequenceDiagram
    participant PC as libpcap
    participant CAP as ArgusSource
    participant MOD as ArgusModeler
    participant HT as HashTable
    participant PARSER as ProtocolParser
    participant OUT as ArgusOutput

    %% Packet Capture
    PC->>CAP: pcap_next_ex()
    CAP->>CAP: ArgusProcessPacket()

    %% Packet Dispatch
    CAP->>MOD: ArgusProcessPacketHdrs()

    %% Protocol Parsing
    MOD->>PARSER: ArgusProcessEtherHdr()
    PARSER->>MOD: return packet_data

    %% Flow Management
    MOD->>HT: ArgusFindFlow()
    alt Flow Found
        HT->>MOD: existing_flow
        MOD->>MOD: ArgusUpdateFlow()
    else Flow Not Found
        MOD->>HT: ArgusNewFlow()
        HT->>MOD: new_flow
    end

    %% State Updates
    MOD->>PARSER: ArgusProcessTcpHdr()
    PARSER->>MOD: state_update
    MOD->>MOD: ArgusTallyStats()

    %% Output Generation
    MOD->>OUT: ArgusSendFlowRecord()
    OUT->>OUT: ArgusQueueRecord()
```

### Function-Level Packet Processing

```mermaid
flowchart TD
    PROCESS_PACKET[ArgusProcessPacket()] --> VALIDATE[ArgusValidatePacket()]
    VALIDATE --> PARSE_HDRS[ArgusProcessPacketHdrs()]

    PARSE_HDRS --> ETHER_CHECK{Is Ethernet?}
    ETHER_CHECK -->|Yes| PROCESS_ETHER[ArgusProcessEtherHdr()]
    ETHER_CHECK -->|No| PROCESS_OTHER[ArgusProcessOtherHdr()]

    PROCESS_ETHER --> VLAN_CHECK{Has VLAN?}
    VLAN_CHECK -->|Yes| PROCESS_VLAN[ArgusProcessVlanHdr()]
    VLAN_CHECK -->|No| IP_CHECK{Is IP?}

    PROCESS_VLAN --> IP_CHECK

    IP_CHECK -->|IPv4| PROCESS_IPV4[ArgusProcessIPPacket()]
    IP_CHECK -->|IPv6| PROCESS_IPV6[ArgusProcessIPv6Packet()]
    IP_CHECK -->|No| PROCESS_UNKNOWN[ArgusProcessUnknownProtocol()]

    PROCESS_IPV4 --> IPV4_CHECK{Protocol Type}
    IPV4_CHECK -->|TCP| PROCESS_TCP[ArgusProcessTcpHdr()]
    IPV4_CHECK -->|UDP| PROCESS_UDP[ArgusProcessUdpHdr()]
    IPV4_CHECK -->|ICMP| PROCESS_ICMP[ArgusProcessIcmpHdr()]

    PROCESS_TCP --> FLOW_LOOKUP[ArgusFindFlow()]
    PROCESS_UDP --> FLOW_LOOKUP
    PROCESS_ICMP --> FLOW_LOOKUP

    FLOW_LOOKUP --> FLOW_FOUND{Flow Exists?}
    FLOW_FOUND -->|Yes| UPDATE_FLOW[ArgusUpdateFlow()]
    FLOW_FOUND -->|No| CREATE_FLOW[ArgusNewFlow()]

    UPDATE_FLOW --> UPDATE_STATE[ArgusUpdateState()]
    CREATE_FLOW --> UPDATE_STATE

    UPDATE_STATE --> TALLY_STATS[ArgusTallyStats()]
    TALLY_STATS --> CHECK_TIMEOUT[ArgusCheckTimeout()]

    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef process fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef flow fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px

    class ETHER_CHECK,VLAN_CHECK,IP_CHECK,IPV4_CHECK,FLOW_FOUND decision
    class PROCESS_PACKET,VALIDATE,PARSE_HDRS,PROCESS_ETHER,PROCESS_VLAN,PROCESS_IPV4,PROCESS_IPV6,PROCESS_TCP,PROCESS_UDP,PROCESS_ICMP process
    class FLOW_LOOKUP,UPDATE_FLOW,CREATE_FLOW,UPDATE_STATE,TALLY_STATS,CHECK_TIMEOUT flow
```

## Hash Table Implementation

### Hash Table Algorithm Flow

```mermaid
flowchart TD
    FIND_FLOW[ArgusFindFlow()] --> EXTRACT_KEY[ArgusExtractFlowKey()]
    EXTRACT_KEY --> CALC_HASH[ArgusCalculateHash()]
    CALC_HASH --> GET_BUCKET[GetBucket(hash_value)]
    GET_BUCKET --> SCAN_BUCKET[ScanBucketList()]

    SCAN_BUCKET --> COMPARE_KEY{Key Match?}
    COMPARE_KEY -->|Yes| FOUND[Return Flow]
    COMPARE_KEY -->|No| MORE_ENTRIES{More Entries?}

    MORE_ENTRIES -->|Yes| NEXT_ENTRY[GetNextEntry()]
    MORE_ENTRIES -->|No| NOT_FOUND[Return NULL]

    NEXT_ENTRY --> SCAN_BUCKET

    classDef algorithm fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef result fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px

    class FIND_FLOW,EXTRACT_KEY,CALC_HASH,GET_BUCKET,SCAN_BUCKET,NEXT_ENTRY algorithm
    class COMPARE_KEY,MORE_ENTRIES decision
    class FOUND,NOT_FOUND result
```

### Hash Function Implementation

```mermaid
graph LR
    subgraph "Key Generation"
        PACKET[Packet Headers] --> EXTRACT[ArgusExtractFlowKey()]
        EXTRACT --> FLOW_KEY[24-byte Flow Key]

        subgraph "Key Components"
            SRC_IP[Source IP - 4 bytes]
            DST_IP[Destination IP - 4 bytes]
            SRC_PORT[Source Port - 2 bytes]
            DST_PORT[Destination Port - 2 bytes]
            PROTOCOL[Protocol - 1 byte]
            EXTRA[Extended Fields - 11 bytes]
        end

        FLOW_KEY --> SRC_IP
        FLOW_KEY --> DST_IP
        FLOW_KEY --> SRC_PORT
        FLOW_KEY --> DST_PORT
        FLOW_KEY --> PROTOCOL
        FLOW_KEY --> EXTRA
    end

    subgraph "Hash Calculation"
        FLOW_KEY --> CRC32[CRC32 Hash Function]
        CRC32 --> HASH_VAL[Hash Value]
        HASH_VAL --> MODULO[Modulo Table Size]
        MODULO --> BUCKET_INDEX[Bucket Index]
    end

    classDef data fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef algorithm fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef result fill:#fff3e0,stroke:#e65100,stroke-width:2px

    class PACKET,FLOW_KEY,SRC_IP,DST_IP,SRC_PORT,DST_PORT,PROTOCOL,EXTRA data
    class EXTRACT,CRC32,MODULO algorithm
    class HASH_VAL,BUCKET_INDEX result
```

## TCP State Machine Implementation

### TCP State Transition Logic

```mermaid
stateDiagram-v2
    [*] --> TCP_NONE: New Flow

    TCP_NONE --> TCP_SYN_SENT: SYN
    TCP_SYN_SENT --> TCP_SYN_RECEIVED: SYN/ACK
    TCP_SYN_RECEIVED --> TCP_ESTABLISHED: ACK
    TCP_SYN_SENT --> TCP_ESTABLISHED: ACK

    TCP_ESTABLISHED --> TCP_FIN_WAIT_1: FIN
    TCP_FIN_WAIT_1 --> TCP_FIN_WAIT_2: ACK
    TCP_FIN_WAIT_2 --> TCP_TIME_WAIT: FIN
    TCP_FIN_WAIT_1 --> TCP_CLOSING: FIN/ACK
    TCP_CLOSING --> TCP_TIME_WAIT: ACK

    TCP_ESTABLISHED --> TCP_CLOSE_WAIT: FIN
    TCP_CLOSE_WAIT --> TCP_LAST_ACK: FIN
    TCP_LAST_ACK --> TCP_CLOSED: ACK

    TCP_ESTABLISHED --> TCP_CLOSED: RST
    TCP_SYN_SENT --> TCP_CLOSED: RST
    TCP_SYN_RECEIVED --> TCP_CLOSED: RST

    TCP_TIME_WAIT --> TCP_CLOSED: Timeout (2MSL)
    TCP_CLOSED --> [*]: Flow Cleanup

    note right of TCP_ESTABLISHED
        Data transfer phase
        Update statistics
        Track performance
    end note

    note right of TCP_TIME_WAIT
        2MSL timeout
        Prevent delayed packets
        Ensure clean shutdown
    end note
```

### TCP Processing Function Flow

```mermaid
flowchart TD
    PROCESS_TCP[ArgusProcessTcpHdr()] --> PARSE_HEADER[Parse TCP Header]
    PARSE_HEADER --> EXTRACT_FLAGS[Extract TCP Flags]
    EXTRACT_FLAGS --> UPDATE_FLAGS[Update Flow Flags]

    UPDATE_FLAGS --> STATE_CHECK{Current State}

    STATE_CHECK -->|TCP_NONE| HANDLE_NONE[HandleTcpNoneState()]
    STATE_CHECK -->|TCP_SYN_SENT| HANDLE_SYN_SENT[HandleTcpSynSentState()]
    STATE_CHECK -->|TCP_ESTABLISHED| HANDLE_ESTABLISHED[HandleTcpEstablishedState()]
    STATE_CHECK -->|TCP_FIN_WAIT_1| HANDLE_FIN_WAIT[HandleTcpFinWaitState()]
    STATE_CHECK -->|TCP_CLOSE_WAIT| HANDLE_CLOSE_WAIT[HandleTcpCloseWaitState()]

    HANDLE_NONE --> SYN_CHECK{SYN Flag?}
    SYN_CHECK -->|Yes| SET_SYN_SENT[Set State to SYN_SENT]
    SYN_CHECK -->|No| UPDATE_STATS_NONE[Update Basic Stats]

    HANDLE_ESTABLISHED --> FIN_CHECK{FIN Flag?}
    FIN_CHECK -->|Yes| SET_FIN_WAIT[Set State to FIN_WAIT_1]
    FIN_CHECK -->|No| DATA_CHECK{Data Payload?}
    DATA_CHECK -->|Yes| UPDATE_DATA[Update Data Stats]
    DATA_CHECK -->|No| UPDATE_ACK[Update ACK Stats]

    SET_SYN_SENT --> UPDATE_STATS[Update Connection Stats]
    SET_FIN_WAIT --> UPDATE_STATS
    UPDATE_DATA --> UPDATE_STATS
    UPDATE_ACK --> UPDATE_STATS

    UPDATE_STATS --> CALC_METRICS[Calculate TCP Metrics]
    CALC_METRICS --> UPDATE_JITTER[Update Jitter Calculation]
    UPDATE_JITTER --> CHECK_RETRANS[Check Retransmission]
    CHECK_RETRANS --> RETURN_SUCCESS[Return Success]

    classDef process fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef state fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef metric fill:#f3e5f5,stroke:#4a148c,stroke-width:2px

    class PROCESS_TCP,PARSE_HEADER,EXTRACT_FLAGS,UPDATE_FLAGS,SYN_CHECK,FIN_CHECK,DATA_CHECK process
    class STATE_CHECK decision
    class HANDLE_NONE,HANDLE_SYN_SENT,HANDLE_ESTABLISHED,HANDLE_FIN_WAIT,HANDLE_CLOSE_WAIT state
    class SET_SYN_SENT,SET_FIN_WAIT,UPDATE_STATS_NONE,UPDATE_DATA,UPDATE_ACK,UPDATE_STATS,CALC_METRICS,UPDATE_JITTER,CHECK_RETRANS,RETURN_SUCCESS metric
```

## Memory Management Functions

### Memory Allocation and Deallocation Flow

```mermaid
flowchart TD
    ALLOC_REQUEST[Allocation Request] --> SIZE_CHECK{Size > Pool Threshold?}

    SIZE_CHECK -->|No| POOL_ALLOC[ArgusPoolAlloc()]
    SIZE_CHECK -->|Yes| SYSTEM_ALLOC[ArgusCalloc()]

    POOL_ALLOC --> POOL_CHECK{Pool Available?}
    POOL_CHECK -->|Yes| GET_BLOCK[Get Memory Block]
    POOL_CHECK -->|No| EXPAND_POOL[Expand Memory Pool]
    EXPAND_POOL --> SYSTEM_ALLOC

    GET_BLOCK --> INIT_BLOCK[Initialize Block]
    INIT_BLOCK --> UPDATE_STATS[Update Pool Statistics]
    SYSTEM_ALLOC --> UPDATE_STATS

    UPDATE_STATS --> SET_REFCOUNT[Set Reference Count = 1]
    SET_REFCOUNT --> RETURN_POINTER[Return Memory Pointer]

    %% Deallocation Flow
    FREE_REQUEST[Free Request] --> REFCOUNT_CHECK{Reference Count}
    REFCOUNT_CHECK -->|> 1| DECREMENT[Decrement RefCount]
    REFCOUNT_CHECK -->|= 1| RETURN_POOL[Return to Pool]

    DECREMENT --> RETURN_SUCCESS[Return Success]
    RETURN_POOL --> CLEAR_BLOCK[Clear Memory Block]
    CLEAR_BLOCK --> UPDATE_POOL_STATS[Update Pool Statistics]

    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef alloc fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef free fill:#f3e5f5,stroke:#4a148c,stroke-width:2px
    classDef stats fill:#e3f2fd,stroke:#1565c0,stroke-width:2px

    class SIZE_CHECK,POOL_CHECK,REFCOUNT_CHECK decision
    class POOL_ALLOC,SYSTEM_ALLOC,EXPAND_POOL,GET_BLOCK,INIT_BLOCK alloc
    class DECREMENT,RETURN_POOL,CLEAR_BLOCK free
    class UPDATE_STATS,UPDATE_POOL_STATS,SET_REFCOUNT stats
```

### Memory Pool Structure Operations

```mermaid
graph TB
    subgraph "Memory Pool Structure"
        POOL[ArgusMemoryList]
        HEADER[Memory Header<br/>size, magic, flags]
        BLOCK[Memory Block<br/>actual data]
        FOOTER[Memory Footer<br/>magic, checksum]
    end

    subgraph "Pool Operations"
        ALLOC_POOL[ArgusInitMemoryPool()] --> ALLOC_LARGE[Allocate Large Block]
        ALLOC_LARGE --> LINK_BLOCKS[Link Free Blocks]
        LINK_BLOCKS --> SETUP_MUTEX[Initialize Mutex]

        FIND_BLOCK[ArgusFindFreeBlock()] --> SIZE_MATCH{Block Size Match?}
        SIZE_MATCH -->|Yes| USE_BLOCK[Mark Block as Used]
        SIZE_MATCH -->|No| SPLIT_BLOCK{Split Block?}
        SPLIT_BLOCK -->|Yes| DO_SPLIT[Split into Two Blocks]
        SPLIT_BLOCK -->|No| SEARCH_NEXT[Search Next Block]

        DO_SPLIT --> USE_BLOCK
        SEARCH_NEXT --> SIZE_MATCH
    end

    subgraph "Garbage Collection"
        GC_CHECK[ArgusGCCheck()] --> LOW_WATER{Below Low Water?}
        LOW_WATER -->|No| CHECK_FRAGMENTS[Check Fragmentation]
        LOW_WATER -->|Yes| SHRINK_POOL[Shrink Pool Size]

        CHECK_FRAGMENTS --> HIGH_FRAG{High Fragmentation?}
        HIGH_FRAG -->|Yes| DEFRAG[Defragment Pool]
        HIGH_FRAG -->|No| RETURN_GC[Return from GC]

        DEFRAG --> COMPACT_BLOCKS[Compact Memory Blocks]
        COMPACT_BLOCKS --> RETURN_GC
        SHRINK_POOL --> RETURN_GC
    end

    POOL --> HEADER
    HEADER --> BLOCK
    BLOCK --> FOOTER

    classDef structure fill:#e1f5fe,stroke:#01579b,stroke-width:2px
    classDef operation fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef gc fill:#fff3e0,stroke:#e65100,stroke-width:2px

    class POOL,HEADER,BLOCK,FOOTER structure
    class ALLOC_POOL,ALLOC_LARGE,LINK_BLOCKS,SETUP_MUTEX,FIND_BLOCK,USE_BLOCK,SPLIT_BLOCK,DO_SPLIT,SEARCH_NEXT operation
    class GC_CHECK,LOW_WATER,HIGH_FRAG,SHRINK_POOL,CHECK_FRAGMENTS,DEFRAG,COMPACT_BLOCKS gc
```

## Output Processing Functions

### Flow Record Generation and Distribution

```mermaid
sequenceDiagram
    participant MOD as ArgusModeler
    participant REC as Record Generator
    participant DSR as DSR Builder
    participant QUEUE as Output Queue
    participant FILTER as Filter Engine
    participant CLIENT as Client Manager
    participant SOCK as Socket Layer

    MOD->>REC: ArgusSendFlowRecord(flow)
    REC->>DSR: ArgusBuildDSRArray(flow)
    DSR->>DSR: Add transport DSR
    DSR->>DSR: Add flow DSR
    DSR->>DSR: Add time DSR
    DSR->>REC: Complete DSR array

    REC->>REC: ArgusSerializeRecord()
    REC->>QUEUE: ArgusQueueRecord()

    par Parallel Client Processing
        QUEUE->>FILTER: Get next client
        FILTER->>FILTER: ArgusFilterMatch()
        alt Filter Match
            FILTER->>CLIENT: ArgusSendToClient()
            CLIENT->>SOCK: write(socket, record)
            SOCK->>CLIENT: bytes_sent
            CLIENT->>FILTER: success/failure
        else No Match
            FILTER->>QUEUE: Skip client
        end
    end

    FILTER->>QUEUE: All clients processed
    QUEUE->>REC: Distribution complete
```

### DSR (Data Structure Record) Building

```mermaid
flowchart TD
    BUILD_DSR[ArgusBuildDSRArray()] --> INIT_DSR[Initialize DSR Array]
    INIT_DSR --> TRANSPORT_DSR[AddTransportDSR()]
    TRANSPORT_DSR --> FLOW_DSR[AddFlowDSR()]
    FLOW_DSR --> TIME_DSR[AddTimeDSR()]
    TIME_DSR --> METRIC_DSR[AddMetricDSR()]

    TRANSPORT_DSR --> BUILD_TCP[BuildTcpDSR()]
    BUILD_TCP --> TCP_HEADER[TCP Header Data]
    BUILD_TCP --> TCP_PERF[TCP Performance Metrics]
    BUILD_TCP --> TCP_STATE[Connection State]

    FLOW_DSR --> BUILD_FLOW[BuildFlowDSR()]
    BUILD_FLOW --> FLOW_5TUPLE[5-tuple Flow ID]
    BUILD_FLOW --> FLOW_STATUS[Flow Status Flags]
    BUILD_FLOW --> FLOW_COUNTERS[Packet/Byte Counters]

    TIME_DSR --> BUILD_TIME[BuildTimeDSR()]
    BUILD_TIME --> START_TIME[Flow Start Time]
    BUILD_TIME --> END_TIME[Flow End Time]
    BUILD_TIME --> DURATION[Flow Duration]

    METRIC_DSR --> BUILD_METRIC[BuildMetricDSR()]
    BUILD_METRIC --> JITTER[Jitter Calculation]
    BUILD_METRIC --> LOSS[Packet Loss Metrics]
    BUILD_METRIC --> THROUGHPUT[Throughput Analysis]

    classDef builder fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef dsr fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px
    classDef data fill:#fff3e0,stroke:#e65100,stroke-width:2px

    class BUILD_DSR,INIT_DSR,TRANSPORT_DSR,FLOW_DSR,TIME_DSR,METRIC_DSR builder
    class BUILD_TCP,BUILD_FLOW,BUILD_TIME,BUILD_METRIC dsr
    class TCP_HEADER,TCP_PERF,TCP_STATE,FLOW_5TUPLE,FLOW_STATUS,FLOW_COUNTERS,START_TIME,END_TIME,DURATION,JITTER,LOSS,THROUGHPUT data
```

These function-level diagrams provide a comprehensive view of the internal workings of the Argus system, showing exact function call hierarchies, algorithm implementations, and data flow patterns. They are essential for understanding the detailed technical implementation and for debugging, optimization, and extending the system functionality.