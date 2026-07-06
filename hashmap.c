#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <memory.h>
#include <string.h>

#include "./hashmap.h"

//TODO : Refactor and remove as many else statments as possible

/**
 * @brief A hash function that gets a hash value from 
 * key and that is clamped between 0 and max size. Hash 
 * function was found here but has a clamp added on return.
 * http://www.cse.yorku.ca/~oz/hash.html 
 * 
 *  @param[in] str The string to hash to a number
 *  @param[in] max_size The max number the hash function 
 *  will return
 *
 *  @return A uint32_t number of the string clamped between
 *  0 and max_size
 */
static uint32_t hash(unsigned char *str, size_t max_size) {
        uint32_t hash = 5381;
        int c;

        while ((c = *str++)) {
                hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
        }

        return (hash % max_size); //clamp hash value between 0 and the hash-map size
}

/**
 *  @brief Resizes the hashmap entries array when the initial size 
 *  is to small because of new items
 *
 *  @param[in] map The hashmap which entries array needs resizing
 *  @parma[in] new_size The new size of the array
 *
 */
static void resize_entries(Hashmap* map, size_t new_size) {
        Bucket** new_entries = calloc(new_size,sizeof(Bucket*));
        
        size_t new_count = 0;

        for(size_t i = 0; i < map->size; i++) {
                Bucket* entry = map->entries[i];
                
                if(entry == NULL) {
                        continue;
                }

                uint32_t index = hash((unsigned char*)entry->key, new_size);
                
                Bucket* new_entry = entry;
                Bucket* temp = entry->next;

                new_entry->next = NULL;
                new_entry->prev = NULL;

                if(new_entries[index] == NULL) {
                        new_entries[index] = new_entry;
                        new_count++;
                } else {
                        new_entries[index]->prev = new_entry;
                        new_entry->next = new_entries[index];
                        new_entries[index] = new_entry;
                }


                while(temp != NULL) {
                        uint32_t index = hash((unsigned char*)temp->key, new_size);
                        Bucket* new_temp_entry = temp;
                        Bucket* next = temp->next;
                        new_temp_entry->next = NULL;
                        new_temp_entry->prev = NULL;

                        if(new_entries[index] == NULL) {
                                new_entries[index] = new_temp_entry;
                                new_count++;
                        } else {
                                new_entries[index]->prev = new_temp_entry;
                                new_temp_entry->next = new_entries[index];
                                new_entries[index] = new_temp_entry;
                        }

                        temp = next;
                }
        }

        free(map->entries);
        map->entries = new_entries;
        map->size = new_size;
        map->count = new_count;
}



Hashmap* create_hash_map(void){
        Hashmap* map = malloc(sizeof(Hashmap));
        if(map == NULL) {
                return NULL;
        }

        map->entries = calloc(INIT_CAPACITY,sizeof(Bucket*));
        if(map->entries == NULL){
                free(map);
                return NULL;
        }

        map->size = INIT_CAPACITY;
        map->count = 0;

        return map;
} 


void hash_map_add(Hashmap* map, char* key, void* data){
        if(map == NULL || map->entries == NULL) {
                return;
        }

        // Resize entries if the size will grow above max capacity load of the current size
        // This wont happen when the item is added it will run after when a new item will 
        // be added
        if(map->count >= (map->size * MAX_CAPACITY_LOAD)) {
                resize_entries(map, map->size*NEW_CAPACITY_MULTIPLIER);
        }

        uint32_t index = hash((unsigned char*)key, map->size);

        Bucket* new_entry = malloc(sizeof(Bucket));
        if(new_entry == NULL) {
                return;
        }

        new_entry->key = key;
        new_entry->data = data;
        new_entry->next = NULL;
        new_entry->prev = NULL;


        // If entry has already been filled, then just add it to the linked list
        // else I just add it to the array and increase count by one
        if(map->entries[index] != NULL) {
                map->entries[index]->prev = new_entry;
                new_entry->next = map->entries[index];
        } else {
                map->count++;
        }
        
        map->entries[index] = new_entry;
}

void* hash_map_get(Hashmap *map, char *key) {
        if(map == NULL || map->entries == NULL || key == NULL || map->count == 0) {
                return NULL;
        }

        uint32_t index = hash((unsigned char*)key, map->size);
        
        Bucket* head = map->entries[index];

        if(head == NULL){
                return NULL;
        }
        
        if(strcmp(head->key, key) == 0) {
                return head->data;
        }

        
        Bucket* currentEntry = map->entries[index]->next;
        while(currentEntry != NULL) {
                if(strcmp(currentEntry->key, key) == 0) {
                        return currentEntry->data;
                }

                currentEntry = currentEntry->next;
        }                

        //if no entry is found at all
        return NULL;
}

void hash_map_update(Hashmap* map, char* key, void* data){
        if(map == NULL || map->entries == NULL) {
                return;
        }
        
        uint32_t index = hash((unsigned char*)key, map->size);
        Bucket* head = map->entries[index];

        if(strcmp(head->key, key) == 0) {
                head->data = data; 
                return;
        }

        Bucket* currentEntry = head->next;
        while(currentEntry != NULL) {
                if(strcmp(currentEntry->key, key) == 0) {
                        currentEntry->data = data; 
                        break;
                }

                currentEntry = currentEntry->next;
        }
}

void hash_map_remove(Hashmap* map, char* key) {
        if(map == NULL || map->entries == NULL) {
                return;
        }
        
        uint32_t index = hash((unsigned char*)key, map->size);
        Bucket* currentEntry = map->entries[index];

        while(currentEntry != NULL) {
                if(strcmp(currentEntry->key, key) == 0) {
                        if(currentEntry->prev) {
                                currentEntry->prev->next = currentEntry->next;
                        }

                        if(currentEntry->next) {
                                currentEntry->next->prev = currentEntry->prev;
                        }

                        if (currentEntry == map->entries[index]) {
                                map->entries[index] = currentEntry->next;

                                //if there are no entries left on that index it should decrease the size of the map
                                if(map->entries[index] == NULL) {
                                        map->count--;

                                        //if the size of the bucket is smaller but still bigger than initial capacity, it should be sized down
                                        if(map->count < ((map->size*MAX_CAPACITY_LOAD) / NEW_CAPACITY_MULTIPLIER) 
                                                        && ((map->size*MAX_CAPACITY_LOAD) / NEW_CAPACITY_MULTIPLIER) >= INIT_CAPACITY) { 
                                                resize_entries(map, ((map->size*MAX_CAPACITY_LOAD) / NEW_CAPACITY_MULTIPLIER));     
                                        }
                                }
                        }

                        free(currentEntry);
                        currentEntry = NULL;
                        return;
                }

                currentEntry = currentEntry->next;
        }                

}


void hash_map_clear(Hashmap* map){
        if(map == NULL || map->entries == NULL) {
                return;
        }

        for(size_t i = 0; i < map->size; i++) {
                Bucket* entry = map->entries[i];

                while(entry != NULL) {
                        Bucket* to_remove = entry;
                        entry = entry->next;

                        free(to_remove);
                        to_remove = NULL;
                }
        }

        free(map->entries);
        map->entries = NULL;
        map->count = 0;
}

void hash_map_free(Hashmap* map){
        if(map == NULL) {
                return;
        }

        hash_map_clear(map);

        free(map);
        map = NULL;
}
