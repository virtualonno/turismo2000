#ifndef VTABLE_H
#define VTABLE_H

/* A virtual table as the compiler writes it. Entry 0 holds the function that returns the
   type information of the class, the virtual functions follow in declaration order. */
struct VtableEntry {
    short delta, index;
    const char *function;
};

#define VTABLE_ENTRY(function) { 0, 0, (const char *)&function }
#define VTABLE_PURE VTABLE_ENTRY(__pure_virtual)

extern char __pure_virtual[];

/* Shared virtual methods referenced across C vtable data units. */
extern char update__7Control[];
extern char getHeldButtons__7Control[];
extern char getPressedButtons__7Control[];
extern char getReleasedButtons__7Control[];
extern char getAnalog__7ControlUi[];
extern char applyProjection__10CameraBase[];
extern char update__10CameraBaseP7Control[];

/* A pointer to a non-virtual member function uses the same 8-byte descriptor with index -1. */
#define MEMBER_FUNCTION(function) { 0, -1, (const char *)&function }

/* Three strings that a common header of the original leaves in the small data of each unit
 * that includes it. No routine of this program refers to them. */
struct HeaderStrings {
    char dot[8], star[8], newline[4];
};

/* As they stand where the next string of the unit follows. */
struct PaddedHeaderStrings {
    struct HeaderStrings strings __attribute__((aligned(8)));
};

#define HEADER_STRINGS { ".", "*", "\n" }
#define PADDED_HEADER_STRINGS { HEADER_STRINGS }

#endif
