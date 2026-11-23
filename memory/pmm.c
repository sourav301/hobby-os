#include "pmm.h"

#define FRAME_SIZE 4096
#define BITS_PER_BYTE 8
#define MULTIBOOT_MAGIC 0x2BADB002
#define MULTIBOOT_MEMORY_MAP 0x40

static uint8_t *frame_bitmap = 0;
static uint32_t total_frames = 0;
static uint32_t used_frames = 0;
static uint32_t reserved_end = 0;
extern void terminal_write(const char *data);
extern char *itoa(int value, char *str, int base);

static void bitmap_set(uint8_t *bitmap, uint32_t index, uint8_t value)
{
    uint32_t byte_index = index / BITS_PER_BYTE;
    uint8_t bit_index = index % BITS_PER_BYTE;
    if (value)
        bitmap[byte_index] |= (1 << bit_index);
    else
        bitmap[byte_index] &= ~(1 << bit_index);
}

static uint8_t bitmap_get(uint8_t *bitmap, uint32_t index)
{
    uint32_t byte_index = index / BITS_PER_BYTE;
    uint8_t bit_index = index % BITS_PER_BYTE;
    return (bitmap[byte_index] >> bit_index) & 1;
}

static uint32_t align_up(uint32_t value, uint32_t alignment)
{
    if (value % alignment != 0)
    {
        value += alignment - (value % alignment);
    }
    return value;
}

static uint32_t align_down(uint32_t value, uint32_t alignment)
{
    return value - (value % alignment);
}

static uint32_t frame_address(uint32_t frame)
{
    return frame * FRAME_SIZE;
}

static void mark_range_free(uint32_t start, uint32_t end, uint32_t reserved_end)
{
    if (start >= end)
    {
        return;
    }

    uint32_t first_frame = align_up(start, FRAME_SIZE) / FRAME_SIZE;
    uint32_t last_frame = align_down(end, FRAME_SIZE) / FRAME_SIZE;

    if (last_frame > total_frames)
    {
        last_frame = total_frames;
    }

    for (uint32_t frame = first_frame; frame < last_frame; frame++)
    {
        if (frame_address(frame) < reserved_end)
        {
            continue;
        }
        if (!bitmap_get(frame_bitmap, frame))
        {
            continue;
        }
        bitmap_set(frame_bitmap, frame, 0);
        if (used_frames > 0)
        {
            used_frames--;
        }
    }
}

void pmm_init(uint32_t multiboot_magic, uint32_t multiboot_info, uint32_t kernel_end)
{
    uint32_t highest_address = 16 * 1024 * 1024;
    uint32_t mmap_addr = 0;
    uint32_t mmap_length = 0;
    int mmap_valid = 0;

    if (multiboot_magic == MULTIBOOT_MAGIC && multiboot_info != 0)
    {
        uint32_t flags = *(uint32_t *)multiboot_info;
        if (flags & MULTIBOOT_MEMORY_MAP)
        {
            mmap_length = *(uint32_t *)(multiboot_info + 44);
            mmap_addr = *(uint32_t *)(multiboot_info + 48);
            mmap_valid = 1;
        }
        else
        {
            uint32_t mem_upper = *(uint32_t *)(multiboot_info + 8);
            highest_address = 1024 * 1024 + mem_upper * 1024;
        }
    }

    if (mmap_valid)
    {
        highest_address = 0;
        uint32_t offset = 0;
        while (offset < mmap_length)
        {
            uint32_t entry = mmap_addr + offset;
            uint32_t size = *(uint32_t *)entry;
            uint32_t base_low = *(uint32_t *)(entry + 4);
            uint32_t base_high = *(uint32_t *)(entry + 8);
            uint32_t length_low = *(uint32_t *)(entry + 12);
            uint32_t length_high = *(uint32_t *)(entry + 16);
            uint32_t type = *(uint32_t *)(entry + 20);

            if (size == 0)
            {
                break;
            }
            if (base_high == 0 && length_high == 0 && type == 1)
            {
                uint32_t end = base_low + length_low;
                if (end > base_low && end > highest_address)
                {
                    highest_address = end;
                }
            }
            offset += size + sizeof(uint32_t);
        }
    }

    if (highest_address == 0)
    {
        highest_address = 16 * 1024 * 1024;
    }
    if (highest_address > 0xFFC00000)
    {
        highest_address = 0xFFC00000;
    }

    total_frames = align_up(highest_address, FRAME_SIZE) / FRAME_SIZE;
    uint32_t bitmap_bytes = align_up(total_frames, BITS_PER_BYTE) / BITS_PER_BYTE;
    frame_bitmap = (uint8_t *)align_up(kernel_end, 16);
    reserved_end = align_up((uint32_t)frame_bitmap + bitmap_bytes, FRAME_SIZE);

    for (uint32_t i = 0; i < bitmap_bytes; i++)
    {
        frame_bitmap[i] = 0xFF;
    }
    used_frames = total_frames;

    if (mmap_valid)
    {
        uint32_t offset = 0;
        while (offset < mmap_length)
        {
            uint32_t entry = mmap_addr + offset;
            uint32_t size = *(uint32_t *)entry;
            if (size == 0)
            {
                break;
            }
            uint32_t base_low = *(uint32_t *)(entry + 4);
            uint32_t base_high = *(uint32_t *)(entry + 8);
            uint32_t length_low = *(uint32_t *)(entry + 12);
            uint32_t length_high = *(uint32_t *)(entry + 16);
            uint32_t type = *(uint32_t *)(entry + 20);

            if (base_high == 0 && length_high == 0 && type == 1)
            {
                uint32_t end = base_low + length_low;
                mark_range_free(base_low, end, reserved_end);
            }
            offset += size + sizeof(uint32_t);
        }
    }
    else
    {
        mark_range_free(0, highest_address, reserved_end);
    }
}

