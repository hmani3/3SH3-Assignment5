// setup
#include "fs_indexed.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FileSystem fs;

// -- FILE SYSTEM OPERATIONS --

// initialise VOLUME CONTROL BLOCK in FS structure, including block numbers
// display message if initialisation successful, total number of blocks created & block size, else error
void initFS() {
    // free everything that may exist in case this is double called
    FreeBlockNode *cur = fs.vcb.freeBlockHead;
    while (cur != NULL) {
        FreeBlockNode *next = cur->next;
        free(cur);
        cur = next;
    }

    // initialise the values we will need to track free block linked list and total count
    fs.vcb.freeBlockHead = NULL;
    fs.vcb.freeBlockTail = NULL;
    fs.vcb.freeBlockCount = 0;

    // for the number of blocks, set up that many blocks
    for (int i = 0; i < TOTAL_BLOCKS; i ++) {  

        // initialise each block with its id and empty data
        fs.vcb.diskBlocks[i].blockNumber = i;
        memset(fs.vcb.diskBlocks[i].data, 0, BLOCK_SIZE);

        // add each disk block to the linked list and increment freeBlockCount
        returnFreeBlock(&fs.vcb.diskBlocks[i]);
    }

    for (int i = 0; i < MAX_FILES; i ++) {  

        // initialise each FIB with its id and empty data
        fs.vcb.files[i].fileID = i;
        fs.vcb.files[i].status = 0;
        fs.vcb.files[i].fileSize = 0;
        fs.vcb.files[i].blockCount = 0;
        fs.vcb.files[i].indexBlock = NULL;
        memset(fs.vcb.files[i].fileName, 0, MAX_FILENAME);
    }
    fs.vcb.nextFibID = 0;
    fs.vcb.fileCount = 0;

    if (fs.vcb.freeBlockCount == TOTAL_BLOCKS) {
        printf("Filesystem initialized with %d blocks of %d bytes each.\n", TOTAL_BLOCKS, BLOCK_SIZE);
    } else {
        fprintf(stderr, "Error: Filesystem initialization failed (%d/%d blocks initialized).\n",
                fs.vcb.freeBlockCount, TOTAL_BLOCKS);
    }
    
}

// 1. check total num of files is under maxi
// 2. verify num of blocks requires is <= free available blocks if yes, allocate using
//    indexed alloation scheme and allocateFreeBlock(), allocate a block 2 store pointers
// 3. Update free blocks (whatever we used)
// 4. allocate a FILE INFORMATION BLOCK ID to new file using getFileInformationBlockID()
// 5. update the FILE INFORMATION BLOCK LIST in file system
// 6. display success or error message respectively
void createFile(const char *filename, int size) {
    // All initial checks for the validity of file slots available, valid size, valid filename
    if (fs.vcb.fileCount >= MAX_FILES) { printf("No free file slots, %d/%d in use\n", fs.vcb.fileCount, MAX_FILES); return; }
    if (size < 0) { printf("Cannot create a file with size `%d`\n", size); return; }
    if (filename == NULL || strlen(filename) == 0) { printf("Invalid filename.\n"); return; }
    if (strlen(filename) >= MAX_FILENAME) { printf("Error: Filename '%s' exceeds max length of %d characters.\n", filename, MAX_FILENAME - 1); return; }

    // first, check whether the size fits among remaining blocks and allocate as such
    // using ceiling of integer division, careful with division by 0
    int blocksRequired = (size == 0) ? 0 : ((size + BLOCK_SIZE - 1) / BLOCK_SIZE);

    // plus 1 index block
    blocksRequired ++;

    if (blocksRequired > fs.vcb.freeBlockCount) { 
        printf("Not enough blocks available, %d required and %d/%d in use\n", blocksRequired, TOTAL_BLOCKS - fs.vcb.freeBlockCount, TOTAL_BLOCKS); 
        return;
    }

    // we store blocks in index as numbers, so check index blox can hold
    if (blocksRequired-1 > (int) (BLOCK_SIZE/sizeof(int))) { printf("Index block cannot store `%d` int pointers\n", blocksRequired-1); return; }
    
    // loop thru stored files to check if there is a dupe name, then reject
    for (int i = 0; i < MAX_FILES; i ++) {
        if (fs.vcb.files[i].status == 1 && strcmp(fs.vcb.files[i].fileName, filename) == 0) {
            printf("A file with name `%s` already exists\n", filename);
            return;
        }
    }

    // if we are here, we have enough so allocate x + 1 required blocks
    Block *idx = allocateFreeBlock();
    memset(idx->data, 0, BLOCK_SIZE);

    // get next file block id
    int fibID = getFileInformationBlockID();
    if (fibID == -1) {
        printf("Error: Failed to allocate FIB ID for '%s'.\n", filename);
        returnFreeBlock(idx);
        return;
    }

    // cast block data to hold int pointers since we number every block
    // then store block numbers of allocated blocks in idx block
    int *blockIds = (int *) idx->data;
    for (int i = 0; i < blocksRequired-1; i++) { blockIds[i] = allocateFreeBlock()->blockNumber; }

    // copy over name and all other file details
    strcpy(fs.vcb.files[fibID].fileName, filename);
    fs.vcb.files[fibID].fileSize = size; 
    fs.vcb.files[fibID].blockCount = blocksRequired-1;
    fs.vcb.files[fibID].status = 1; 
    fs.vcb.files[fibID].indexBlock = idx; 

    fs.vcb.fileCount ++;

    printf("File '%s' created with %d data blocks + 1 index block.\n",
           filename, blocksRequired -1);

    return;

}

