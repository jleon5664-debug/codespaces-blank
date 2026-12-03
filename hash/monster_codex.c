/* COP 3502C PA6
This program is written by: Jeronimo Leon */

#include <stdio.h>   
#include <stdlib.h>  
#include <string.h> 

#define INITIAL_CAPACITY 5 
#define LOAD_FACTOR_THRESHOLD 0.75  
#define MAX_TEXT_LEN 31  
#define GROWTH_FACTOR 2  

typedef struct Monster {
    char *name; 
    char element[MAX_TEXT_LEN]; 
    int power;
} Monster;

typedef struct HashNode {
    Monster *monster;  
    struct HashNode *next;
} HashNode;

typedef struct HashTable {
    int capacity;  
    int size;   
    HashNode **buckets;   
} HashTable; 

 
static HashNode **allocateBucketArray(int capacity) {
    // Pointer to the heap array of bucket heads 
    HashNode **buckets;   
    int i; 

    // Allocate slots with 8-byte pointers 
    buckets = (HashNode **)malloc(sizeof(HashNode *) * capacity); 
        
        // Pass through every slot from 0 to capacity - 1 
        for (i = 0; i < capacity; i++) {
        // mark each bucket chain as empty 
        buckets[i] = NULL;                                  
    }
    return buckets;
}

// Allocate and initialize 3 heap blocks for one monster name, Monster, HashNode

static HashNode *createNode(const char *name, const char *element, int power) {
    Monster *monster;  // Heap pointer for the Monster struct
    HashNode *node; // Heap pointer for the wrapper node

    // allocate 48-byte Monster struct
    monster = (Monster *)malloc(sizeof(Monster));  

    // byte length plus '\0'
    monster->name = (char *)malloc(strlen(name) + 1);   

    // Copy characters from caller temporary stack buffer
    strcpy(monster->name, name);             
    
    // Copy the elements into array
    strcpy(monster->element, element);                     
    // Store integer power score directly
    monster->power = power;                                 

    // Allocate 16 bytes for HashNode 
    node = (HashNode *)malloc(sizeof(HashNode));  
    // Pass address of Monster to HashNode
    node->monster = monster;                                
     // Unlinked by default until caller attaches it to a chain
    node->next = NULL;                                     

    return node;
}


 // Free the single HashNode and its blocks, inside to outermost block
static void destroyNode(HashNode *node) {
    // Frees innermost block
    free(node->monster->name);           
    // Free middle block 
    free(node->monster);                                    
    // Free outermost block
    free(node);                                             
}

// Compute alpha = n / m as a double
static double computeLoadFactor(const HashTable *ht) {
    // Cast ht->size to double before division prevents truncation
    return (double)ht->size / ht->capacity;   
}


unsigned long hashFunction(char *name, int capacity) {
    // starts in state 0 before reading chars 
    unsigned long hash = 0;
    // Scan until null terminator           
    for (int i = 0; name[i] != '\0'; i++) {                
        hash = (hash * 31 + (unsigned char) name[i]) % capacity; 
    }
    return hash;  
}

 // Builds empty HashTable starting at INITIAL_CAPACITY
static HashTable *createTable(void) {
    // Local pointer to the table header on the heap
    HashTable *ht;                                          

    // Allocate 16-byte HashTable header
    ht = (HashTable *)malloc(sizeof(HashTable));
    // Set initial bucket count to 5
    ht->capacity = INITIAL_CAPACITY;
    // Set initial active monster count n = 0
    ht->size = 0; 
    // Allocate and NULL initialize the 5 bucket heads
    ht->buckets = allocateBucketArray(INITIAL_CAPACITY);    

    // Return empty hash table
    return ht;                                              
}


static HashNode *findNode(HashTable *ht, char *name) {
    // Computed slot index for this name
    unsigned long bucketIndex;                             
    // Traversal walking the buckets chain
    HashNode *curr;                                         

    // hash name against current capacity m
    bucketIndex = hashFunction(name, ht->capacity);         


    // load head pointer of that single chain
    curr = ht->buckets[bucketIndex];     

    while (curr != NULL) {  // Condition to walk nodes until chain ends
        if (strcmp(curr->monster->name, name) == 0) {  
            // If found, return node pointer
            return curr;                                    
        }
        // Advance to next node
        curr = curr->next;                                  
    }
    // Chain tail reached
    return NULL;                                            
}


