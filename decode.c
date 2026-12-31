#include <stdio.h>
#include <string.h>

#include "decode.h"
#include "types.h"
#include "common.h"

/* Validate and open bmp file from arguments */
static Status validate_bmp_file(const char *input_file, DecodeInfo *decInfo);
/* Get secret file extension from bmp file*/
static Status get_secret_file_extension(FILE *fptr_bmp);
/* Validate and open secret message text file*/
static Status validate_secret_file(const char *input_file, DecodeInfo *decInfo);

/* Function Definitions */

/* Validate the arguments, validate both bmp and text file
 * Inputs: argc - argument count,
 * argv - arguments
 * decInfo - decode info structure
 * Return: Status denoting e_success or e_failure
 */
Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo){
    if(e_failure == validate_bmp_file(argv[2],decInfo)){
        return e_failure;
    }
    
    return e_success;
}

/* Validate and open bmp file from arguments */
Status validate_bmp_file(const char *input_file, DecodeInfo *decInfo){
    char *sptr = NULL;

    // Validate if source image has .bmp extension
    if(((sptr = strstr(input_file,".bmp")) != NULL) && (*(sptr+4) == '\0')){
        decInfo->stego_image_fname = input_file;
    }
    else{
        fprintf(stderr, "\n!!!Third argument should be a .bmp file!!!\n");
        return e_failure;
    }

    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname,"r");

    if(decInfo->fptr_stego_image == NULL){
    	perror("fopen");
    	fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", decInfo->stego_image_fname);
    	return e_failure;
    }

    if(e_failure == check_bmp_for_bm(decInfo->fptr_stego_image)){
        return e_failure;
    }

    if(e_failure == check_bmp_for_magic_string(decInfo->fptr_stego_image)){
        return e_failure;
    }

    if(e_failure == get_extn_from_bmp(decInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Check if bmp file contains "BM" string
 * Inputs: fptr_bmp - file pointer to bmp file
 * Return: Status denoting e_success or e_failure 
 */
static Status check_bmp_for_bm(FILE *fptr_bmp){
    char valid_str[2];

    rewind(fptr_bmp);

    fread(valid_str,2,1,fptr_bmp);

    if(ferror(fptr_bmp)){
        perror("Read error");
        return e_failure;
    }

    if(strncmp(valid_str,BMP_VALID_STR,2)){
        fprintf(stderr, "\n!!! ERROR: bmp file is invalid !!!\n");
        return e_failure;
    }

    return e_success;
}

/* Check if bmp file contains magic string
 * Inputs: fptr_bmp - file pointer to bmp file
 * Return: Status denoting e_success or e_failure 
 */
static Status check_bmp_for_magic_string(FILE *fptr_bmp){
    char valid_str[2];

    // Move file pointer to after the header to read the magic string
    fseek(fptr_bmp,BMP_HEADER_SIZE,SEEK_SET);

    // Read the magic string
    fread(valid_str,2,1,fptr_bmp);

    if(ferror(fptr_bmp)){
        perror("Read error");
        return e_failure;
    }

    if(strncmp(valid_str,MAGIC_STRING,2)){
        fprintf(stderr, "\n!!! ERROR: Magic string doesn't match !!!\n");
        return e_failure;
    }

    return e_success;
}

/* Check if bmp file contains magic string
 * Inputs: decInfo - decode info structure
 * Return: Status denoting e_success or e_failure 
 */
static Status get_secret_file_extension(DecodeInfo *decInfo){
    // Read the size of secret file extension
    fread(&decInfo->extn_size,2,1,decInfo->fptr_stego_image);

    if(ferror(decInfo->fptr_stego_image)){
        perror("Read error");
        return e_failure;
    }

    // Read the extension from the bmp file
    fread(decInfo->extn_secret_file,decInfo->extn_size,1,decInfo->fptr_stego_image);

    if(ferror(decInfo->fptr_stego_image)){
        perror("Read error");
        return e_failure;
    }

    return e_success;
}

/* Int decoding function
 * Inputs: pointer to setgo image,
 * fptr_src_image - file pointer to source image
 * fptr_stego_image - file pointer to stego image
 * Output: Status denoting e_success or e_failure
 */
Status encode_int_to_lsb(int *data, FILE *fptr_stego_image){
    char encode_buffer[INT_SIZE_IN_BITS];

    // Read 8 bytes of data
    fread(encode_buffer,INT_SIZE_IN_BITS,1,fptr_src_image);

    if(ferror(fptr_src_image)){
        perror("Read error");
        return e_failure;
    }

    for(int i=0;i<INT_SIZE_IN_BITS;i++){
        if(data&(1U<<(31-i))){
            encode_buffer[i] |= 1;
        }
        else{
            encode_buffer[i] &= ~(1);
        }
    }

    fwrite(&encode_buffer,INT_SIZE_IN_BITS,1,fptr_stego_image);

    if(ferror(fptr_stego_image)){
        perror("Write error");
        return e_failure;
    }

    return e_success;
}

/* Int encoding function
 * Inputs: data to be encoded,
 * fptr_src_image - file pointer to source image
 * fptr_stego_image - file pointer to stego image
 */
Status encode_byte_to_lsb(char data, FILE *fptr_src_image, FILE *fptr_stego_image){
    char encode_buffer[BYTE_SIZE_IN_BITS];

    // Read 8 bytes of data
    fread(encode_buffer,BYTE_SIZE_IN_BITS,1,fptr_src_image);

    if(ferror(fptr_src_image)){
        perror("Read error");
        return e_failure;
    }

    for(int i=0;i<BYTE_SIZE_IN_BITS;i++){
        if(data&(1<<(7-i))){
            encode_buffer[i] |= 1;
        }
        else{
            encode_buffer[i] &= ~(1);
        }
    }

    fwrite(&encode_buffer,BYTE_SIZE_IN_BITS,1,fptr_stego_image);

    if(ferror(fptr_stego_image)){
        perror("Write error");
        return e_failure;
    }

    return e_success;
}