int pmm_alloc_frame()
{
    if (frame_bitmap == 0)
    {
        return -1;
    }

    for (uint32_t frame = 0; frame < total_frames; frame++)
    {
        if (!bitmap_get(frame_bitmap, frame))
        {
            bitmap_set(frame_bitmap, frame, 1);
            used_frames++;
            return (int)frame;
        }
    }
    return -1;
}

void pmm_free_frame(int frame_number)
{
    if (frame_number < 0 || (uint32_t)frame_number >= total_frames)
    {
        return;
    }
    if (bitmap_get(frame_bitmap, (uint32_t)frame_number))
    {
        bitmap_set(frame_bitmap, (uint32_t)frame_number, 0);
        if (used_frames > 0)
        {
            used_frames--;
        }
    }
}

int pmm_alloc_frames(size_t count)
{
    if (count == 0 || frame_bitmap == 0)
    {
        return -1;
    }

    for (uint32_t start = 0; start < total_frames; start++)
    {
        size_t available = 0;
        while (available < count && start + available < total_frames &&
               !bitmap_get(frame_bitmap, start + (uint32_t)available))
        {
            available++;
        }
        if (available == count)
        {
            for (size_t i = 0; i < count; i++)
            {
                bitmap_set(frame_bitmap, start + (uint32_t)i, 1);
            }
            used_frames += (uint32_t)count;
            return (int)start;
        }
    }
    return -1;
}

void pmm_free_frames(int frame_number, size_t count)
{
    if (frame_number < 0)
    {
        return;
    }
    for (size_t i = 0; i < count; i++)
    {
        uint32_t frame = (uint32_t)frame_number + (uint32_t)i;
        if (frame >= total_frames)
        {
            break;
        }
        pmm_free_frame((int)frame);
    }
}

size_t pmm_total_frames(void)
{
    return total_frames;
}

size_t pmm_free_frames_count(void)
{
    if (frame_bitmap == 0)
    {
        return 0;
    }
    if (used_frames > total_frames)
    {
        return 0;
    }
    return total_frames - used_frames;
}

uint32_t pmm_reserved_end(void)
{
    return reserved_end;
}

void pmm_debug(void)
{
    char value[16];

    terminal_write("PMM: total frames=");
    itoa((int)pmm_total_frames(), value, 10);
    terminal_write(value);
    terminal_write(", used=");
    itoa((int)used_frames, value, 10);
    terminal_write(value);
    terminal_write(", free=");
    itoa((int)pmm_free_frames_count(), value, 10);
    terminal_write(value);
    terminal_write("\n");
}