#ifndef MPX_CONTEXT_H
#define MPX_CONTEXT_H

#include <stdint.h>

struct context {
    /*Segment registers*/
    unsigned int gs;
    unsigned int fs;
    unsigned int es;
    unsigned int ds;

    /*General-purpose registers*/
    unsigned int edi;
    unsigned int esi;
    unsigned int ebp;
    unsigned int esp;
    unsigned int ebx;
    unsigned int edx;
    unsigned int ecx;
    unsigned int eax;

    /*Interrrupt return information*/
    unsigned int eip;
    unsigned int cs;
    unsigned int eflags;
};

#endif

