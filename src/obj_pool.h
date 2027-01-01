#ifndef OBJ_POOL_H
#define OBJ_POOL_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct PoolNode {
    struct PoolNode *next;
} PoolNode;

typedef struct PoolBlock {
    struct PoolBlock *next;
} PoolBlock;

typedef struct {
    size_t obj_size;
    size_t block_capacity;
    PoolBlock *blocks;
    PoolNode *free_list;
} DynamicPool;

static size_t align_size(size_t size) {
    size_t align = sizeof(void *);
    if (size < sizeof(PoolNode))
        size = sizeof(PoolNode);
    return (size + align - 1) & ~(align - 1);
}

static int pool_expand(DynamicPool *pool) {
    size_t header_size = align_size(sizeof(PoolBlock));
    size_t total_bytes = header_size + (pool->obj_size * pool->block_capacity);

    PoolBlock *block = (PoolBlock *)malloc(total_bytes);
    if (!block)
        return 0;

    block->next = pool->blocks;
    pool->blocks = block;

    char *slot_ptr = (char *)block + header_size;
    for (size_t i = 0; i < pool->block_capacity; i++) {
        PoolNode *node = (PoolNode *)(slot_ptr + i * pool->obj_size);
        node->next = pool->free_list;
        pool->free_list = node;
    }
    return 1;
}

static void pool_init(DynamicPool *pool, size_t obj_size, size_t block_capacity) {
    pool->obj_size = align_size(obj_size);
    pool->block_capacity = block_capacity > 0 ? block_capacity : 64;
    pool->blocks = NULL;
    pool->free_list = NULL;
    pool_expand(pool);
}

static void *pool_acquire(DynamicPool *pool) {
    if (!pool->free_list) {
        if (!pool_expand(pool))
            return NULL;
    }
    PoolNode *node = pool->free_list;
    pool->free_list = node->next;
    return (void *)node;
}

static void pool_release(DynamicPool *pool, void *ptr) {
    if (!ptr)
        return;
    PoolNode *node = (PoolNode *)ptr;
    node->next = pool->free_list;
    pool->free_list = node;
}

static void pool_destroy(DynamicPool *pool) {
    PoolBlock *curr = pool->blocks;
    while (curr) {
        PoolBlock *next = curr->next;
        free(curr);
        curr = next;
    }
    pool->blocks = NULL;
    pool->free_list = NULL;
}

#endif /* OBJ_POOL_H */