#ifndef COMMON_H
#define COMMON_H

/* Magic string to identify whether stegged or not */
#define MAGIC_STRING "#*"

#define BMP_VALID_STR "BM"

#define MAX_SECRET_BUF_SIZE     1
#define MAX_IMAGE_BUF_SIZE      (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX         4

#define BMP_HEADER_SIZE         54
#define MAGIC_STRING_SIZE       16
#define SECRET_FILE_EXT_SIZE    32
#define SECRET_FILE_SIZE        32

#define BYTE_SIZE_IN_BITS       8
#define INT_SIZE_IN_BITS        32  

/* common function prototype */

#endif
