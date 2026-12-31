#include "encode.h"

/* Function Definitions */

/* Validate the encoding arguments
 * Inputs: arguments passed from command line, 
 * structure containing encoding information
 * Output: validation status, e_success or e_failure
 */
Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo){
    char *sptr = NULL;
    char *cptr = NULL;

    // Validate if source image has .bmp extension
    if(((sptr = strstr(argv[2],".bmp"))  != NULL) && (*(sptr+4) == '\0')){
        encInfo->src_image_fname = argv[2];
    }
    else{
        fprintf(stderr, "\n!!!Third argument should be a .bmp file!!!\n");
        return e_failure;
    }

    // Validate if secret message file has .txt extension
    if(((cptr = strrchr(argv[3],'.')) != NULL) && (*(++cptr) != '\0')){
        encInfo->secret_fname = argv[3];

        // Store the extension string
        strncpy(encInfo->extn_secret_file,cptr,MAX_FILE_SUFFIX);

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
    if(e_failure == encode_open_files(encInfo)){
        return e_failure;
    }

    if(e_failure == check_bmp_for_bm(encInfo->fptr_src_image)){
        return e_failure;
    }

    if(e_failure == encode_check_capacity(encInfo)){
        return e_failure;
    }
    
    if(e_failure == encode_copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)){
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

    if(e_failure == encode_copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)){
        return e_failure;
    }

    encode_close_files(encInfo);

    return e_success;
}

/* Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status encode_open_files(EncodeInfo *encInfo)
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

/* Check capacity of the source image
 * Inputs: encInfo - Struture with encoding details
 * Output: Status denoting e_success or e_failure
 */
Status encode_check_capacity(EncodeInfo *encInfo){
    uint required_capacity = MAGIC_STRING_SIZE + SECRET_FILE_EXT_SIZE + SECRET_FILE_SIZE;

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    required_capacity += encInfo->size_secret_file*8;
    
    required_capacity += encInfo->extn_size;

    if(encInfo->image_capacity < required_capacity){
        fprintf(stderr, "\n!!! The image doesn't have enough capacity to hold the message !!!\nRequired capacity = %u\nAvailable capacity = %u",required_capacity,encInfo->image_capacity);
        return e_failure;
    }

    return e_success;
}

/* Copy bmp image header 
 * Inputs: fptr_src_image - pointer to source image,
 * fptr_dest_image = pointer to destination image
 * Output: Status denoting e_success or e_failure
 */
Status encode_copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image){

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

    rewind(encInfo->fptr_secret);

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
Status encode_copy_remaining_img_data(FILE *fptr_src_image, FILE *fptr_dest_image){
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

    return e_success;
}

/* Close all opened files
 * Inputs: encInfo - encoding info structure
 */
void encode_close_files(EncodeInfo *encInfo){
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

/* Byte encoding function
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