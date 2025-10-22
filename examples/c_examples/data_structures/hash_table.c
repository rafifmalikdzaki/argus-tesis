/*
 * Hash Table Implementation for Network Flow Tracking
 *
 * This example demonstrates a custom hash table implementation optimized for
 * network flow tracking in high-performance monitoring systems. It shows:
 * - Custom hash function for network flow keys
 * - Separate chaining collision resolution
 * - Dynamic resizing and performance optimization
 * - Thread-safe operations
 * - Memory management best practices
 *
 * This implementation is similar to what's used in Argus for flow identification.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
#include <arpa/inet.h>
#include <netinet/in.h>

/* Hash table configuration */
#define INITIAL_TABLE_SIZE 1024
#define MAX_LOAD_FACTOR 0.75
#define RESIZE_FACTOR 2.0

/* Network flow key structure (24 bytes) */
typedef struct {
    uint32_t src_ip;      /* Source IP address */
    uint32_t dst_ip;      /* Destination IP address */
    uint16_t src_port;    /* Source port */
    uint16_t dst_port;    /* Destination port */
    uint8_t protocol;     /* IP protocol */
    uint8_t padding;      /* Alignment padding */
    uint32_t vlan_id;     /* VLAN ID (optional) */
    uint64_t extra;       /* Additional fields for future use */
} flow_key_t;

/* Flow data structure */
typedef struct flow_data {
    flow_key_t key;              /* Flow identification key */
    uint64_t packet_count;       /* Total packets */
    uint64_t byte_count;         /* Total bytes */
    time_t first_seen;           /* First packet timestamp */
    time_t last_seen;            /* Last packet timestamp */
    uint8_t tcp_flags;           /* TCP flags seen */
    struct flow_data *next;      /* Next entry in chain */
} flow_data_t;

/* Hash table bucket structure */
typedef struct {
    flow_data_t *head;           /* Head of linked list */
    pthread_mutex_t lock;        /* Bucket-level lock */
    uint32_t count;              /* Number of entries in bucket */
} hash_bucket_t;

/* Main hash table structure */
typedef struct {
    hash_bucket_t *buckets;      /* Bucket array */
    uint32_t size;               /* Number of buckets */
    uint32_t count;              /* Total entries */
    uint32_t collisions;         /* Collision count */
    uint32_t resizes;            /* Resize operations */
    pthread_rwlock_t lock;       /* Table-level lock */
} hash_table_t;

/* CRC32 lookup table for hash function */
static uint32_t crc32_table[256];
static int crc32_initialized = 0;

/* Initialize CRC32 table */
void init_crc32_table() {
    uint32_t polynomial = 0xEDB88320;
    uint32_t remainder;

    for (int i = 0; i < 256; i++) {
        remainder = i;
        for (int j = 8; j > 0; j--) {
            if (remainder & 1) {
                remainder = (remainder >> 1) ^ polynomial;
            } else {
                remainder >>= 1;
            }
        }
        crc32_table[i] = remainder;
    }
    crc32_initialized = 1;
}

/* CRC32 hash function for flow keys */
uint32_t hash_flow_key(const flow_key_t *key) {
    if (!crc32_initialized) {
        init_crc32_table();
    }

    uint32_t hash = 0xFFFFFFFF;
    const uint8_t *data = (const uint8_t *)key;

    for (int i = 0; i < sizeof(flow_key_t); i++) {
        hash = crc32_table[(hash ^ data[i]) & 0xFF] ^ (hash >> 8);
    }

    return hash ^ 0xFFFFFFFF;
}

/* Convert IP address to string */
char* ip_to_string(uint32_t ip) {
    static char ip_str[16];
    struct in_addr addr;
    addr.s_addr = htonl(ip);
    inet_ntop(AF_INET, &addr, ip_str, sizeof(ip_str));
    return ip_str;
}

/* Print flow key */
void print_flow_key(const flow_key_t *key) {
    printf("%s:%u -> %s:%u (proto=%u, vlan=%u)",
           ip_to_string(key->src_ip), ntohs(key->src_port),
           ip_to_string(key->dst_ip), ntohs(key->dst_port),
           key->protocol, key->vlan_id);
}

