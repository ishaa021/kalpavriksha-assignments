#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 1009

struct Node
{
    int key;
    char name[100];
    struct Node *next;
    struct Node *prev;
};

struct MapEntry
{
    int key;
    struct Node *node;
    struct MapEntry *next;
};

struct Node *tail = NULL;
struct Node *head = NULL;

int capacity = 0;
int size = 0;

struct MapEntry *hashTable[TABLE_SIZE];

int hashFunction(int key)
{
    return key % TABLE_SIZE;
}

void createCache(int cap)
{
    capacity = cap;
    size = 0;
    head = NULL;
    tail = NULL;
    for(int i = 0; i < TABLE_SIZE; i++)
    {
        hashTable[i] = NULL;
    }
}

void removeLRU()
{
    if(tail == NULL)
    {
        return;
    }
    struct Node *temp = tail;
    int key = temp->key;
    int index = hashFunction(key);
    struct MapEntry *curr = hashTable[index];
    struct MapEntry *prev = NULL;

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            if(prev == NULL)
            {
                hashTable[index] = curr->next;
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

    tail = tail->prev;
    if(tail != NULL)
    {
        tail->next = NULL;
    }
    else
    {
        head = NULL;
    }
    free(temp);
    size--;
}

void put(int key, char name[])
{
    int index = hashFunction(key);

    struct MapEntry *curr = hashTable[index];

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            struct Node *node = curr->node;
            strcpy(node->name, name);

            if(node != head)
            {
                if(node->prev != NULL)
                {
                    node->prev->next = node->next;
                }
                if(node->next != NULL)
                {
                    node->next->prev = node->prev;
                }
                if(node == tail)
                {
                    tail = node->prev;
                }
                node->prev = NULL;
                node->next = head;
                head->prev = node;
                head = node;
            }
            return;
        }
        curr = curr->next;
    }

    if(size >= capacity)
    {
        removeLRU();
    }

    struct Node *newNode = malloc(sizeof(struct Node));

    if(newNode == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    newNode->key = key;
    strcpy(newNode->name, name);
    newNode->next = NULL;
    newNode->prev = NULL;

    if(head == NULL && tail == NULL)
    {
        head = tail = newNode;
    }
    else
    {
        struct Node *temp = head;
        head = newNode;
        newNode->next = temp;
        temp->prev = head;
    }

    struct MapEntry *newEntry = malloc(sizeof(struct MapEntry));

    if(newEntry == NULL)
    {
        printf("Memory allocation failed!\n");

        if(head == tail)
        {
            head = tail = NULL;
        }
        else
        {
            head = newNode->next;
            head->prev = NULL;
        }

        free(newNode);
        return;
    }

    newEntry->key = key;
    newEntry->node = newNode;

    newEntry->next = hashTable[index];
    hashTable[index] = newEntry;

    size++;
}

char *get(int key)
{
    int index = hashFunction(key);
    struct MapEntry *curr = hashTable[index];

    while(curr != NULL)
    {
        if(curr->key == key)
        {
            struct Node *node = curr->node;

            if(node != head)
            {
                if(node->prev != NULL)
                {
                    node->prev->next = node->next;
                }
                if(node->next != NULL)
                {
                    node->next->prev = node->prev;
                }
                if(node == tail)
                {
                    tail = node->prev;
                }
                node->prev = NULL;
                node->next = head;
                head->prev = node;
                head = node;
            }
            return node->name;
        }
        curr = curr->next;
    }
    return NULL;
}

int main()
{
    char command[20];
    char name[100];
    int key;
    int cap;

    while(scanf("%19s", command) == 1)
    {
        if(strcmp(command, "createCache") == 0)
        {
            scanf("%d", &cap);
            while(cap < 1 || cap > 1000)
            {
                printf("capcacity should be between 1 to 1000 . Enter again: ");
                scanf("%d", &cap);
            }
            createCache(cap);
        }
        else if(strcmp(command, "put") == 0)
        {
            scanf("%d %99s", &key, name);
            put(key, name);
        }
        else if(strcmp(command, "get") == 0)
        {
            scanf("%d", &key);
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
    return 0;
}