#ifndef PMM_H
#define PMM_H
#include <stdint.h>
#include <stddef.h>

void pmm_init(uint32_t multiboot_magic, uint32_t multiboot_info, uint32_t kernel_end);
int pmm_alloc_frame();
void pmm_free_frame(int frame_number);
int pmm_alloc_frames(size_t count);
void pmm_free_frames(int frame_number, size_t count);
void pmm_debug();
size_t pmm_total_frames();
size_t pmm_free_frames_count();
uint32_t pmm_reserved_end();

#endif