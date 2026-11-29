#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 1009

// Structure of linked list node
struct Node
{
    int key;
    char data[100];
    struct Node *prev;
    struct Node *next;
};

// HashMap structure
struct Hash
{
    int key;
    struct Node *node;
};

struct Node *head = NULL;
struct Node *tail = NULL;
struct Hash map[SIZE];
int capacity, count = 0;

// Hash function
int hashFunction(int key)
{
    return key % SIZE;
}

// Find node using hashmap
struct Node* search(int key)
{
    int index = hashFunction(key);
    while(map[index].node != NULL)
    {
        if(map[index].key == key)
        {
            return map[index].node;
        }
        index = (index + 1) % SIZE;
    }
    return NULL;
}

// Insert node into hashmap
void insertHash(int key, struct Node *node)
{
    int index = hashFunction(key);
    while(map[index].node != NULL)
    {
        index = (index + 1) % SIZE;
    }
    map[index].key = key;
    map[index].node = node;
}

// Remove node from hashmap
void deleteHash(int key)
{
    int index = hashFunction(key);
    while(map[index].node != NULL)
    {
        if(map[index].key == key)
        {
            map[index].node = NULL;
            int next = (index + 1) % SIZE;
            while(map[next].node != NULL)
            {
                struct Node *temp = map[next].node;
                int k = map[next].key;
                map[next].node = NULL;
                insertHash(k, temp);
                next = (next + 1) % SIZE;
            }
            return;
        }
        index = (index + 1) % SIZE;
    }
}

// Remove node from linked list
void removeNode(struct Node *node)
{
    if(node->prev != NULL)
    {
        node->prev->next = node->next;
    }
    else
    {
        head = node->next;
    }
    if(node->next != NULL)
    {
        node->next->prev = node->prev;
    }
    else
    {
        tail = node->prev;
    }
}

// Add node at front (MRU)
void addFront(struct Node *node)
{
    node->prev = NULL;
    node->next = head;
    if(head != NULL)
    {
        head->prev = node;
    }
    else
    {
        tail = node;
    }
    head = node;
}

// Create cache
void createCache(int size)
{
    capacity = size;
    count = 0;
    head = NULL;
    tail = NULL;
    for(int i = 0; i < SIZE; i++)
    {
        map[i].node = NULL;
    }
}

// Get operation
void get(int key)
{
    struct Node *node = search(key);
    if(node == NULL)
    {
        printf("NULL\n");
        return;
    }
    removeNode(node);
    addFront(node);
    printf("%s\n", node->data);
}

// Put operation
void put(int key, char value[])
{
    struct Node *node = search(key);
    if(node != NULL)
    {
        strcpy(node->data, value);
        removeNode(node);
        addFront(node);
        return;
    }
    if(count == capacity)
    {
        node = tail;
        deleteHash(node->key);
        removeNode(node);
        free(node);
        count--;
    }
    node = (struct Node*)malloc(sizeof(struct Node));
    node->key = key;
    strcpy(node->data, value);
    addFront(node);
    insertHash(key, node);
    count++;
}

int main()
{
    char command[20];
    char value[100];
    int key, size;
    while(1)
    {
        scanf("%s", command);
        if(strcmp(command, "createCache") == 0)
        {
            scanf("%d", &size);
            createCache(size);
        }
        else if(strcmp(command, "put") == 0)
        {
            scanf("%d %s", &key, value);
            put(key, value);
        }
        else if(strcmp(command, "get") == 0)
        {
            scanf("%d", &key);
            get(key);
        }
        else if(strcmp(command, "exit") == 0)
        {
            break;
        }
    }
    return 0;
}