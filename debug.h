#ifndef DEBUG_H
#define DEBUG_H

typedef struct _ListEntry {
    struct _ListEntry *prev, *next;
} ListEntry;

static inline void ListEntry_HeadInsert(ListEntry* entry, ListEntry* elem) {
    elem->prev = entry;
    elem->next = entry->next;
    entry->next->prev = elem;
    entry->next = elem;
}

static inline void ListEntry_TailInsert(ListEntry* entry, ListEntry* elem) {
    elem->prev = entry->prev;
    elem->next = entry;
    entry->prev->next = elem;
    entry->prev = elem;
}

static inline void ListEntry_Init(ListEntry* entry) {
    entry->next = entry;
    entry->prev = entry;
}

static inline void ListEntry_Remove(ListEntry* entry) {
    if (entry->next == entry || entry->prev == entry) {
        return;
    }
    
    entry->prev->next = entry->next;
    entry->next->prev = entry->prev;
    entry->next = entry;
    entry->prev = entry;
}

typedef struct _FunctionInfo {
    ListEntry link;
    void* address;
    char* funcName;
    char* moduleName;
    int offset;
} FunctionInfo;

FunctionInfo* FunctionInfo_New(void* addr, const char* fname, const char* mname, int offset);
void FunctionInfo_Del(FunctionInfo* pThis);

typedef struct _CONTEXT CONTEXT, *PCONTEXT;
void DbgInit();
ListEntry* GetStackTrace(PCONTEXT Context);
void FreeStackTrace(ListEntry* StackTrace);
void PrintStackTrace(ListEntry* StackTrace);

#endif