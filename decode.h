#ifndef DECODE_H
#define DECODE_H

#include "types.h" // Contains user defined types

/* 
 * Structure to store information required for
 * encoding secret file to source Image
 * Info about output and intermediate data is
 * also stored
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 5

typedef struct decodeInfo
{
    /*Stego image info*/
    char *stego_image_fname;
    FILE *fptr_stego_image;
    int extn_size;
    char extn[5];
    long int secret_file_size;
    
    
    /* Output File Info */
    char output_fname[256];
    FILE *fptr_output_file;


} DecodeInfo;


/* Decoding function prototype */


/* Read and validate Encode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the encoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_files_decode(DecodeInfo *decInfo);

/* Skip bmp image header */
Status skip_bmp_header(FILE *fptr_stego_image);

/* Decode Magic String */
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo);

/*Decode output file extn size*/
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

/*Decode outputfile extension*/
Status decode_secret_file_extn(DecodeInfo *decodeInfo);

/*Decode output file size*/
Status decode_secret_file_size(DecodeInfo *decodeInfo);

/*Creates the output file by using decoded extension*/
Status open_output_file(DecodeInfo *decInfo);

/* Decode output file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode a byte into LSB of image data array */
Status decode_byte_from_lsb(char *data, char *image_buffer);

/*Decode a size into lsb of image data array*/
Status decode_size_from_lsb(int *size, char *image_buffer);

#endif