void rehashTable(HashTable *ht) {
    // Doubled bucket count, 2 * m
    int newCapacity;                                        
    // New allocated array of 2m heads 
    HashNode **newBuckets;                                  
     // Index over the old bucket array
    int i;       
    // Node currently being moved to newBuckets 
    HashNode *curr; 
    // Saved pointer to remainder of old chain 
    HashNode *nextNode;                                      
    unsigned long newIndex;                                 
     // Compute the doubled capacity
    newCapacity = ht->capacity * GROWTH_FACTOR;             
     // allocate 2m NULL-initialized slots
    newBuckets = allocateBucketArray(newCapacity);          

    // Pass through old buckets from 0 to m - 1 
    for (i = 0; i < ht->capacity; i++) {                
        // Start at the head of old bucket i 
        curr = ht->buckets[i];                              
        // Walk old chain from head to tail 
        while (curr != NULL) {                              
            // save old successor before relinking
            nextNode = curr->next;                           
            // Recompute the bucket using newCapacity 
            newIndex = hashFunction(curr->monster->name, newCapacity); 

            // Link moved node to new chain head
            curr->next = newBuckets[newIndex];              
            // make moved node the new head
            newBuckets[newIndex] = curr;                    

            // Resume walking the old chain
            curr = nextNode;                                
        }
    }

    // free the old pointer array
    free(ht->buckets);                                      
    // Install the new bucket array
    ht->buckets = newBuckets;                               
    // Commit new capacity after walk ends
    ht->capacity = newCapacity;                             

    printf("REHASHED TO %d\n", ht->capacity);              
}


static void insertMonster(HashTable *ht, char *name, char *element, int power) {
    // Result of duplicate search before any malloc
    HashNode *existing;                                    
    // Target bucket index when inserting a new monster
    unsigned long bucketIndex;                              
    // Newly allocated node
    HashNode *newNode;                                      

    // Search first to prevent leaks
    existing = findNode(ht, name);                         

    // monster already exists in codex
    if (existing != NULL) {                                 
        // Overwrite element in array
        strcpy(existing->monster->element, element);      
        // Overwrite integer power score
        existing->monster->power = power;                   

        printf("UPDATED\n");                                

        // Exit without allocation or rehash check
        return;                                             
    }

    // compute bucket for brand-new monster
    bucketIndex = hashFunction(name, ht->capacity);        
    // Allocate name, Monster, and HashNode
    newNode = createNode(name, element, power);             
     // Link new node to current bucket head
    newNode->next = ht->buckets[bucketIndex];              
    // make new node as bucket head
    ht->buckets[bucketIndex] = newNode;                     

    ht->size++;   

    printf("INSERTED\n"); 

    // Condition for > 0.75
    if (computeLoadFactor(ht) > LOAD_FACTOR_THRESHOLD) {    
        rehashTable(ht);     
}
}


static void removeMonster(HashTable *ht, char *name) {
    // Bucket slot where `name` must live if present
    unsigned long bucketIndex;                              
    // Node immediately before curr, or NULL at head
    HashNode *prev;                                        
       // Node currently being inspected
    HashNode *curr;                                      

    // Hash name to locate its single candidate chain
    bucketIndex = hashFunction(name, ht->capacity);         
    // Head has no predecessor node
    prev = NULL;                                            
    // traversal starts at the head of the chain
    curr = ht->buckets[bucketIndex];                       

     // Walk chain until match or end
    while (curr != NULL) {                                 
         // Found the target node to remove
        if (strcmp(curr->monster->name, name) == 0) {      
            // target is the chains head 
            if (prev == NULL) {                             

                ht->buckets[bucketIndex] = curr->next;      // Bypass head by updating the bucket array slot

            } else {                                        // Case B: target sits after at least one node

                prev->next = curr->next;                    // Bypass target by linking predecessor to successor
            }
            destroyNode(curr);                              // Free name, Monster, and HashNode inside-out 

            ht->size--;                                     // Maintain Invariant I2 (decrement live count)

            printf("DELETED\n");                            // Confirm deletion to stdout

            return;                                         // Done; uniqueness (I3) means no other copy exists
        }

        prev = curr;                                        // Advance trailing pointer to current node

        curr = curr->next;                                  // Advance active cursor to next node
    }

    printf("NOT FOUND\n");                                  // Chain exhausted with no matching name 
}


 // Purpose : Release every remaining heap block in strict inside-out order: nodes -> array -> table.

static void freeTable(HashTable *ht) {

    int i;                                                  // Bucket array index [0..m-1] 

    HashNode *curr;                                         // Node currently being freed 

    HashNode *nextNode;                                     // Saved successor pointer before destroyNode()


    for (i = 0; i < ht->capacity; i++) {                    // Visit every bucket slot

        curr = ht->buckets[i];                              // Start at chain head

        while (curr != NULL) {                              // Walk until chain is empty

            nextNode = curr->next;                          // Save next pointer BEFORE freeing curr

            destroyNode(curr);                              // Free name, Monster, and HashNode inside-out

            curr = nextNode;                                // Move to saved next node
        }
    }

    free(ht->buckets);                                      // Free the bucket pointer array after all chains

    free(ht);                                               // Free the HashTable header struct last
}

 // Purpose : Print one non-empty bucket chain in exact spec format on a single line
 // Coupling: Precondition is head != NULL (caller handles EMPTY / EMPTY CODEX cases)
 
