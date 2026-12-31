#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include <string.h>
#include "types.h" // Contains user defined types
#include "common.h"
#include "util.h"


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

/* Perform decoding of bmp file and extract secret message */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status decode_open_files(DecodeInfo *decInfo);

/* Validate magic string in stego image */
Status decode_check_image_for_magic_string(FILE *fptr_image);

/* Decode Secret file extension size */
Status decode_secret_file_extension_size(DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extension(DecodeInfo *decInfo);

/* Decode the secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Close all opened files */
void decode_close_files(DecodeInfo *decInfo);

/* Int decoding function */ 
Status decode_int_from_lsb(int *data,FILE *fptr_stego_image);

/* Byte decoding function */
Status decode_byte_from_lsb(char *data, FILE *fptr_stego_image);

#endif