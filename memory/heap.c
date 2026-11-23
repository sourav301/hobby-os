#include "heap.h"
#include "pmm.h"

extern uint32_t _end;
static uint32_t heap_start = 0;
static uint32_t heap_end = 0;
extern void terminal_write(const char *data);

typedef struct
{
    uint32_t size;
    uint8_t used;
} block_header;

void heap_init()
{
    heap_end = pmm_reserved_end();
    if (heap_end == 0)
    {
        heap_end = (uint32_t)&_end;
    }
    if (heap_end % 4 != 0)
    {
        heap_end += 4 - (heap_end % 4);
    }
    heap_start = heap_end;
}

void *kmalloc(size_t size)
{
    if (size % 4 != 0)
    {
        size += 4 - (size % 4);
    }
    uint32_t current_address = heap_start;

    while (current_address < heap_end)
    {
        block_header *iter_header = (block_header *)current_address;
        if (iter_header->used == 0 && iter_header->size >= size)
        {
            terminal_write("Reusing heap\n");
            iter_header->used = 1;
            return (void *)(current_address + sizeof(block_header));
        }
        current_address += sizeof(block_header) + iter_header->size;
    }

    block_header *header = (block_header *)heap_end;
    header->size = size;
    header->used = 1;

    heap_end += sizeof(block_header);
    void *user_memory = (void *)heap_end;
    heap_end += size;
    return user_memory;
}

void kfree(void *ptr)
{
    block_header *header = (block_header *)((uint8_t *)ptr - sizeof(block_header));
    header->used = 0;
}

void heap_debug()
{
    uint32_t current = heap_start;
    while (current < heap_end)
    {
        block_header *header = (block_header *)current;
        terminal_write("Block: ");
        if (header->used)
        {
            terminal_write("USED\n");
        }
        else
        {
            terminal_write("FREE\n");
        }
        current += sizeof(block_header) + header->size;
    }
}