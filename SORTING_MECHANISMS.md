# Sorting and Data Organization Mechanisms in Argus

## Overview

This document provides a comprehensive analysis of the sorting algorithms, data organization mechanisms, and optimization strategies implemented in the Argus network monitoring system. Argus employs various sorting and organization techniques to efficiently manage and process large volumes of network flow data.

## Hash Table-Based Flow Organization

### Primary Sorting Mechanism: Hash Tables

The primary "sorting" mechanism in Argus is a custom hash table implementation that provides O(1) average-case lookup performance for flow identification and management.

#### Hash Table Structure

```c
struct ArgusHashTable {
    unsigned int size;                        // Number of buckets
    int bins, items;                         // Bucket and item counts
    struct ArgusHashTableHeader **array;     // Dynamic bucket array
    #if defined(ARGUS_THREADS)
    pthread_mutex_t lock;                    // Thread safety
    #endif
};

struct ArgusHashTableHeader {
    struct ArgusHashTableHeader *nxt, *prv;  // Linked list chaining
    struct ArgusHashTable *htbl;             // Parent table reference
    void *object;                            // Flow object pointer
    struct ArgusHashStruct hstruct;          // 24-byte hash key
};
```

#### Hash Function Algorithm

```c
unsigned int ArgusHashFunction(struct ArgusHashStruct *hstruct) {
    unsigned int hash = 0;
    unsigned char *key = (unsigned char *)hstruct;

    // CRC32-based hash with custom seed
    for (int i = 0; i < 24; i++) {
        hash = (hash << 8) ^ crc32_table[(hash >> 24) ^ key[i]];
    }

    // Modulo operation to map to bucket
    return (hash % table->size);
}
```

#### Flow Key Generation (24-byte)

```
Bytes 0-3:   Source IP Address (IPv4) or First 4 bytes of IPv6
Bytes 4-7:   Destination IP Address (IPv4) or Next 4 bytes of IPv6
Bytes 8-9:   Source Port
Bytes 10-11: Destination Port
Bytes 12:    Protocol Type (TCP/UDP/ICMP/etc.)
Bytes 13-23: Extended fields (VLAN ID, MPLS labels, etc.)
```

### Hash Table Operations

#### Flow Lookup Algorithm

```mermaid
flowchart TD
    START[ArgusFindFlow()] --> EXTRACT_KEY[Extract 24-byte Flow Key]
    EXTRACT_KEY --> CALC_HASH[Calculate Hash Value]
    CALC_HASH --> GET_BUCKET[Get Bucket Index]
    GET_BUCKET --> SCAN_LIST[Scan Bucket Linked List]

    SCAN_LIST --> COMPARE_KEY{Compare Keys}
    COMPARE_KEY -->|Match| FOUND[Return Flow Object]
    COMPARE_KEY -->|No Match| NEXT_ENTRY{Next Entry?}
    NEXT_ENTRY -->|Yes| SCAN_LIST
    NEXT_ENTRY -->|No Match| NOT_FOUND[Return NULL]

    classDef algorithm fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef result fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px

    class START,EXTRACT_KEY,CALC_HASH,GET_BUCKET,SCAN_LIST algorithm
    class COMPARE_KEY,NEXT_ENTRY decision
    class FOUND,NOT_FOUND result
```

#### Dynamic Hash Table Resizing

```c
int ArgusResizeHashTable(struct ArgusHashTable *table, int new_size) {
    struct ArgusHashTableHeader **new_array;
    struct ArgusHashTableHeader *entry, *next;
    unsigned int new_hash;

    // Allocate new bucket array
    new_array = calloc(new_size, sizeof(struct ArgusHashTableHeader *));
    if (new_array == NULL) {
        return -1;
    }

    // Rehash all existing entries
    for (int i = 0; i < table->size; i++) {
        entry = table->array[i];
        while (entry != NULL) {
            next = entry->nxt;

            // Calculate new hash position
            new_hash = ArgusHashFunction(&entry->hstruct) % new_size;

            // Insert into new bucket
            entry->nxt = new_array[new_hash];
            new_array[new_hash] = entry;

            entry = next;
        }
    }

    // Update table structure
    free(table->array);
    table->array = new_array;
    table->size = new_size;

    return 0;
}
```

## Queue-Based Data Organization

### Priority Queue Implementation

Argus uses priority queues for managing flow records based on timing and priority criteria.

#### Queue Structure