/* Initialize hash table */
hash_table_t* hash_table_create(uint32_t initial_size) {
    hash_table_t *table = malloc(sizeof(hash_table_t));
    if (!table) {
        return NULL;
    }

    table->size = initial_size;
    table->count = 0;
    table->collisions = 0;
    table->resizes = 0;

    table->buckets = calloc(initial_size, sizeof(hash_bucket_t));
    if (!table->buckets) {
        free(table);
        return NULL;
    }

    /* Initialize bucket locks */
    for (uint32_t i = 0; i < initial_size; i++) {
        pthread_mutex_init(&table->buckets[i].lock, NULL);
        table->buckets[i].count = 0;
        table->buckets[i].head = NULL;
    }

    /* Initialize table lock */
    pthread_rwlock_init(&table->lock, NULL);

    return table;
}

/* Destroy hash table */
void hash_table_destroy(hash_table_t *table) {
    if (!table) {
        return;
    }

    /* Free all flow data */
    for (uint32_t i = 0; i < table->size; i++) {
        pthread_mutex_lock(&table->buckets[i].lock);
        flow_data_t *current = table->buckets[i].head;
        while (current) {
            flow_data_t *next = current->next;
            free(current);
            current = next;
        }
        pthread_mutex_unlock(&table->buckets[i].lock);
        pthread_mutex_destroy(&table->buckets[i].lock);
    }

    free(table->buckets);
    pthread_rwlock_destroy(&table->lock);
    free(table);
}

/* Compare flow keys */
int compare_flow_keys(const flow_key_t *key1, const flow_key_t *key2) {
    return memcmp(key1, key2, sizeof(flow_key_t));
}

/* Insert or update flow data */
flow_data_t* hash_table_upsert(hash_table_t *table, const flow_key_t *key) {
    if (!table || !key) {
        return NULL;
    }

    uint32_t hash = hash_flow_key(key);
    uint32_t index = hash % table->size;
    time_t current_time = time(NULL);

    /* Lock the bucket */
    pthread_mutex_lock(&table->buckets[index].lock);

    /* Search for existing flow */
    flow_data_t *current = table->buckets[index].head;
    while (current) {
        if (compare_flow_keys(&current->key, key) == 0) {
            /* Update existing flow */
            current->packet_count++;
            current->last_seen = current_time;
            pthread_mutex_unlock(&table->buckets[index].lock);
            return current;
        }
        current = current->next;
    }

    /* Create new flow entry */
    flow_data_t *new_flow = malloc(sizeof(flow_data_t));
    if (!new_flow) {
        pthread_mutex_unlock(&table->buckets[index].lock);
        return NULL;
    }

    /* Initialize flow data */
    memcpy(&new_flow->key, key, sizeof(flow_key_t));
    new_flow->packet_count = 1;
    new_flow->byte_count = 0;
    new_flow->first_seen = current_time;
    new_flow->last_seen = current_time;
    new_flow->tcp_flags = 0;

    /* Insert at head of list */
    new_flow->next = table->buckets[index].head;
    table->buckets[index].head = new_flow;
    table->buckets[index].count++;

    /* Update table statistics */
    pthread_rwlock_wrlock(&table->lock);
    table->count++;
    if (table->buckets[index].count > 1) {
        table->collisions++;
    }
    pthread_rwlock_unlock(&table->lock);

    pthread_mutex_unlock(&table->buckets[index].lock);

    /* Check if table needs resizing */
    float load_factor = (float)table->count / table->size;
    if (load_factor > MAX_LOAD_FACTOR) {
        hash_table_resize(table);
    }

    return new_flow;
}

/* Find flow data */
flow_data_t* hash_table_find(hash_table_t *table, const flow_key_t *key) {
    if (!table || !key) {
        return NULL;
    }

    uint32_t hash = hash_flow_key(key);
    uint32_t index = hash % table->size;

    pthread_mutex_lock(&table->buckets[index].lock);

    flow_data_t *current = table->buckets[index].head;
    while (current) {
        if (compare_flow_keys(&current->key, key) == 0) {
            pthread_mutex_unlock(&table->buckets[index].lock);
            return current;
        }
        current = current->next;
    }

    pthread_mutex_unlock(&table->buckets[index].lock);
    return NULL;
}

