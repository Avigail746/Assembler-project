/*
 * File: main.c
 *
 * This file contains the main function for the assembler program. It orchestrates the
 * entire assembly process by calling the pre-assembler and the two assembly passes
 * for each input file provided as a command-line argument.
 *
 * The program's execution flow is as follows:
 * 1. It validates that at least one input file has been provided.
 * 2. It iterates through each file.
 * 3. For each file, it first runs the pre-assembler (`preprocess`).
 * 4. If the pre-assembler completes without errors, it runs the first pass (`pass1`).
 * 5. If the first pass is successful, it runs the second pass (`pass2`).
 * 6. Error messages from any stage are printed to the standard error stream.
 * 7. The program returns a non-zero value if any errors were found in any file.
 *
 * This file links all the components of the assembler project together, as described
 * in Maman 14 of the "System Programming Laboratory" course.
 */
#include <stdio.h>
#include "preprocessor.h"
#include "pass1.h"
#include "pass2.h"
/*
 * @fn int main(int argc, char* argv[])
 * @brief The entry point of the assembler program.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of strings containing the command-line arguments.
 * @return 0 if all files were assembled successfully, 1 if any errors were encountered.
 */
int main(int argc, char* argv[])
{
/*
     * @var any_error
     * @brief A flag that is set to 1 if any assembly errors are found across all files.
     */
    int any_error = 0;
/*
     * @var i
     * @brief A loop counter for iterating through the command-line arguments.
     */
    int i;
    if (argc < 2) 
    {
        fprintf(stderr, "usage: %s <file1> [file2 ...]\n", argv[0]);
        return 1;
    }
    for (i = 1; i < argc; ++i)
    {
        if (preprocess(argv[i])) 
        {
            any_error = 1;
            fprintf(stderr, "errors found in %s\n", argv[i]);
        }
        else 
            {
            if (pass1(argv[i]))  
            {
                any_error = 1;
                fprintf(stderr, "errors found in %s\n", argv[i]);
            }
            else
                {
                if (pass2(argv[i], codeLen, dataLen)) 
		{
                    any_error = 1;
                    fprintf(stderr, "errors found in %s\n", argv[i]);
                }
            }
        }
    }
    return any_error;
}