```c
struct ArgusQueueStruct {
    struct ArgusQueueHeader *start, *end;   // Queue boundaries
    int count;                              // Queue length
    pthread_mutex_t lock;                   // Thread safety
    pthread_cond_t not_empty;               // Empty condition
    pthread_cond_t not_full;                // Full condition
    int max_size;                           // Maximum queue size
};

struct ArgusQueueHeader {
    struct ArgusQueueHeader *nxt, *prv;    // Linked list pointers
    void *object;                          // Queue item
    struct timeval timestamp;              // Priority timestamp
    int priority;                          // Priority level
};
```

#### Priority Queue Operations

```c
// Insert with priority ordering
int ArgusQueueInsertPriority(struct ArgusQueueStruct *queue,
                            void *object, int priority,
                            struct timeval *timestamp) {
    struct ArgusQueueHeader *new_header;
    struct ArgusQueueHeader *current;

    // Allocate new queue header
    new_header = ArgusCalloc(1, sizeof(struct ArgusQueueHeader));
    new_header->object = object;
    new_header->priority = priority;
    if (timestamp) {
        new_header->timestamp = *timestamp;
    } else {
        gettimeofday(&new_header->timestamp, NULL);
    }

    // Insert in priority order
    pthread_mutex_lock(&queue->lock);

    current = queue->start;
    while (current != NULL) {
        if (priority > current->priority ||
            (priority == current->priority &&
             timercmp(&new_header->timestamp, &current->timestamp, <))) {
            break;
        }
        current = current->nxt;
    }

    // Insert into queue
    if (current == NULL) {
        // Insert at end
        if (queue->end == NULL) {
            queue->start = queue->end = new_header;
        } else {
            queue->end->nxt = new_header;
            new_header->prv = queue->end;
            queue->end = new_header;
        }
    } else {
        // Insert before current
        new_header->nxt = current;
        new_header->prv = current->prv;
        if (current->prv == NULL) {
            queue->start = new_header;
        } else {
            current->prv->nxt = new_header;
        }
        current->prv = new_header;
    }

    queue->count++;
    pthread_cond_signal(&queue->not_empty);
    pthread_mutex_unlock(&queue->lock);

    return 0;
}
```

## Memory Pool Sorting and Organization

### Block-Based Memory Management

Argus implements sophisticated memory pool management with implicit sorting by size and usage patterns.

#### Memory Pool Organization

```c
struct ArgusMemoryPool {
    struct ArgusMemoryHeader *free_blocks[16]; // Size-based buckets
    struct ArgusMemoryHeader *used_blocks;     // Used block list
    size_t total_size;                         // Total pool size
    size_t free_size;                          // Available memory
    pthread_mutex_t lock;                      // Thread safety
};

// Size categories for efficient allocation
static const size_t size_categories[] = {
    64, 128, 256, 512, 1024, 2048, 4096, 8192,
    16384, 32768, 65536, 131072, 262144, 524288, 1048576, 2097152
};
```

#### Best-Fit Allocation Algorithm

```mermaid
flowchart TD
    ALLOC[ArgusPoolAlloc()] --> SIZE_REQ[Get Required Size]
    SIZE_REQ --> FIND_CATEGORY[Find Size Category]
    FIND_CATEGORY --> CHECK_BUCKET{Bucket Available?}

    CHECK_BUCKET -->|Yes| SCAN_BUCKET[Scan Free Blocks]
    CHECK_BUCKET -->|No| NEXT_CATEGORY{Next Category?}
    NEXT_CATEGORY -->|Yes| FIND_CATEGORY
    NEXT_CATEGORY -->|No| ALLOC_LARGE[Allocate Large Block]

    SCAN_BUCKET --> BEST_FIT{Best Fit Found?}
    BEST_FIT -->|Yes| USE_BLOCK[Mark Block as Used]
    BEST_FIT -->|No| SPLIT_BLOCK{Split Large Block?}
    SPLIT_BLOCK -->|Yes| DO_SPLIT[Split Block]
    SPLIT_BLOCK -->|No| CONTINUE_SCAN[Continue Scan]

    DO_SPLIT --> USE_BLOCK
    CONTINUE_SCAN --> SCAN_BUCKET
    ALLOC_LARGE --> USE_BLOCK

    USE_BLOCK --> UPDATE_STATS[Update Statistics]
    UPDATE_STATS --> RETURN_PTR[Return Pointer]

    classDef algorithm fill:#e3f2fd,stroke:#1565c0,stroke-width:2px
    classDef decision fill:#fff3e0,stroke:#e65100,stroke-width:2px,diamond
    classDef result fill:#e8f5e8,stroke:#1b5e20,stroke-width:2px

    class ALLOC,SIZE_REQ,FIND_CATEGORY,SCAN_BUCKET,SPLIT_BLOCK,DO_SPLIT,CONTINUE_SCAN,ALLOC_LARGE,USE_BLOCK,UPDATE_STATS,RETURN_PTR algorithm
    class CHECK_BUCKET,BEST_FIT,NEXT_CATEGORY decision
    class result
```