/* Resize hash table */
int hash_table_resize(hash_table_t *table) {
    if (!table) {
        return -1;
    }

    pthread_rwlock_wrlock(&table->lock);

    uint32_t new_size = (uint32_t)(table->size * RESIZE_FACTOR);
    hash_bucket_t *new_buckets = calloc(new_size, sizeof(hash_bucket_t));
    if (!new_buckets) {
        pthread_rwlock_unlock(&table->lock);
        return -1;
    }

    /* Initialize new bucket locks */
    for (uint32_t i = 0; i < new_size; i++) {
        pthread_mutex_init(&new_buckets[i].lock, NULL);
        new_buckets[i].count = 0;
        new_buckets[i].head = NULL;
    }

    /* Rehash all entries */
    uint32_t moved_flows = 0;
    for (uint32_t i = 0; i < table->size; i++) {
        pthread_mutex_lock(&table->buckets[i].lock);
        flow_data_t *current = table->buckets[i].head;
        while (current) {
            flow_data_t *next = current->next;

            /* Calculate new bucket index */
            uint32_t new_hash = hash_flow_key(&current->key);
            uint32_t new_index = new_hash % new_size;

            /* Insert into new table */
            pthread_mutex_lock(&new_buckets[new_index].lock);
            current->next = new_buckets[new_index].head;
            new_buckets[new_index].head = current;
            new_buckets[new_index].count++;
            pthread_mutex_unlock(&new_buckets[new_index].lock);

            moved_flows++;
            current = next;
        }
        pthread_mutex_unlock(&table->buckets[i].lock);
    }

    /* Destroy old buckets */
    for (uint32_t i = 0; i < table->size; i++) {
        pthread_mutex_destroy(&table->buckets[i].lock);
    }
    free(table->buckets);

    /* Update table structure */
    table->buckets = new_buckets;
    table->size = new_size;
    table->resizes++;

    pthread_rwlock_unlock(&table->lock);

    printf("Hash table resized from %u to %u buckets (moved %u flows)\n",
           table->size / (uint32_t)RESIZE_FACTOR, new_size, moved_flows);

    return 0;
}

/* Print hash table statistics */
void hash_table_print_stats(hash_table_t *table) {
    if (!table) {
        return;
    }

    pthread_rwlock_rdlock(&table->lock);

    printf("\n=== Hash Table Statistics ===\n");
    printf("Table Size: %u buckets\n", table->size);
    printf("Total Flows: %u\n", table->count);
    printf("Collisions: %u\n", table->collisions);
    printf("Resizes: %u\n", table->resizes);
    printf("Load Factor: %.3f\n", (float)table->count / table->size);

    /* Calculate bucket distribution */
    uint32_t empty_buckets = 0;
    uint32_t max_chain_length = 0;
    uint32_t total_chain_length = 0;

    for (uint32_t i = 0; i < table->size; i++) {
        pthread_mutex_lock(&table->buckets[i].lock);
        uint32_t chain_length = table->buckets[i].count;
        if (chain_length == 0) {
            empty_buckets++;
        } else {
            total_chain_length += chain_length;
            if (chain_length > max_chain_length) {
                max_chain_length = chain_length;
            }
        }
        pthread_mutex_unlock(&table->buckets[i].lock);
    }

    printf("Empty Buckets: %u (%.1f%%)\n", empty_buckets,
           100.0 * empty_buckets / table->size);
    printf("Average Chain Length: %.3f\n", table->count > 0 ?
           (float)total_chain_length / (table->size - empty_buckets) : 0.0);
    printf("Maximum Chain Length: %u\n", max_chain_length);
    printf("===============================\n\n");

    pthread_rwlock_unlock(&table->lock);
}

/* Print all flows */
void hash_table_print_flows(hash_table_t *table, int max_flows) {
    if (!table) {
        return;
    }

    printf("=== Network Flows ===\n");
    int printed = 0;

    for (uint32_t i = 0; i < table->size && printed < max_flows; i++) {
        pthread_mutex_lock(&table->buckets[i].lock);
        flow_data_t *current = table->buckets[i].head;
        while (current && printed < max_flows) {
            printf("Flow %d: ", printed + 1);
            print_flow_key(&current->key);
            printf("\n  Packets: %lu, Bytes: %lu\n", current->packet_count, current->byte_count);
            printf("  First: %s", ctime(&current->first_seen));
            printf("  Last:  %s", ctime(&current->last_seen));
            printf("\n");
            printed++;
            current = current->next;
        }
        pthread_mutex_unlock(&table->buckets[i].lock);
    }

    if (printed == max_flows) {
        printf("... (showing first %d flows) ...\n", max_flows);
    }
    printf("==================\n\n");
}

