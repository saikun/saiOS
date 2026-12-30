#ifndef PAGE_H
#define PAGE_H

// Physical memory allocator. It hands out RAM in fixed 4 KB pages.

#define PAGE_SIZE 4096

void page_init();
void *page_alloc();             // Contents are undefined. Returns 0 if none left
void page_free(void *page);     // Only for a page from page_alloc, only once
unsigned int page_free_count();

#endif
