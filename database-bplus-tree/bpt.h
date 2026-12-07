#ifndef __BPT_H__
#define __BPT_H__

#include <stdio.h>
#include<stdlib.h>
#include<string.h>
#include <stdint.h>

#define PAGE_SIZE 4096
#define VALUE_SIZE 120
#define LEAF_ORDER 32 //리프 레코드가 최대 31개까지 order는 키수 +1 이기때문에 레코드가 31개까지가능하다는 의미다 레코드에 키 값 이렇게잇으니까
#define INTERNAL_ORDER 249 // 내부노드 최대 248개 엔트리 이거는 키 포인터 이렇게 존재한다 키가 최대 248개까지가능 -> 엔트리 248개까지가능하다는 의미

#pragma pack(push,1) //구조체에서는 내부필드 끼리 공간이 존재하는데 그걸 없애겟다는선언임

typedef struct{
    uint64_t free_pagenum; //8바이트
    uint64_t root_pagenum; //8바이트
    uint64_t num_pages; //8바이트  
    uint8_t reserved[PAGE_SIZE-24]; //4096바이트에서 24바이트 줄엇으니까 1바이트 *(4096-24)만큼 바이트를 reserved로 
}HeaderPage;

typedef struct{
    uint64_t next_free;
    uint8_t reserved[PAGE_SIZE-8];
}FreePage;

typedef struct 
{
    int64_t key;
    char value[VALUE_SIZE]; //120바이트는 값 char 120 개 로 120바이트 할당
}Record;

typedef struct{
    int64_t key;
    uint64_t child;
}Entry;

typedef struct{
    uint64_t parent;
    uint32_t is_leaf;
    uint32_t num_keys;
    uint8_t reserved[104];
    uint64_t special;
}NodeHeader;

typedef struct{
    NodeHeader hdr;
    Record records[LEAF_ORDER-1];
}LeafPage;

typedef struct{
    NodeHeader hdr;
    Entry entries[INTERNAL_ORDER-1];
}InternalPage;

typedef union
{
    HeaderPage header;
    FreePage free_pg;
    LeafPage leaf;
    InternalPage internal;
    uint8_t raw[PAGE_SIZE]; // 페이지를 1바이트씩 쪼갠 파일구조 p.raw로 저장을하면 p.raw[32]뭐 이렇게써서 32번쨰 바이트 데이터 변경하거나 등등
}Page;

#pragma pack(pop)

int   open_table(char *pathname);
int   db_insert(int64_t key, char *value);
char* db_find(int64_t key);
int   db_delete(int64_t key);
void  print_tree(void);

#endif