// 1. Locate the FILE INFORMATION BLOCK ID for the file 
// 2. return all blocks used by the FIB ID (INCLUDING INDEX) to the free block list
//    using returnFreeBlock(Block);
// 3. Return FIB ID to the system update available FIB IDs
// 4. display success or error message respectively
void deleteFile(const char *filename) {
    // check for valid filename
    if (filename == NULL) { printf("Invalid filename.\n"); return; }

    // iterating through all files, look for the fibid matching this filename, return if there is none
    int curFibID = -1;
    for (int i = 0; i < MAX_FILES; i ++) {
        if (fs.vcb.files[i].status == 1 && strcmp(fs.vcb.files[i].fileName, filename) == 0) {
            curFibID = fs.vcb.files[i].fileID; break;
        }
    }
    if (curFibID == -1) {printf("No file with name `%s` was found\n", filename); return;}
    
    // using index block to see what 2 free, then free the index block itself
    Block * idx = fs.vcb.files[curFibID].indexBlock;
    int *blockIds = (int *) idx->data;
    for (int i = 0; i < fs.vcb.files[curFibID].blockCount; i++) { 
        memset(fs.vcb.diskBlocks[blockIds[i]].data, 0, BLOCK_SIZE);
        returnFreeBlock(&fs.vcb.diskBlocks[blockIds[i]]);}
    memset(idx->data, 0, BLOCK_SIZE);
    returnFreeBlock(idx);
    
    // reset all the information of the file (not necessary, only status, but safer)
    // and decrement file count, output success
    fs.vcb.files[curFibID].status = 0;
    fs.vcb.files[curFibID].fileSize = 0;
    fs.vcb.files[curFibID].blockCount = 0;
    fs.vcb.files[curFibID].indexBlock = NULL;
    memset(fs.vcb.files[curFibID].fileName, 0, MAX_FILENAME);
    fs.vcb.fileCount-=1;
    
    printf("File '%s' deleted.\n", filename);

    return;
}

// Display all files as such:
// ```
// Root Directory Listing (2 files):
// alpha.txt | 3072 bytes | 3 data blocks | FIBID=0
// beta.txt  | 5120 bytes | 5 data blocks | FIBID=1 
// ```
void listFiles() {
    printf("\nRoot Directory Listing (%d files):\n", fs.vcb.fileCount);
    for (int i = 0; i < MAX_FILES; i++) {
        if (fs.vcb.files[i].status == 1) {
            FIB temp = fs.vcb.files[i];
            printf("  %-10s | %6d bytes | %2d data blocks | FIBID=%d\n",
                temp.fileName, temp.fileSize, temp.blockCount, temp.fileID);
        }
    }
}

//  -- UTILITY FUNCTIONS -- 

// Remove a free block from the head of the free block list and return it (if possible)
Block *allocateFreeBlock() {
    if (fs.vcb.freeBlockHead == NULL || fs.vcb.freeBlockCount <= 0) { printf("No free blocks available for allocation\n"); return NULL; }

    // get free block from head
    FreeBlockNode *toFree = fs.vcb.freeBlockHead;
    Block *temp = toFree->block;

    // if there was only one free block, head = tail, otherwise move head down
    if (fs.vcb.freeBlockCount == 1) { fs.vcb.freeBlockTail = NULL; fs.vcb.freeBlockHead = NULL;}
    else { fs.vcb.freeBlockHead = fs.vcb.freeBlockHead->next;} 
    
    // decrement free block count, free removed freeblocknode, return block
    free(toFree);
    fs.vcb.freeBlockCount --;
    return temp; 
}

// Return a free block to the tail of the free block list
void returnFreeBlock(Block *block) {
    // prevent crashing from wrong input
    if (block == NULL) { fprintf(stderr, "Cannot return NULL block\n"); return;}

    // create space for a FreeBlockNode pointer
    FreeBlockNode *newTail = malloc(sizeof(FreeBlockNode));
    if (newTail == NULL) { perror("Unable to initialise FreeBlockNode\n"); return;}

    // add actual info for FreeBlockNode
    newTail->block = block;
    newTail->next = NULL;

    // if no tail, the head and tail are both null (cuz otherwise head = tail, if tail = null no nodes)
    // set both tail and head to new block
    if (fs.vcb.freeBlockTail == NULL) { 
        fs.vcb.freeBlockTail = newTail; 
        fs.vcb.freeBlockHead = newTail; 
    }
    // otherwise we set the next for the prev tail to this one, then write it over as the new tail
    else { 
        fs.vcb.freeBlockTail->next = newTail; 
        fs.vcb.freeBlockTail = newTail;
    }

    // returning a block to tail = increment freeblockcount
    fs.vcb.freeBlockCount ++;

    return;
}

// Display all free block numbers and total count of free blocks
void printFreeBlocks() {
    // start at freeblockhead, traverse
    FreeBlockNode *cur = fs.vcb.freeBlockHead;
    printf("\nFree Blocks (%d): ", fs.vcb.freeBlockCount);
    while (cur != NULL) {
        printf("[%d] -> ", cur->block->blockNumber);
        cur = cur->next;
    }
    printf("NULL\n");
}

// Allocate a FIB ID to a new file
int getFileInformationBlockID() {
    if (fs.vcb.fileCount >= MAX_FILES) { printf("No free file slots, %d/%d in use\n", fs.vcb.fileCount, MAX_FILES); return -1; }
    for (int i = 0; i < MAX_FILES; i ++) {
        int choice = (fs.vcb.nextFibID + i) % MAX_FILES;
        if (fs.vcb.files[choice].status == 0) { 
            fs.vcb.nextFibID = (choice+ 1) % MAX_FILES; 
            return choice;
        }
    } 
    return -1;
}