static void printChain(const HashNode *head, int index) {

    const HashNode *curr;                                   // Read-only cursor walking the chain


    printf("Bucket %d: ", index);                           // Print bucket prefix once

    curr = head;                                            // Start at head of chain



    while (curr != NULL) {                                  // Visit each node from head to tail 

        printf("%s (%s, %d)",                               // Print monster fields in exact spec format 

               curr->monster->name,
               curr->monster->element,
               curr->monster->power);
        if (curr->next != NULL) {                           // Only print arrow BETWEEN two nodes

            printf(" -> ");                                 // Exact 4-char separator: space, hyphen, >, space 

        }
        curr = curr->next;                                  // Move to next node in chain

    }
    printf("\n");                                           // End bucket line with newline and no trailing space
}


 // Purpose : Look up `name` via findNode() and print FOUND <element> <power> or NOT FOUND.

static void printFindResult(HashTable *ht, char *name) {

    HashNode *found;                                        // Matching node returned by core search


    found = findNode(ht, name);                             // Delegate lookup to Layer 2 helper

    if (found != NULL) {                                    // Monster exists in table
        // Print element and power
        printf("FOUND %s %d\n",                             
               found->monster->element,
               found->monster->power);
     // Monster is absent
    } else {                                               
        printf("NOT FOUND\n");  
    }
}


 
static void printBucket(const HashTable *ht, int index) {
    // Guardrail reject negative or >= m indices first
    if (index < 0 || index >= ht->capacity) {   
        // exit before touching ht->buckets 
        printf("INVALID BUCKET\n");                         
        return;
    }
    // Guardrail valid slot currently holds no nodes
    if (ht->buckets[index] == NULL) {                    
        printf("EMPTY\n");  
        return;
    }
//  non-empty chain -> delegate to printer
    printChain(ht->buckets[index], index);                  
}

 // Print capacity, active size, and double load factor formatted to 2 decimal places.
 
static void printStats(const HashTable *ht) {
    printf("Capacity: %d, Size: %d, Load Factor: %.2f\n", 
           ht->capacity,
           ht->size,
           computeLoadFactor(ht));                          // Reuse Single Source of Truth load factor helper 
}


 // Print EMPTY CODEX if table has 0 monsters, else every non-empty bucket in index order
 
static void printCodex(const HashTable *ht) {
    int i;                                                  // Bucket index from 0 to capacity - 12

    if (ht->size == 0) {                                    // O(1) emptiness check via Invariant I2
        printf("EMPTY CODEX\n");                            // Exact output: NO trailing period (Blueprint §1.5) 
        return;
    }
    for (i = 0; i < ht->capacity; i++) {                    // Full scan of bucket array: O(m + n)
        if (ht->buckets[i] != NULL) {                       // Skip empty buckets per spec
            printChain(ht->buckets[i], i);                  // Reuse exact Op 4 chain printer 
        }
    }
}


int main(void) {
    int q;      // Total number of operations to process in loop
    int i;      // Loop counter ensuring we stop after exactly Q ops
    int op;     // Operation code for 1 to 6, read from each input line 
    int power;      // stack buffer for Op 1 power score
    int index;      // stack buffer for Op 4 bucket index
    char name[MAX_TEXT_LEN];    // stack buffer for monster name
    char element[MAX_TEXT_LEN];     // stack buffer for element

    // Local pointer for table
    HashTable *ht;   

    // Read operation count q
    if (scanf("%d", &q) != 1) {        
        // exit if stdin is empty
        return 0;
    }

     // Initialize with m = 5 and n = 0
    ht = createTable();                                    

    for (i = 0; i < q; i++) {                               // process exactly Q ops (ignore trailing lines)
        scanf("%d", &op);                                   // Read operation code for line i

        // Operation 1: registers or updates a monster
        if (op == 1) {                                      
            scanf("%s %s %d", name, element, &power);       // Read name, element, and integer power
            insertMonster(ht, name, element, power);        // Dispatch to insert/update handler

        } else if (op == 2) {                               // Operation 2: Remove a monster
            scanf("%s", name);                              // Read target monster name
            removeMonster(ht, name);                        // Dispatch to deletion handler 
            // Operation 3: Find a monster 
        } else if (op == 3) {
            // Read monster name
            scanf("%s", name); 
            // Dispatch to search + output handler
            printFindResult(ht, name);                      
            // Operation 4: Display a specific bucket
        } else if (op == 4) {    
            // Read bucket index
            scanf("%d", &index);                            
            printBucket(ht, index);                         // Dispatch to bounds-checked bucket printer 
            // Operation 5: Display codex statistics 
        } else if (op == 5) {                               
            printStats(ht); 
            // Operation 6: Display the entire codex
        } else if (op == 6) {                               
            printCodex(ht);
        }
    }

    // release all remaining heap blocks
    freeTable(ht);                    

    return 0; 
}
