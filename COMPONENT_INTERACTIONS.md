# Component Interactions in Argus

## Overview

This document details how the various components of the Argus network monitoring system interact with each other, including data flow, communication patterns, and inter-component dependencies.

## Core Component Interactions

### 1. Packet Processing Pipeline

#### ArgusSource → ArgusModeler Interaction

**Data Flow:**
- **Direction**: Unidirectional flow of packet data
- **Mechanism**: Direct function calls with packet data structures
- **Frequency**: High-frequency (millions of packets per second)

**Key Functions:**
```c
// In ArgusSource.c
int ArgusProcessPacket(struct ArgusSource *source, void *packet, int length)
{
    // Calls ArgusModeler for packet processing
    return ArgusProcessPacketHdrs(source->ArgusModel, packet, length);
}
```

**Data Structures:**
```c
struct ArgusPacketStruct {
    void *data;           // Raw packet data
    int length;           // Packet length
    struct timeval ts;    // Timestamp
    int caplen;           // Captured length
    struct pcap_pkthdr *pkthdr; // PCAP header
};
```

#### ArgusModeler → Hash Table Interaction

**Data Flow:**
- **Direction**: Bidirectional (lookup and insert operations)
- **Mechanism**: Hash table operations with thread synchronization
- **Frequency**: High-frequency with O(1) average complexity

**Key Functions:**
```c
// Flow lookup and management
struct ArgusFlowStruct *ArgusFindFlow(struct ArgusModeler *model, void *key);
struct ArgusFlowStruct *ArgusNewFlow(struct ArgusModeler *model);
void ArgusDeleteFlow(struct ArgusModeler *model, struct ArgusFlowStruct *flow);
```

**Synchronization:**
```c
#if defined(ARGUS_THREADS)
pthread_mutex_lock(&model->flowtable->lock);
// Hash table operations
pthread_mutex_unlock(&model->flowtable->lock);
#endif
```

### 2. Protocol Parser Interactions

#### Parser Hierarchy

```
ArgusProcessPacketHdrs()
├── ArgusProcessEtherHdr()
│   ├── ArgusProcessVlanHdr()
│   └── ArgusProcessMplsHdr()
├── ArgusProcessIPPacket()
│   ├── ArgusProcessTcpHdr()
│   ├── ArgusProcessUdpHdr()
│   ├── ArgusProcessIcmpHdr()
│   └── ArgusProcessEspHdr()
└── ArgusProcessIpv6Packet()
    ├── ArgusProcessTcpHdr()
    ├── ArgusProcessUdpHdr()
    └── ArgusProcessIcmpv6Hdr()
```

#### Parser Communication Patterns

**Layer 2 → Layer 3 Interaction:**
```c
int ArgusProcessEtherHdr(struct ArgusModeler *model, struct ether_header *eh, int length)
{
    switch (ntohs(eh->ether_type)) {
        case ETHERTYPE_IP:
            return ArgusProcessIPPacket(model, packet, length);
        case ETHERTYPE_IPV6:
            return ArgusProcessIPv6Packet(model, packet, length);
        case ETHERTYPE_VLAN:
            return ArgusProcessVlanHdr(model, packet, length);
    }
}
```

**Layer 3 → Layer 4 Interaction:**
```c
int ArgusProcessIPPacket(struct ArgusModeler *model, struct ip *ip, int length)
{
    switch (ip->ip_p) {
        case IPPROTO_TCP:
            return ArgusProcessTcpHdr(model, tcp, length);
        case IPPROTO_UDP:
            return ArgusProcessUdpHdr(model, udp, length);
        case IPPROTO_ICMP:
            return ArgusProcessIcmpHdr(model, icmp, length);
    }
}
```

### 3. Memory Management Interactions

#### Memory Pool System

**Component → Memory Pool Interaction:**
```c
// Memory allocation with tracking
void *ArgusCalloc(size_t count, size_t size)
{
    void *ptr = calloc(count, size);
    if (ptr != NULL) {
        // Update memory pool statistics
        ArgusMemoryList->out++;
        ArgusMemoryList->total += (count * size);
    }
    return ptr;
}
```

