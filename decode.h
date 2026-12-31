#ifndef DECODE_H
#define DECODE_H

#include <string.h>
#include "types.h" // Contains user defined types
#include "common.h"


typedef struct _DecodeInfo
{
    /* Secret File Info */
    char *secret_fname;
    FILE *fptr_secret;
    char extn_secret_file[MAX_FILE_SUFFIX];
    long extn_size;
    //char secret_data[MAX_SECRET_BUF_SIZE];
    long size_secret_file;

    /* Stego Image Info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

} DecodeInfo;

/* Validate the arguments, validate both bmp and text file */
Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo);

#endif