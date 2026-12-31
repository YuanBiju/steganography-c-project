#ifndef UTIL_H
#define UTIL_H

#include <string.h>
#include <stdio.h>
#include "types.h" // Contains user defined types
#include "common.h"

/* util function prototype */

/* Check operation type (encode/decode/unsupported) */
OperationType check_operation_type(char *argv[]);

/* Check if bmp file contains "BM" string */
Status check_bmp_for_bm(FILE *fptr_bmp);

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image);

/* Get file size */
uint get_file_size(FILE *fptr);


#endif