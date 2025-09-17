/*
 * File: pass1.h
 *
 * This header file contains declarations for functions and data structures used in the first pass
 * of the assembler. The first pass is responsible for building the symbol table and calculating
 * the memory requirements for the code and data segments.
 */
#ifndef PASS1_H
#define PASS1_H

#include <stddef.h>
#include "structures.h"
/*
 * @fn int pass1(const char* basename)
 * @brief Performs the first pass of the assembler.
 * @param basename The base name of the input file (without the extension).
 * @return 0 on success, or a non-zero value if errors are encountered.
 */
int pass1(const char* basename);

#endif 

