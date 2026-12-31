#include <stdio.h>
#include <string.h>

#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Check type of operation
 * Inputs: arguments passed from command line
 * Output: Type of operation to be performed
 */
OperationType check_operation_type(char *argv[]){
    if(strncmp(argv[1],"-e",2) == 0){
        return e_encode;
    }
    else if(strncmp(argv[1],"-d",2) == 0){
        return e_decode;
    }
    else{
        return e_unsupported;
    }
}

/* Validate the encoding arguments
 * Inputs: arguments passed from command line, 
 * structure containing encoding information
 * Output: validation status, e_success or e_failure
 */
Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo){
    char *sptr = NULL;
    char *c_ptr = NULL;

    // Validate if source image has .bmp extension
    if(((sptr = strstr(argv[2],".bmp"))  != NULL) && (*(sptr+4) == '\0')){
        encInfo->src_image_fname = argv[2];
    }
    else{
        fprintf(stderr, "\n!!!Third argument should be a .bmp file!!!\n");
        return e_failure;
    }

    // Validate if secret message file has .txt extension
    if(((c_ptr = strrchr(argv[3],".")) != NULL) && (*(++c_ptr) != '\0')){
        encInfo->secret_fname = argv[3];

        // Store the extension in buffer
        strncpy(encInfo->extn_secret_file,c_ptr,MAX_FILE_SUFFIX);

        // Store the extension size
        encInfo->extn_size = strnlen(encInfo->extn_secret_file,MAX_FILE_SUFFIX);
    }
    else{
        fprintf(stderr, "\n!!!Fourth argument should be a text file!!!\n");
        return e_failure;
    }

    if(argc == 5){
        if(((sptr = strstr(argv[4],".bmp")) != NULL) && (*(sptr+4) == '\0')){
            encInfo->stego_image_fname = argv[4];
        }
        else{
            fprintf(stderr, "\n!!!Fifth argument should be a .bmp file!!!\n");
            return e_failure;
        }
    }
    else{
        encInfo->stego_image_fname = "out.bmp";
    }

    return e_success;
}

/* Perform the encoding (open files and store pointer in struct)
 * Inputs: structure containing encoding information
 * Output: Status denoting e_success or e_failure
 */
