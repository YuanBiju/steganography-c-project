#include <stdio.h>
#include "encode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo;
    OperationType operation_type = e_unsupported;

    if(argc<2){
        printf("Invalid format, follow the below format:\n");
        printf("For encoding: ./a.out -e [src.bmp] [secret.txt] <out.bmp>\n");
        printf("For decoding : ./a.out -d [out.bmp]  <out.txt>\n");

        return 0;
    }

    operation_type = check_operation_type(argv);

    if(e_encode == operation_type){
        if(argc < 4){
            printf("Invalid format, follow the below format:\n");
            printf("For encoding: ./a.out -e [src.bmp] [secret.txt] <out.bmp>\n");
            return 0;
        }
        
        if(e_failure == read_and_validate_encode_args(argc, argv,&encInfo)){
            return 0;
        }

        if(e_failure == do_encoding(&encInfo)){
            return 0;
        }
    }
    else if(e_decode == operation_type){
        if(argc < 3){
            printf("Invalid format, follow the below format:\n");
            printf("For decoding : ./a.out -d [out.bmp]  <out.txt>\n");
        }

        if(e_failure == read_and_validate_decode_args(argc, argv, &encInfo)){
            return 0;
        }

        if(e_failure == do_decoding(&encInfo)){
            close_files(&encInfo);
            return 0;
        }
    }
    else{
        printf("Invalid format, follow the below format:\n");
        printf("For encoding: ./a.out -e [src.bmp] [secret.txt] <out.bmp>\n");
        printf("For decoding : ./a.out -d [out.bmp]  <out.txt>\n");
    }

    return 0;
}