## Temporal Sorting Mechanisms

### Time-Based Flow Organization

Argus implements several time-based sorting mechanisms for efficient flow management and aging.

#### Flow Timeout Management

```c
struct ArgusTimeoutStruct {
    struct ArgusQueueHeader *active_flows;    // Active flow queue
    struct ArgusQueueHeader *timeout_queue;   // Timeout processing queue
    struct timeval last_timeout;              // Last timeout processing
    int timeout_interval;                     // Timeout interval (seconds)
    int max_flows;                           // Maximum flow count
};

int ArgusProcessTimeouts(struct ArgusModeler *model) {
    struct ArgusFlowStruct *flow;
    struct timeval current_time;
    struct timeval timeout_time;

    gettimeofday(&current_time, NULL);

    // Process timeout queue
    while (model->timeout_queue->start != NULL) {
        flow = (struct ArgusFlowStruct *)model->timeout_queue->start->object;

        // Calculate timeout time
        timeradd(&flow->last_seen, &model->flow_timeout, &timeout_time);

        if (timercmp(&timeout_time, &current_time, <=)) {
            // Flow has timed out
            ArgusTimeoutFlow(model, flow);
        } else {
            // No more flows to timeout
            break;
        }
    }

    return 0;
}
```

#### Temporal Queue Organization

```c
// Time-ordered queue for efficient expiration
int ArgusInsertTimeoutQueue(struct ArgusModeler *model,
                           struct ArgusFlowStruct *flow) {
    struct ArgusQueueHeader *new_header;
    struct ArgusQueueHeader *current;
    struct timeval flow_timeout;

    // Calculate flow expiration time
    timeradd(&flow->last_seen, &model->flow_timeout, &flow_timeout);

    // Create queue header
    new_header = ArgusCalloc(1, sizeof(struct ArgusQueueHeader));
    new_header->object = flow;
    new_header->timestamp = flow_timeout;

    // Insert in chronological order
    pthread_mutex_lock(&model->timeout_queue->lock);

    current = model->timeout_queue->start;
    while (current != NULL &&
           timercmp(&current->timestamp, &flow_timeout, <)) {
        current = current->nxt;
    }

    // Insert at correct position
    if (current == NULL) {
        // Append to end
        if (model->timeout_queue->end == NULL) {
            model->timeout_queue->start = model->timeout_queue->end = new_header;
        } else {
            model->timeout_queue->end->nxt = new_header;
            new_header->prv = model->timeout_queue->end;
            model->timeout_queue->end = new_header;
        }
    } else {
        // Insert before current
        new_header->nxt = current;
        new_header->prv = current->prv;
        if (current->prv == NULL) {
            model->timeout_queue->start = new_header;
        } else {
            current->prv->nxt = new_header;
        }
        current->prv = new_header;
    }

    model->timeout_queue->count++;
    pthread_mutex_unlock(&model->timeout_queue->lock);

    return 0;
}
```

## Statistical Data Organization

### Multi-level Statistical Aggregation

Argus organizes statistical data using hierarchical aggregation techniques for efficient storage and retrieval.

#### Statistical Data Structure

```c
struct ArgusStatStruct {
    // Counter statistics
    uint64_t src_packets, dst_packets;
    uint64_t src_bytes, dst_bytes;

    // Time-based statistics
    struct timeval start_time, end_time;
    struct timeval src_last_time, dst_last_time;

    // Rate calculations
    double src_rate, dst_rate;
    double avg_rate;

    // Performance metrics
    double jitter;
    double loss_percentage;
    uint32_t retransmissions;

    // Data type optimization
    uint8_t src_pkt_type, dst_pkt_type;    // Dynamic data types
    uint8_t src_byte_type, dst_byte_type;  // Based on value ranges
};
```

#### Dynamic Data Type Selection

