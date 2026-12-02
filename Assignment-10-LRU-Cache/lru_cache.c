#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 1009
#define COMMAND_SIZE 20
#define NAME_SIZE 100
#define MAX_CAPACITY 1000

struct Node
{
    int key;
    char name[NAME_SIZE];
    struct Node *next;
    struct Node *prev;
};

struct MapEntry
{
    int key;
    struct Node *node;
    struct MapEntry *next;
};

struct LRUCache
{
    struct Node *tail;
    struct Node *head;

    int capacity;
    int size;

    struct MapEntry *hashTable[TABLE_SIZE];
};

struct LRUCache cache = {0};

int hashFunction(int key)
{
    return ((key % TABLE_SIZE) + TABLE_SIZE) % TABLE_SIZE;
}

void freeCache()
{
    for(int i = 0; i < TABLE_SIZE; i++)
    {
        struct MapEntry *curr = cache.hashTable[i];

        while(curr != NULL)
        {
            struct MapEntry *temp = curr;
            curr = curr->next;
            free(temp);
        }

        cache.hashTable[i] = NULL;
    }

    struct Node *curr = cache.head;

    while(curr != NULL)
    {
        struct Node *temp = curr;
        curr = curr->next;
        free(temp);
    }

    cache.head = NULL;
    cache.tail = NULL;
    cache.size = 0;
    cache.capacity = 0;
}

void createCache(int cap)
{
    freeCache();

    cache.capacity = cap;
    cache.size = 0;
}

void removeLRU()
{
    if(cache.tail == NULL)
    {
        return;
    }

    struct Node *temp = cache.tail;
    int key = temp->key;
    int index = hashFunction(key);

    struct MapEntry *curr = cache.hashTable[index];
    struct MapEntry *prev = NULL;

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            if(prev == NULL)
            {
                cache.hashTable[index] = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }

            free(curr);
            break;
        }

        prev = curr;
        curr = curr->next;
    }

    cache.tail = cache.tail->prev;

    if(cache.tail != NULL)
    {
        cache.tail->next = NULL;
    }
    else
    {
        cache.head = NULL;
    }

    free(temp);
    cache.size--;
}

void put(int key, char name[])
{
    if(cache.capacity <= 0)
    {
        printf("Create cache first!\n");
        return;
    }

    int index = hashFunction(key);

    struct MapEntry *curr = cache.hashTable[index];

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            struct Node *node = curr->node;

            strcpy(node->name, name);

            if(node != cache.head)
            {
                if(node->prev != NULL)
                {
                    node->prev->next = node->next;
                }

                if(node->next != NULL)
                {
                    node->next->prev = node->prev;
                }

                if(node == cache.tail)
                {
                    cache.tail = node->prev;
                }

                node->prev = NULL;
                node->next = cache.head;
                cache.head->prev = node;
                cache.head = node;
            }

            return;
        }

        curr = curr->next;
    }

    struct Node *newNode = malloc(sizeof(struct Node));

    if(newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    struct MapEntry *newEntry = malloc(sizeof(struct MapEntry));

    if(newEntry == NULL)
    {
        printf("Memory allocation failed!\n");
        free(newNode);
        return;
    }

    newNode->key = key;
    strcpy(newNode->name, name);
    newNode->next = NULL;
    newNode->prev = NULL;

    newEntry->key = key;
    newEntry->node = newNode;

    if(cache.size >= cache.capacity)
    {
        removeLRU();
    }

    if(cache.head == NULL && cache.tail == NULL)
    {
        cache.head = cache.tail = newNode;
    }
    else
    {
        struct Node *temp = cache.head;

        cache.head = newNode;
        newNode->next = temp;
        temp->prev = newNode;
    }

    newEntry->next = cache.hashTable[index];
    cache.hashTable[index] = newEntry;

    cache.size++;
}

char *get(int key)
{
    int index = hashFunction(key);

    struct MapEntry *curr = cache.hashTable[index];

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            struct Node *node = curr->node;

            if(node != cache.head)
            {
                if(node->prev != NULL)
                {
                    node->prev->next = node->next;
                }

                if(node->next != NULL)
                {
                    node->next->prev = node->prev;
                }

                if(node == cache.tail)
                {
                    cache.tail = node->prev;
                }

                node->prev = NULL;
                node->next = cache.head;
                cache.head->prev = node;
                cache.head = node;
            }

            return node->name;
        }

        curr = curr->next;
    }

    return NULL;
}

int main()
{
    char command[COMMAND_SIZE];
    char name[NAME_SIZE];

    int key;
    int cap;

    while(scanf("%19s", command) == 1)
    {
        if(strcmp(command, "createCache") == 0)
        {
            if(scanf("%d", &cap) != 1)
            {
                printf("Invalid capacity input!\n");
                break;
            }

            while(cap < 1 || cap > MAX_CAPACITY)
            {
                printf("Capacity should be between 1 to %d. Enter again: ", MAX_CAPACITY);

                if(scanf("%d", &cap) != 1)
                {
                    printf("Invalid capacity input!\n");
                    break;
                }
            }

            if(cap < 1 || cap > MAX_CAPACITY)
            {
                break;
            }

            createCache(cap);
        }

        else if(strcmp(command, "put") == 0)
        {
            if(scanf("%d %99s", &key, name) != 2)
            {
                printf("Invalid put arguments!\n");
                break;
            }

            put(key, name);
        }

        else if(strcmp(command, "get") == 0)
        {
            if(scanf("%d", &key) != 1)
            {
                printf("Invalid get argument!\n");
                break;
            }

            char *result = get(key);

            if(result == NULL)
            {
                printf("NULL\n");
            }
            else
            {
                printf("%s\n", result);
            }
        }

        else if(strcmp(command, "exit") == 0)
        {
            break;
        }
    }

    freeCache();

    return 0;
}