**Flow Object Lifecycle:**
```
ArgusNewFlow()
├── ArgusCalloc() → Memory Pool
├── Initialize flow structure
├── Insert into hash table
├── Update statistics (multiple calls)
└── ArgusDeleteFlow()
    ├── Remove from hash table
    ├── Reference count check
    └── ArgusFree() → Memory Pool
```

### 4. Output Processing Interactions

#### ArgusModeler → ArgusOutput Communication

**Data Flow:**
- **Direction**: Unidirectional flow of flow records
- **Mechanism**: Queue-based producer-consumer pattern
- **Frequency**: Periodic and event-driven

**Key Functions:**
```c
void ArgusSendFlowRecord(struct ArgusModeler *model, struct ArgusFlowStruct *flow)
{
    struct ArgusRecordStruct record;

    // Serialize flow record
    ArgusSerializeFlowRecord(&record, flow);

    // Queue for output processing
    ArgusQueueOutputRecord(model->ArgusOutput, &record);
}
```

#### Output → Client Communication

**Client Management:**
```c
struct ArgusClientStruct {
    int fd;                              // Socket descriptor
    struct sockaddr_in addr;             // Client address
    struct ArgusFilterStruct *filter;    // Client-specific filter
    pthread_mutex_t lock;                // Client synchronization
    int status;                          // Connection status
};
```

**Record Distribution:**
```c
int ArgusDistributeRecord(struct ArgusOutputStruct *output, struct ArgusRecordStruct *record)
{
    int distributed = 0;

    for (int i = 0; i < output->client_count; i++) {
        struct ArgusClientStruct *client = output->clients[i];

        // Apply client-specific filtering
        if (ArgusFilterMatch(client->filter, record)) {
            if (write(client->fd, record, record->length) > 0) {
                distributed++;
            }
        }
    }

    return distributed;
}
```

### 5. Threading and Synchronization

#### Thread Interaction Patterns

**Producer-Consumer Pattern:**
```c
// Capture thread → Processing thread
struct ArgusThreadQueue {
    struct ArgusPacketStruct *packets;
    int head, tail, size;
    pthread_mutex_t lock;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
};

void *ArgusCaptureThread(void *arg)
{
    while (running) {
        struct ArgusPacketStruct *packet = ArgusCapturePacket();

        pthread_mutex_lock(&queue->lock);
        while (queue->size == QUEUE_MAX) {
            pthread_cond_wait(&queue->not_full, &queue->lock);
        }

        queue->packets[queue->tail] = packet;
        queue->tail = (queue->tail + 1) % QUEUE_MAX;
        queue->size++;

        pthread_cond_signal(&queue->not_empty);
        pthread_mutex_unlock(&queue->lock);
    }
}
```

**Thread Pool Management:**
```c
struct ArgusThreadPool {
    pthread_t *threads;              // Thread array
    int thread_count;                // Number of threads
    struct ArgusTaskQueue *queue;    // Task queue
    pthread_mutex_t lock;            // Pool synchronization
    pthread_cond_t work_available;   // Work notification
};
```

### 6. Event System Interactions

#### ArgusEvents Component Integration

**Event Sources:**
```c
enum ArgusEventType {
    ARGUS_EVENT_FLOW_START,      // New flow detected
    ARGUS_EVENT_FLOW_END,        // Flow completed
    ARGUS_EVENT_TIMEOUT,         // Flow timeout
    ARGUS_EVENT_ERROR,           // Error condition
    ARGUS_EVENT_STATUS,          // Status update
    ARGUS_EVENT_CONFIG_CHANGE    // Configuration change
};
```

**Event Processing:**
```c
void ArgusProcessEvent(struct ArgusEventStruct *event)
{
    switch (event->type) {
        case ARGUS_EVENT_FLOW_START:
            ArgusHandleFlowStart(event->data);
            break;
        case ARGUS_EVENT_FLOW_END:
            ArgusHandleFlowEnd(event->data);
            break;
        case ARGUS_EVENT_TIMEOUT:
            ArgusHandleTimeout(event->data);
            break;
    }
}
```