/* Create random flow key for testing */
flow_key_t create_random_flow_key() {
    flow_key_t key;

    key.src_ip = rand();
    key.dst_ip = rand();
    key.src_port = rand() % 65536;
    key.dst_port = rand() % 65536;
    key.protocol = (rand() % 3) + 1;  /* TCP, UDP, ICMP */
    key.padding = 0;
    key.vlan_id = rand() % 4096;
    key.extra = 0;

    return key;
}

/* Performance test */
void performance_test(hash_table_t *table, int num_operations) {
    printf("=== Performance Test ===\n");
    printf("Performing %d operations...\n", num_operations);

    clock_t start = clock();
    int lookups = 0;

    for (int i = 0; i < num_operations; i++) {
        /* Create flow key */
        flow_key_t key = create_random_flow_key();

        /* Insert flow */
        flow_data_t *flow = hash_table_upsert(table, &key);
        if (flow) {
            flow->byte_count += rand() % 1500;  /* Random packet size */
            flow->tcp_flags |= rand() % 256;    /* Random TCP flags */
        }

        /* Randomly perform lookups */
        if (i % 3 == 0) {
            flow_key_t lookup_key = create_random_flow_key();
            hash_table_find(table, &lookup_key);
            lookups++;
        }
    }

    clock_t end = clock();
    double elapsed = ((double)(end - start)) / CLOCKS_PER_SEC;

    printf("Completed in %.3f seconds\n", elapsed);
    printf("Operations per second: %.0f\n", num_operations / elapsed);
    printf("Insert operations: %d\n", num_operations);
    printf("Lookup operations: %d\n", lookups);
    printf("====================\n\n");
}

/* Main function with comprehensive testing */
int main() {
    printf("=== Hash Table for Network Flow Tracking ===\n\n");

    /* Seed random number generator */
    srand(time(NULL));

    /* Create hash table */
    hash_table_t *table = hash_table_create(INITIAL_TABLE_SIZE);
    if (!table) {
        fprintf(stderr, "Failed to create hash table\n");
        return 1;
    }

    printf("Created hash table with %u buckets\n\n", INITIAL_TABLE_SIZE);

    /* Test 1: Basic operations */
    printf("=== Test 1: Basic Operations ===\n");
    flow_key_t key1 = {0x01010101, 0x02020202, 80, 8080, IPPROTO_TCP, 0, 0, 0};
    flow_key_t key2 = {0x01010101, 0x02020202, 80, 8080, IPPROTO_TCP, 0, 0, 0};  /* Same as key1 */
    flow_key_t key3 = {0x01010101, 0x03030303, 80, 8080, IPPROTO_TCP, 0, 0, 0};

    /* Insert flows */
    flow_data_t *flow1 = hash_table_upsert(table, &key1);
    flow_data_t *flow2 = hash_table_upsert(table, &key2);  /* Should update key1 */
    flow_data_t *flow3 = hash_table_upsert(table, &key3);

    printf("Inserted 3 flows (2 unique keys)\n");
    printf("Flow1 packets: %lu\n", flow1->packet_count);
    printf("Flow2 packets: %lu (should be same as flow1)\n", flow2->packet_count);
    printf("Flow3 packets: %lu\n", flow3->packet_count);

    hash_table_print_stats(table);
    hash_table_print_flows(table, 10);

    /* Test 2: Performance test */
    printf("=== Test 2: Performance Test ===\n");
    performance_test(table, 10000);

    /* Test 3: Print final statistics */
    printf("=== Test 3: Final Statistics ===\n");
    hash_table_print_stats(table);
    hash_table_print_flows(table, 20);

    /* Clean up */
    hash_table_destroy(table);
    printf("Hash table destroyed successfully\n");

    return 0;
}