Status do_encoding(EncodeInfo *encInfo){
    if(e_failure == open_files(encInfo)){
        return e_failure;
    }

    if(e_failure == check_capacity(encInfo)){
        return e_failure;
    }
    
    if(e_failure == copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    if(e_failure == encode_magic_string(MAGIC_STRING,encInfo)){
        return e_failure;
    }

    if(e_failure == encode_secret_file_extn_size(encInfo)){
        return e_failure;
    }

    if(e_failure == encode_secret_file_extn(encInfo->extn_secret_file,encInfo)){
        return e_failure;
    }

    if(e_failure == encode_secret_file_size(encInfo)){
        return e_failure;
    }

    if(e_failure == encode_secret_file_data(encInfo)){
        return e_failure;
    }

    if(e_failure == copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    close_files(encInfo);

    return e_success;
}

/* Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", encInfo->src_image_fname);
    	return e_failure;
    }

    if(e_failure == check_bmp_for_bm(encInfo)){
        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", encInfo->secret_fname);
    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", encInfo->stego_image_fname);
    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}

/* Check if bmp file contains "BM" string
 * Inputs: decInfo - decode info structure
 * Return Value: e_success or e_failure
 */
static Status check_bmp_for_bm(EncodeInfo *encInfo){
    char valid_str[2];

    rewind(encInfo->fptr_src_image);

    // Read the first two bytes of the input source file
    fread(valid_str,2,1,encInfo->fptr_src_image);

    if(ferror(encInfo->fptr_src_image)){
        perror("Read error");
        return e_failure;
    }

    // The first two bytes must be BM for a valid bmp file
    if(strncmp(valid_str,BMP_VALID_STR,2)){
        fprintf(stderr,"\n!!! File is not a valid bmp file !!!\n");
        return e_failure;
    }

    return e_success;
}

/* Check capacity of the source image
 * Inputs: encInfo - Struture with encoding details
 * Output: Status denoting e_success or e_failure
 */
Status check_capacity(EncodeInfo *encInfo){
    int required_capacity = MAGIC_STRING_SIZE + SECRET_FILE_EXT_SIZE + SECRET_FILE_SIZE;

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    required_capacity += encInfo->size_secret_file*8;
    
    required_capacity += encInfo->extn_size;

    if(encInfo->image_capacity < required_capacity){
        fprintf(stderr, "\n!!! The image doesn't have enough capacity to hold the message !!!\nRequired capacity = %ld\nAvailable capacity = %ld",required_capacity,encInfo->image_capacity);
        return e_failure;
    }

    return e_success;
}

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* Get size of secret message file
 * Inputs: file pointer to the secret message file
 * Output: size of secret message file
 */
uint get_file_size(FILE *fptr){
    fseek(fptr,0,SEEK_END);
    return ftell(fptr);
}

/* Copy bmp image header 
 * Inputs: fptr_src_image - pointer to source image,
 * fptr_dest_image = pointer to destination image
 * Output: Status denoting e_success or e_failure
 */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image){

    char buffer[BMP_HEADER_SIZE]; // Buffer to hold header data

    rewind(fptr_src_image); // Set the file pointer to beginning of source image

    fread(buffer,BMP_HEADER_SIZE,1,fptr_src_image);

    if(ferror(fptr_src_image)){
        perror("Read error");
        return e_failure;
    }

    rewind(fptr_dest_image); // Set the file pointer to beginning of destination image

    fwrite(buffer,BMP_HEADER_SIZE,1,fptr_dest_image);

    if(ferror(fptr_dest_image)){
        perror("Write error");
        return e_failure;
    }

    return e_success;
}

/* Encode magic string to stego image
 * Inputs: magic_string, 
 * encInfo - encoding info structure
 * Output: Status denoting e_success or e_failure
 */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo){

    // Encode the first character of magic string
    if(e_failure == encode_byte_to_lsb(magic_string[0],encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    // Encode second character of magic string
    if(e_failure == encode_byte_to_lsb(magic_string[1],encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Encode secret file extenstion size 
 * Inputs: size - size to be encoded,
 * encInfo - encoding info structure
 * Output: Status denoting e_success or e_failure
 */
Status encode_secret_file_extn_size(EncodeInfo *encInfo){
    if(e_failure == encode_int_to_lsb(encInfo->extn_size,encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Encode secret file extenstion 
 * Inputs: file_extn - extension to be encoded,
 * encInfo - encoding info structure
 * Output: Status denoting e_success or e_failure
 */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo){
    for(int i = 0;i < encInfo->extn_size;i++){
        if(e_failure == encode_byte_to_lsb(file_extn[i],encInfo->fptr_src_image,encInfo->fptr_stego_image)){
            return e_failure;
        }
    }

    return e_success;
}

/* Encode secret file size 
 * Inputs: file_size - secret file size,
 * encInfo - encoding info structure
 * Output: Status denoting e_success or e_failure
 */
Status encode_secret_file_size(EncodeInfo *encInfo){
    if(e_failure == encode_int_to_lsb(encInfo->size_secret_file,encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Encode secret file data
 * Inputs: encInfo - encoding info structure
 * Output: Status denoting e_success or e_failure
 */
Status encode_secret_file_data(EncodeInfo *encInfo){
    char data;

    for(int i=0;i<encInfo->size_secret_file;i++){
        fread(&data,1,1,encInfo->fptr_secret);

        if(ferror(encInfo->fptr_secret)){
            perror("Read error");
            return e_failure;
        }

        if(e_failure == encode_byte_to_lsb(data,encInfo->fptr_src_image,encInfo->fptr_stego_image)){
            return e_failure;
        }
    }

    return e_success;
}

/* Copy remaining image bytes from src to stego image after encoding 
 * fptr_src_image - file pointer to source image
 * fptr_stego_image - file pointer to stego image
 * Output: Status denoting e_success or e_failure
 */
Status copy_remaining_img_data(FILE *fptr_src_image, FILE *fptr_dest_image){
    char data;

    while(fread(&data,1,1,fptr_src_image)){

        if(ferror(fptr_src_image)){
            perror("Read error");
            return e_failure;
        }

        fwrite(&data,1,1,fptr_dest_image);

        if(ferror(fptr_dest_image)){
            perror("Write error");
            return e_failure;
        }

    }
}

/* Close all opened files
 * Inputs: encInfo - encoding info structure
 */
void close_files(EncodeInfo *encInfo){
    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
}

/* Int encoding function
 * Inputs: data to be encoded,
 * fptr_src_image - file pointer to source image
 * fptr_stego_image - file pointer to stego image
 * Output: Status denoting e_success or e_failure
 */
Status encode_int_to_lsb(int data, FILE *fptr_src_image, FILE *fptr_stego_image){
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