### 7. Client Tool Interactions

#### Client Library Integration

**Common Client Functions:**
```c
// Connection management
int ArgusClientConnect(const char *hostname, int port);
int ArgusClientDisconnect(void);

// Data retrieval
int ArgusReadRecord(struct ArgusClientStruct *client, struct ArgusRecordStruct *record);
int ArgusFilterRecords(struct ArgusClientStruct *client, const char *filter_expr);

// Analysis functions
int ArgusClusterRecords(struct ArgusRecordStruct **records, int count, const char *cluster_expr);
int ArgusSortRecords(struct ArgusRecordStruct **records, int count, const char *sort_expr);
```

#### Python Interface Interactions

**C Extension Integration:**
```c
// argusPython.c - Python C extension
static PyObject *py_argus_read_record(PyObject *self, PyObject *args)
{
    struct ArgusClientStruct *client;
    struct ArgusRecordStruct record;

    // Parse Python arguments
    if (!PyArg_ParseTuple(args, "l", &client)) {
        return NULL;
    }

    // Read record using C library
    if (ArgusReadRecord(client, &record) > 0) {
        // Convert C record to Python object
        return PyArgusRecord_FromStruct(&record);
    }

    Py_RETURN_NONE;
}
```

### 8. Configuration System Interactions

#### Configuration File Processing

**Configuration Parser:**
```c
int ArgusParseResourceFile(struct ArgusConfigStruct *config, const char *filename)
{
    FILE *fp = fopen(filename, "r");
    char line[ARGUS_MAXLINE];

    while (fgets(line, sizeof(line), fp)) {
        ArgusParseConfigLine(config, line);
    }

    fclose(fp);
    return 0;
}
```

**Configuration Application:**
```c
void ArgusApplyConfiguration(struct ArgusModeler *model, struct ArgusConfigStruct *config)
{
    // Apply configuration to components
    model->flow_timeout = config->flow_timeout;
    model->max_flows = config->max_flows;
    model->capture_filter = config->capture_filter;

    // Update output configuration
    model->ArgusOutput->output_format = config->output_format;
    model->ArgusOutput->client_port = config->client_port;
}
```

## Inter-Component Dependencies

### Dependency Graph

```
argus.c (Main)
├── ArgusSource.c
│   ├── libpcap (External)
│   └── ArgusModeler.c
│       ├── ArgusHashTable (Internal)
│       ├── Protocol Parsers
│       │   ├── ArgusTcp.c
│       │   ├── ArgusUdp.c
│       │   └── ArgusIcmp.c
│       ├── ArgusMemory.c
│       └── ArgusOutput.c
│           ├── Socket Management
│           ├── Client Management
│           └── Filter Engine
├── ArgusEvents.c
└── Configuration System
```

### Critical Path Dependencies

1. **Packet Processing Path:**
   - `libpcap` → `ArgusSource` → `ArgusModeler` → `Protocol Parsers` → `Hash Table`

2. **Flow Management Path:**
   - `ArgusModeler` → `Hash Table` → `Memory Pool` → `Statistics Engine`

3. **Output Distribution Path:**
   - `ArgusModeler` → `ArgusOutput` → `Filter Engine` → `Socket Management`

## Communication Protocols

### Internal Component Communication

1. **Function Calls:** Synchronous, direct function invocation
2. **Queue-based:** Asynchronous producer-consumer patterns
3. **Shared Memory:** Lock-based shared data structures
4. **Signals:** Event notification and thread synchronization

### External System Communication

1. **Socket Protocol:** Custom binary protocol for client communication
2. **File I/O:** Persistent storage and configuration reading
3. **System Calls:** Operating system interaction (network, memory, process management)

This component interaction model provides a robust, scalable, and maintainable architecture that supports high-performance network monitoring while maintaining clear separation of concerns and well-defined interfaces between components.