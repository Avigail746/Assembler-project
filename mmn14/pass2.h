/*
 * File: pass2.h
 *
 * This header file contains declarations for functions, data structures, and external variables
 * used in the second pass of the assembler. The second pass completes the machine code
 * generation by resolving symbol addresses and creating the final output files.
 */
#ifndef PASS2_H
#define PASS2_H

#include <stdio.h>

#define MAX_LABEL_LEN 31
/*
 * @struct SymbolNode
 * @brief A forward declaration for the SymbolNode data structure.
 */
typedef struct SymbolNode SymbolNode;

/*
 * @struct ExternUsageNode
 * @brief A forward declaration for the ExternUsageNode data structure.
 */
typedef struct ExternUsageNode ExternUsageNode;

/*
 * @var symTableHead
 * @brief An external variable representing the head of the symbol table linked list.
 *
 * This table is populated during the first pass and used to resolve symbol addresses.
 */
extern SymbolNode* symTableHead;

/*
 * @var externListHead
 * @brief An external variable representing the head of the external symbol usage list.
 *
 * This list stores information about where external symbols are used in the code.
 */
extern ExternUsageNode* externListHead;

/*
 * @var codeImg
 * @brief An external array representing the code image.
 *
 * This array holds the partially encoded instructions from the first pass.
 */
extern unsigned int codeImg[];
/*
 * @var dataImg
 * @brief An external array representing the data image.
 *
 * This array holds the data encoded from directives in the first pass.
 */
extern unsigned int dataImg[];

/*
 * @var codeLen
 * @brief An external variable storing the length of the code image.
 */
extern size_t codeLen;
/*
 * @var dataLen
 * @brief An external variable storing the length of the data image.
 */
extern size_t dataLen;

/*
 * @fn int pass2(const char* basename, size_t codeLen, size_t dataLen)
 * @brief Performs the second pass of the assembler.
 *
 * @param basename The base name of the input file.
 * @param codeLen The length of the code image as determined in the first pass.
 * @param dataLen The length of the data image as determined in the first pass.
 * @return 0 on success, or a non-zero value if errors occur during file operations.
 */
int pass2(const char* basename, size_t codeLen, size_t dataLen);

/*
 * @fn void generate_ent_file(const char* basename, size_t codeLenArg)
 * @brief Generates the .ent file containing entry point symbols and their addresses.
 *
 * @param basename The base name of the output file.
 * @param codeLenArg The length of the code image.
 */
void generate_ent_file(const char* basename, size_t codeLenArg);
/*
 * @fn void generate_ext_file(const char* basename)
 * @brief Generates the .ext file containing external symbols and their usage addresses.
 *
 * @param basename The base name of the output file.
 */
void generate_ext_file(const char* basename);

/*
 * @fn void free_symbol_table(void)
 * @brief Frees all memory allocated for the symbol table.
 */
void free_symbol_table(void);
/*
 * @fn void free_extern_usage_list(void)
 * @brief Frees all memory allocated for the external usage list.
 */
void free_extern_usage_list(void);
/*
 * @fn void to_base4_special(unsigned int value, char* out)
 * @brief Converts a 10-bit unsigned integer to a 5-digit special base-4 string.
 *
 * @param value The unsigned integer to convert.
 * @param out A buffer to store the resulting string.
 */
void to_base4_special(unsigned int value, char* out);
/*
 * @fn int addressing_mode(const char* operand)
 * @brief Determines the addressing mode of an operand.
 *
 * @param operand The operand string.
 * @return The addressing mode number.
 */
int addressing_mode(const char* operand);
/*
 * @fn int find_opcode(const char* op)
 * @brief Finds the opcode of an instruction.
 *
 * @param op The instruction string.
 * @return The opcode number.
 */
int find_opcode(const char* op);
/*
 * @fn int parse_number(const char* token, long* out)
 * @brief Parses a number from a string.
 *
 * @param token The string to parse.
 * @param out A pointer to store the parsed number.
 * @return 1 on success, 0 on failure.
 */
int parse_number(const char* token, long* out);
#endif 