```c
void ArgusOptimizeDataTypes(struct ArgusStatStruct *stats) {
    // Optimize packet counter data types
    if (stats->src_packets < 256) {
        stats->src_pkt_type = ARGUS_UINT8;
    } else if (stats->src_packets < 65536) {
        stats->src_pkt_type = ARGUS_UINT16;
    } else if (stats->src_packets < 4294967296ULL) {
        stats->src_pkt_type = ARGUS_UINT32;
    } else {
        stats->src_pkt_type = ARGUS_UINT64;
    }

    // Optimize byte counter data types
    if (stats->src_bytes < 256) {
        stats->src_byte_type = ARGUS_UINT8;
    } else if (stats->src_bytes < 65536) {
        stats->src_byte_type = ARGUS_UINT16;
    } else if (stats->src_bytes < 4294967296ULL) {
        stats->src_byte_type = ARGUS_UINT32;
    } else {
        stats->src_byte_type = ARGUS_UINT64;
    }

    // Similar optimization for destination counters
    ArgusOptimizeDestinationTypes(stats);
}
```

## Client-Side Sorting Mechanisms

### Flow Record Sorting in Client Tools

The Argus client tools implement various sorting algorithms for organizing flow data for analysis and reporting.

#### Record Comparison Framework

```c
struct ArgusSortStruct {
    char *field;                            // Sort field name
    int direction;                          // ASC/DESC
    int numeric;                            // Numeric vs string sort
    struct ArgusSortStruct *next;           // Multi-level sorting
};

int ArgusCompareRecords(struct ArgusRecordStruct *rec1,
                       struct ArgusRecordStruct *rec2,
                       struct ArgusSortStruct *sort criteria) {
    int result = 0;
    struct ArgusSortStruct *current = sort_criteria;

    while (current != NULL && result == 0) {
        switch (current->field_type) {
            case ARGUS_SORT_START_TIME:
                result = ArgusCompareTimeval(&rec1->start_time, &rec2->start_time);
                break;

            case ARGUS_SORT_DURATION:
                result = ArgusCompareDouble(rec1->duration, rec2->duration);
                break;

            case ARGUS_SORT_SRC_ADDR:
                result = ArgusCompareIPAddr(&rec1->src_addr, &rec2->src_addr);
                break;

            case ARGUS_SORT_DST_ADDR:
                result = ArgusCompareIPAddr(&rec1->dst_addr, &rec2->dst_addr);
                break;

            case ARGUS_SORT_SRC_PORT:
                result = ArgusCompareInt(rec1->src_port, rec2->src_port);
                break;

            case ARGUS_SORT_DST_PORT:
                result = ArgusCompareInt(rec1->dst_port, rec2->dst_port);
                break;

            case ARGUS_SORT_BYTES:
                result = ArgusCompareUInt64(rec1->bytes, rec2->bytes);
                break;

            case ARGUS_SORT_PACKETS:
                result = ArgusCompareUInt64(rec1->packets, rec2->packets);
                break;
        }

        // Apply sort direction
        if (current->direction == ARGUS_SORT_DESC) {
            result = -result;
        }

        current = current->next;
    }

    return result;
}
```

#### QuickSort Implementation for Large Datasets

```c
void ArgusQuickSortRecords(struct ArgusRecordStruct **records,
                          int left, int right,
                          struct ArgusSortStruct *sort_criteria) {
    int i, j;
    struct ArgusRecordStruct *pivot;
    struct ArgusRecordStruct *temp;

    if (left < right) {
        // Choose pivot (middle element)
        pivot = records[(left + right) / 2];
        i = left;
        j = right;

        // Partition
        while (i <= j) {
            while (ArgusCompareRecords(records[i], pivot, sort_criteria) < 0) {
                i++;
            }
            while (ArgusCompareRecords(records[j], pivot, sort_criteria) > 0) {
                j--;
            }
            if (i <= j) {
                // Swap elements
                temp = records[i];
                records[i] = records[j];
                records[j] = temp;
                i++;
                j--;
            }
        }

        // Recursively sort partitions
        ArgusQuickSortRecords(records, left, j, sort_criteria);
        ArgusQuickSortRecords(records, i, right, sort_criteria);
    }
}
```

#### MergeSort for Stable Sorting

