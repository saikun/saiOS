#ifndef MEMDEMO_H
#define MEMDEMO_H

void memdemo_pages();   // Allocate and free pages
void memdemo_map();     // Make one virtual address refer to two pages in turn
void memdemo_fault();   // Use an unmapped address. Does not return

#endif
