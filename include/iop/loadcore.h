#ifndef IOP_LOADCORE_H
#define IOP_LOADCORE_H

#include "iop/types.h"

#define RESIDENT_END    0
#define NO_RESIDENT_END 1

typedef struct ModuleInfo {
    char *name;
    u_short version;
} ModuleInfo;

#define MODULE_ID(name, ver) ModuleInfo Module = { (name), (ver) }

struct export_table {
    u_int magic;
    struct export_table *next;
    u_short version;
    u_short mode;
    u_char name[8];
    void *entry[0];
};

struct libhead {
    void *next;
    void *reserved;
    u_short version;
    u_short flags;
    char name[8];
};

struct BootMode {
    int id;
    int flags;
};

typedef struct bootparam {
    unsigned short value;
    unsigned char key;
    unsigned char extwords;
    unsigned long eword[0];
} BootParam;

#define KEY_DECItype       1
#define KEY_EEbootparam    2
#define KEY_IOPbootparam   3

#define IBP_no_sif_init    (1 << 0)
#define IBP_no_iop_service (1 << 1)
#define IBP_no_auto_load   (1 << 2)

extern void FlushDcache(void);
extern int RegisterLibraryEntries(struct export_table *lib);
extern int ReleaseLibraryEntries(struct export_table *lib);
extern void *QueryLibraryEntryTable(struct libhead *library);
extern void *QueryBootMode(int id);
#define QueryBootParam(key) ((BootParam *)QueryBootMode(key))

#endif /* IOP_LOADCORE_H */
