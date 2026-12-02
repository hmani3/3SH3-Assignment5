#include "fs_indexed.h"

int main(void) {
    initFS();
    listFiles();
    printFreeBlocks();

    createFile("alpha.txt", 3072);   // 3 data blocks + 1 index block
    createFile("beta.txt", 5120);    // 5 data blocks + 1 index block
    createFile("gamma.txt", 1500);   // 2 data blocks + 1 index block 
    listFiles();
    printFreeBlocks();

    createFile("alpha.txt", 1024);
    deleteFile("nonexistent.txt");
    createFile("huge.bin", TOTAL_BLOCKS * BLOCK_SIZE);

    deleteFile("beta.txt");
    listFiles();
    printFreeBlocks();

    createFile("delta.txt", 2048);   // 2 data blocks + 1 index block
    listFiles();
    printFreeBlocks();

    while (fs.vcb.freeBlockCount > 0) {
        allocateFreeBlock();
    }

    return 0;
}