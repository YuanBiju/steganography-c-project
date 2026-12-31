#include "decode.h"

/* Function Definitions */

/* Validate the arguments, validate both bmp and text file
 * Inputs: argc - argument count,
 * argv - arguments
 * decInfo - decode info structure
 * Return: Status denoting e_success or e_failure
 */
Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo){
    char *sptr = NULL;
    char *c_ptr = NULL;

    // Validate if source image has .bmp extension
    if(((sptr = strstr(argv[2],".bmp"))  != NULL) && (*(sptr+4) == '\0')){
        decInfo->stego_image_fname = argv[2];
    }
    else{
        fprintf(stderr, "\n!!!Third argument should be a .bmp file!!!\n");
        return e_failure;
    }

    if(argc == 4){
        // Validate if secret message file has .txt extension
        if(((c_ptr = strrchr(argv[3],'.')) != NULL) && (*(++c_ptr) != '\0')){
            decInfo->secret_fname = argv[3];

            // Store the extension string
            strncpy(decInfo->extn_secret_file,c_ptr,MAX_FILE_SUFFIX);

            // Store the extension size
            decInfo->extn_size = strnlen(decInfo->extn_secret_file,MAX_FILE_SUFFIX);
        }
        else{
            fprintf(stderr, "\n!!!Fourth argument should be a text file!!!\n");
            return e_failure;
        }
    }
    else{
        decInfo->secret_fname = "out.txt";
    }
    
    return e_success;
}

/* Perform decoding of bmp file and extract secret message 
 * Inputs: decInfo - decode info structure,
 * Return: Status denoting e_success or e_failure
 */
Status do_decoding(DecodeInfo *decInfo){
    if(e_failure == decode_open_files(decInfo)){
        return e_failure;
    }

    if(e_failure == check_bmp_for_bm(decInfo->fptr_stego_image)){
        return e_failure;
    }

    if(e_failure == decode_check_image_for_magic_string(decInfo->fptr_stego_image)){
        return e_failure;
    }

    if(e_failure == decode_secret_file_extension_size(decInfo)){
        return e_failure;
    }

    if(e_failure == decode_secret_file_extension(decInfo)){
        return e_failure;
    }

    if(e_failure == decode_secret_file_size(decInfo)){
        return e_failure;
    }

    if(e_failure == decode_secret_file_data(decInfo)){
        return e_failure;
    }

    decode_close_files(decInfo);

    return e_success;
}

/* Get File pointers for i/p and o/p files 
 * Inputs: decInfo - decode info structure,
 * Return: Status denoting e_success or e_failure
 */
Status decode_open_files(DecodeInfo *decInfo){
    // Stego image
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname,"r");

    if(decInfo->fptr_stego_image == NULL){
        perror("fopen");
        fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", decInfo->stego_image_fname);
        return e_failure;
    }

    // Secret file
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "w");

    if (decInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "\n!!! ERROR: Unable to open file %s !!!\n", decInfo->secret_fname);
    	return e_failure;
    }

    return e_success;
}

/* Validate magic string in stego image 
 * Inputs: fptr_image - pointer to stego image,
 * Return: Status denoting e_success or e_failure
 */
Status decode_check_image_for_magic_string(FILE *fptr_image){

    char magic_str[2];

    fseek(fptr_image,BMP_HEADER_SIZE,SEEK_SET);

    if(e_failure == decode_byte_from_lsb(&magic_str[0],fptr_image)){
        return e_failure;
    }

    if(e_failure == decode_byte_from_lsb(&magic_str[1],fptr_image)){
        return e_failure;
    }

    if(strncmp(magic_str,MAGIC_STRING,2)){
        fprintf(stderr, "\n!!! ERROR: Magic string doesn't match !!!\n");
        return e_failure;
    }

    return e_success;
}

/* Decode Secret file extension size
 * decInfo: decode info struct
 * Return: Status denoting e_success or e_failure
 */
Status decode_secret_file_extension_size(DecodeInfo *decInfo){
    if(e_failure == decode_int_from_lsb(&decInfo->extn_size,decInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Decode secret file extension
 * Inputs: decInfo - decode info struct
 * Return: Status denoting e_success or e_failure
 */
Status decode_secret_file_extension(DecodeInfo *decInfo){

    for(int i = 0;i < decInfo->extn_size;i++){
        if(e_failure == decode_byte_from_lsb(&decInfo->extn_secret_file[i],decInfo->fptr_stego_image)){
            return e_failure;
        }
    }

    return e_success;
}

/* Decode the secret file size
 * Inputs: decInfo - decode info struct
 * Return: Status denoting e_success or e_failure
 */
Status decode_secret_file_size(DecodeInfo *decInfo){
    if(e_failure == decode_int_from_lsb(&decInfo->size_secret_file,decInfo->fptr_stego_image)){
        return e_failure;
    }

    return e_success;
}

/* Decode secret file data
 * Inputs: decInfo - decode info struct
 * Return: Status denoting e_success or e_failure
 */
Status decode_secret_file_data(DecodeInfo *decInfo){
    char data=0;

    for(int i = 0;i < decInfo->size_secret_file;i++){
        if(e_failure == decode_byte_from_lsb(&data,decInfo->fptr_stego_image)){
            return e_failure;
        }

        fwrite(&data,1,1,decInfo->fptr_secret);

        if(ferror(decInfo->fptr_secret)){
            perror("Write error");
            return e_failure;
        }
    }

    return e_success;
}

/* Close all opened files
 * Inputs: decInfo - decode info structure,
 */
void decode_close_files(DecodeInfo *decInfo){
    fclose(decInfo->fptr_secret);
    fclose(decInfo->fptr_stego_image);
}

/* Int decoding function
 * Inputs: buffer to store decoded int,
 * fptr_stego_image - file pointer to stego image
 * Return: Status denoting e_success or e_failure
 */ 
Status decode_int_from_lsb(int *data,FILE *fptr_stego_image){
    char decode_buffer[INT_SIZE_IN_BITS];

    // Read 8 bytes of data
    fread(decode_buffer,INT_SIZE_IN_BITS,1,fptr_stego_image);

    if(ferror(fptr_stego_image)){
        perror("Read error");
        return e_failure;
    }

    for(int i = INT_SIZE_IN_BITS-1;i >= 0;i--){
        if(decode_buffer[31-i]&1){
            *data |= (1U<<i);
        }
        else{
            *data &= ~(1U<<i);
        }
    }

    return e_success;
}

/* Byte decoding function
 * Inputs: buffer to store decoded byte,
 * fptr_stego_image - file pointer to stego image
 * Return: Status denoting e_success or e_failure
 */
Status decode_byte_from_lsb(char *data, FILE *fptr_stego_image){

    char decode_buffer[BYTE_SIZE_IN_BITS];

    // Read 8 bytes of data
    fread(decode_buffer,BYTE_SIZE_IN_BITS,1,fptr_stego_image);

    if(ferror(fptr_stego_image)){
        perror("Read error");
        return e_failure;
    }

    for(int i = BYTE_SIZE_IN_BITS-1;i >= 0;i--){
        if(decode_buffer[7-i]&1){
            *data |= (1<<i);
        }
        else{
            *data &= ~(1<<i);
        }
    }

    return e_success;
}