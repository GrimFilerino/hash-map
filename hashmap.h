#include <stdint.h>
#include <stdlib.h>

#define INIT_CAPACITY 20
#define MAX_CAPACITY_LOAD 0.75
#define NEW_CAPACITY_MULTIPLIER 2

typedef struct bucket {
        char* key;
        void* data;

        struct bucket* next;
        struct bucket* prev;
} Bucket;

typedef struct hashmap {
        size_t size;
        size_t count;
        
        struct bucket** entries;
} Hashmap;

Hashmap* create_hash_map(void);

void* hash_map_get(Hashmap* map, char* key);

void hash_map_add(Hashmap* map, char* key, void* data);

void hash_map_remove(Hashmap* map, char* key);

void hash_map_update(Hashmap* map, char* key, void* data);

void hash_map_free(Hashmap* map);

void hash_map_clear(Hashmap* map);

