#ifndef FS_OS_H
#define FS_OS_H

#define BLOCK_SIZE 1024
#define TOTAL_BLOCKS 64
#define MAX_FILES 10
#define MAX_FILENAME 256

typedef struct Block {
    unsigned char data[BLOCK_SIZE];
    int blockNumber;
} Block;

typedef struct FreeBlockNode {
    Block *block;
    struct FreeBlockNode *next;
} FreeBlockNode;

typedef struct FIB {
    int fileID;
    char fileName[MAX_FILENAME];
    int fileSize;
    int blockCount;
    int status;
    Block *indexBlock;
} FIB;

typedef struct VCB {
    FreeBlockNode *freeBlockHead;
    FreeBlockNode *freeBlockTail;
    Block diskBlocks[TOTAL_BLOCKS];
    int freeBlockCount;

    FIB files[MAX_FILES];
    int nextFibID;
    int fileCount;
} VCB;

typedef struct FileSystem {
    VCB vcb;
} FileSystem;

void initFS(void);
void createFile(const char *filename, int size);
void deleteFile(const char *filename);
void listFiles(void);
Block *allocateFreeBlock(void);
void returnFreeBlock(Block *block);
void printFreeBlocks(void);
int getFileInformationBlockID(void);

extern FileSystem fs;

#endif