```c
void ArgusMergeSortRecords(struct ArgusRecordStruct **records,
                          int left, int right,
                          struct ArgusSortStruct *sort_criteria) {
    int mid;

    if (left < right) {
        mid = (left + right) / 2;

        // Recursively sort both halves
        ArgusMergeSortRecords(records, left, mid, sort_criteria);
        ArgusMergeSortRecords(records, mid + 1, right, sort_criteria);

        // Merge sorted halves
        ArgusMergeRecords(records, left, mid, right, sort_criteria);
    }
}

void ArgusMergeRecords(struct ArgusRecordStruct **records,
                      int left, int mid, int right,
                      struct ArgusSortStruct *sort_criteria) {
    int i, j, k;
    int n1 = mid - left + 1;
    int n2 = right - mid;

    // Create temporary arrays
    struct ArgusRecordStruct **L = malloc(n1 * sizeof(struct ArgusRecordStruct *));
    struct ArgusRecordStruct **R = malloc(n2 * sizeof(struct ArgusRecordStruct *));

    // Copy data to temporary arrays
    for (i = 0; i < n1; i++) {
        L[i] = records[left + i];
    }
    for (j = 0; j < n2; j++) {
        R[j] = records[mid + 1 + j];
    }

    // Merge temporary arrays back into records
    i = 0; j = 0; k = left;

    while (i < n1 && j < n2) {
        if (ArgusCompareRecords(L[i], R[j], sort_criteria) <= 0) {
            records[k] = L[i];
            i++;
        } else {
            records[k] = R[j];
            j++;
        }
        k++;
    }

    // Copy remaining elements
    while (i < n1) {
        records[k] = L[i];
        i++;
        k++;
    }
    while (j < n2) {
        records[k] = R[j];
        j++;
        k++;
    }

    free(L);
    free(R);
}
```

## Performance Optimization Techniques

### Cache-Friendly Data Organization

Argus implements several cache-friendly organization strategies to optimize performance:

#### Memory Alignment and Padding

```c
// Align structures to cache line boundaries (64 bytes)
struct __attribute__((aligned(64))) ArgusFlowStruct {
    // Frequently accessed fields at beginning
    struct ArgusHashTableHeader htblbuf;
    struct ArgusTimeStat stime, dtime;
    unsigned int state, status;

    // Less frequently accessed fields
    struct ArgusCanonRecord canon;
    struct ArgusDSRHeader *dsrs[ARGUSMAXDSRTYPE];

    // Padding to maintain cache line alignment
    char padding[64 - (sizeof(struct ArgusHashTableHeader) +
                      2 * sizeof(struct ArgusTimeStat) +
                      2 * sizeof(unsigned int) +
                      sizeof(struct ArgusCanonRecord) +
                      ARGUSMAXDSRTYPE * sizeof(struct ArgusDSRHeader *)) % 64];
};
```

#### Data Locality Optimization

```c
// Group related data structures together
struct ArgusFlowCluster {
    struct ArgusFlowStruct *flows[16];      // Related flows
    int flow_count;                         // Number of flows
    struct timeval cluster_time;           // Cluster timestamp
    struct ArgusNetStruct net;             // Network information
};
```

## Algorithm Complexity Analysis

### Time Complexity of Sorting Operations

| Operation | Best Case | Average Case | Worst Case | Space Complexity |
|-----------|-----------|--------------|------------|------------------|
| Hash Table Lookup | O(1) | O(1) | O(n) | O(n) |
| Hash Table Insert | O(1) | O(1) | O(n) | O(1) |
| Priority Queue Insert | O(1) | O(log n) | O(log n) | O(1) |
| Priority Queue Extract | O(log n) | O(log n) | O(log n) | O(log n) |
| QuickSort | O(n log n) | O(n log n) | O(n²) | O(log n) |
| MergeSort | O(n log n) | O(n log n) | O(n log n) | O(n) |
| Binary Search | O(1) | O(log n) | O(log n) | O(1) |

### Memory Usage Optimization

```c
// Memory-efficient flow key comparison
int ArgusCompareFlowKeys(struct ArgusHashStruct *key1,
                        struct ArgusHashStruct *key2) {
    // Use memcmp for fast comparison
    return memcmp(key1, key2, sizeof(struct ArgusHashStruct));
}

// Efficient flow record serialization
int ArgusSerializeRecordCompact(struct ArgusRecordStruct *record,
                               unsigned char *buffer, int buffer_size) {
    int offset = 0;

    // Pack data tightly to minimize storage
    memcpy(buffer + offset, &record->type, sizeof(uint8_t));
    offset += sizeof(uint8_t);

    memcpy(buffer + offset, &record->length, sizeof(uint16_t));
    offset += sizeof(uint16_t);

    // Only serialize non-NULL DSRs
    for (int i = 0; i < ARGUSMAXDSRTYPE; i++) {
        if (record->dsrs[i] != NULL) {
            memcpy(buffer + offset, record->dsrs[i], record->dsrs[i]->length);
            offset += record->dsrs[i]->length;
        }
    }

    return offset;
}
```

These sorting and organization mechanisms form the backbone of Argus's high-performance data processing capabilities, enabling efficient management of millions of network flows with minimal computational overhead.