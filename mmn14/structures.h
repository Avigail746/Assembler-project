/*
 * File: structures.h
 *
 * This header file defines the fundamental data structures and constants used throughout
 * the assembler program. It serves as a central point for type definitions that are
 * shared between the pre-assembler, the two assembly passes, and the main function.
 * The structures are designed to manage symbols, code and data images, and
 * lists of external symbol usages.
 */
#ifndef STRUCTURES_H
#define STRUCTURES_H


#define MAX_LINE_LEN 256
#define MAX_LABEL_LEN 31
#define MAX_DATA_IMG 2048
#define MAX_CODE_IMG 2048

/*
 * @def IC_INIT
 * [cite_start]@brief The initial value of the instruction counter (IC), which is 100[cite: 938].
 */
#define IC_INIT 100

/*
 * @enum DirectiveType
 * [cite_start]@brief Defines the different types of directives in the assembly language[cite: 711].
 *
 * [cite_start]DIR_DATA: The `.data` directive for defining integer data[cite: 721].
 * [cite_start]DIR_STRING: The `.string` directive for defining a string literal[cite: 739].
 * [cite_start]DIR_MAT: The `.mat` directive for defining a matrix[cite: 750].
 * [cite_start]DIR_EXTERN: The `.extern` directive for declaring an external symbol[cite: 764].
 * [cite_start]DIR_ENTRY: The `.entry` directive for declaring an entry point[cite: 756].
 * DIR_UNKNOWN: An undefined or unrecognized directive.
 */
typedef enum { DIR_DATA, DIR_STRING, DIR_MAT, DIR_EXTERN, DIR_ENTRY, DIR_UNKNOWN } DirectiveType;
/*
 * @enum SymbolType
 * [cite_start]@brief Defines the type or category of a symbol based on its location and purpose[cite: 1001, 1006].
 *
 * SYM_CODE: A symbol that represents a code address.
 * SYM_DATA: A symbol that represents a data address.
 * [cite_start]SYM_EXTERN: A symbol that is defined in another file[cite: 1005].
 * [cite_start]SYM_ENTRY: A symbol that is an entry point for external use[cite: 1022].
 */
typedef enum { SYM_CODE, SYM_DATA, SYM_EXTERN, SYM_ENTRY } SymbolType;
/*
 * @struct Symbol
 * @brief Represents a symbol (label) in the assembly code.
 *
 * @var name The name of the symbol.
 * [cite_start]@var value The numeric value of the symbol, typically its memory address[cite: 911].
 * [cite_start]@var type The type of the symbol, from the SymbolType enum[cite: 949].
 */
typedef struct {
    char name[MAX_LABEL_LEN + 1];
    int value;
    SymbolType type;
} Symbol;
/*
 * @struct SymbolNode
 * @brief A node in the linked list that forms the symbol table.
 *
 * @var symbol The Symbol data for this node.
 * @var next A pointer to the next node in the list.
 */
typedef struct SymbolNode {
    Symbol symbol;
    struct SymbolNode* next;
} SymbolNode;
/*
 * @struct CodeRecord
 * @brief Stores information about an instruction's location and size in the code image.
 *
 * @var ic The instruction counter value (address) of the instruction.
 * @var L The length of the instruction in memory words.
 */
typedef struct {
    size_t ic;
    size_t L;
} CodeRecord;
/*
 * @struct ExternUsageNode
 * @brief A node in the linked list that tracks the usage of external symbols.
 *
 * @var name The name of the external symbol.
 * @var address The address in the code where the external symbol is referenced.
 * @var next A pointer to the next node in the list.
 */
typedef struct ExternUsageNode {
    char name[MAX_LABEL_LEN + 1];
    int address;
    struct ExternUsageNode* next;
} ExternUsageNode;

#endif
