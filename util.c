#include "util.h"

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

/* Check if bmp file contains "BM" string
 * Inputs: decInfo - decode info structure
 * Return Value: e_success or e_failure
 */
Status check_bmp_for_bm(FILE *fptr_bmp){
    char valid_str[2];

    rewind(fptr_bmp);

    // Read the first two bytes of the input source file
    fread(valid_str,2,1,fptr_bmp);

    if(ferror(fptr_bmp)){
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
    // printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    // printf("height = %u\n", height);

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