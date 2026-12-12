#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

static void close_decode_files(DecodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }
    if (decInfo->fptr_output_file != NULL)
    {
        fclose(decInfo->fptr_output_file);
        decInfo->fptr_output_file = NULL;
    }
}

// opens all the requires files is required mode
Status open_files_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output_file = NULL;

    // output(stego) Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");

    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen"); // if error is generated system call to print error
        fprintf(stderr, "ERROR: Unable to open source  file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

// read and validate the arguements
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    const char *stego_ext = (argv[2] != NULL) ? strrchr(argv[2], '.') : NULL;
    if (stego_ext != NULL && strcmp(stego_ext, ".bmp") == 0) // checks argv[2] has arg with extension .bmp
    {
        decInfo->stego_image_fname = argv[2]; // storing user input to stego_fname
    }
    else // if condition fails prompt error and stop execution
    {
        printf("[Failed]\n");
        return e_failure;
    }

    // this checks whether user has entered output file name or not
    if (argv[3] != NULL)
    {
        const char *dot = strrchr(argv[3], '.');
        size_t base_len = (dot != NULL) ? (size_t)(dot - argv[3]) : strlen(argv[3]);
        if (base_len == 0 || base_len >= sizeof(decInfo->output_fname) - MAX_FILE_SUFFIX - 1)
        {
            printf("[Failed]\n");
            return e_failure;
        }
        memcpy(decInfo->output_fname, argv[3], base_len);
        decInfo->output_fname[base_len] = '\0';
    }
    // if user has not entered output file name
    else
        snprintf(decInfo->output_fname, sizeof(decInfo->output_fname), "output"); // system stores name of output file

    printf("file::%s\n",decInfo->output_fname);
    return e_success; // after all files are validated return success
}

// skip bmp header by bringing file pointer to 55th position
Status skip_bmp_header(FILE *fptr_stego_image)
{
    fseek(fptr_stego_image, 54, SEEK_SET);          //moving stego file's pointer to 55th position
    return e_success;
}

// Decodes magic string and store to output file
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo)
{
    int i;
    char img_data[8];           // stores read bytes from image
    char found_magic_string[5]; // stores decoded magic string

    // decodes the magic string
    for (i = 0; i < (int)strlen(magic_string); i++)
    {
        if (fread(img_data, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
            return e_failure;
        // decodes single byte from lsb
        decode_byte_from_lsb(&(found_magic_string[i]), img_data);
    }
    found_magic_string[i] = '\0'; // adding null char at the end of decode magic string

    printf("[%s]", found_magic_string);
    // comparing optained string with encoded magic string
    if (strcmp(found_magic_string, magic_string) == 0)
        return e_success;
    else
        return e_failure;
}

// Decodes the extension size of secret file
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    // size is of int datatype and to decode(fecth) 4 bytes  we need 4*8 i.e 32 bytes from image
    char image_data[32];
    int temp = 0;
    fread(image_data, 32, sizeof(char), decInfo->fptr_stego_image); // reads 32 bytes from encoded image

    // for(int i=0;i<32;i++)
    //     printf()
    if (decode_size_from_lsb(&temp, image_data) == e_success) // if it return succes storing size to vairable of decInfo
    {
        decInfo->extn_size = temp;
        printf("[%d]", decInfo->extn_size);
        return e_success;
    }
    else // if fiales to decode size returning failure
        return e_failure;
}

// Decodes extension of secret file
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    if (decInfo->extn_size <= 0 || decInfo->extn_size > MAX_FILE_SUFFIX)
        return e_failure;

    char image_data[8], temp;
    int i;
    for (i = 0; i < decInfo->extn_size; i++)            //running loop for extn_size times
    {
        if (fread(image_data, sizeof(char), 8, decInfo->fptr_stego_image) != 8)
            return e_failure;
        if (decode_byte_from_lsb(&temp, image_data) == e_success)               //decoding extesnion char by char
            decInfo->extn[i] = temp;                                            //storing decoded char to extn (char arr)
        else
            return e_failure;
    }
    decInfo->extn[i] = '\0';                    // terminating extn by adding null
    printf("[%s]", decInfo->extn);              //prints extension
    return e_success;
}

// Decodes size of secret file i.e size of entotre secret data
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    // size is of int type so 4*8 = 32 bytes
    char image_data[32];
    int temp = 0;
    if (fread(image_data, 1, 32, decInfo->fptr_stego_image) != 32)
        return e_failure;
    if (decode_size_from_lsb(&temp, image_data) == e_success && temp >= 0)   //decodes size of file
    {
        decInfo->secret_file_size = temp;                       //store file size to secret_file_size
        printf("[%d]", temp);                                   //prints size of file
        return e_success;
    }
    return e_failure;
}

// cretes output file with decoded extension and open it in required mode
Status open_output_file(DecodeInfo *decInfo)
{
    // concatenates output filename with decoded file extension safely
    size_t cur_len = strlen(decInfo->output_fname);
    size_t ext_len = strlen(decInfo->extn);
    if (cur_len + ext_len >= sizeof(decInfo->output_fname))
        return e_failure;
    strcat(decInfo->output_fname, decInfo->extn);

    // opening output file in binary write mode
    decInfo->fptr_output_file = fopen(decInfo->output_fname, "wb+");
    if (decInfo->fptr_output_file == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open output file %s\n", decInfo->output_fname);
        return e_failure;
    }
    fseek(decInfo->fptr_output_file, 0, SEEK_SET);          //setting ptr to beginning of file
    printf("[%s]", decInfo->output_fname);
    return e_success;
}

//Decodes the secret data from encoded image
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char image_data[8];
    char temp;
    for(int i=0; i<decInfo->secret_file_size; i++)      //run loop for secret_file_size times
    {
        fread(image_data, 8, 1, decInfo->fptr_stego_image);
        if(decode_byte_from_lsb(&temp, image_data) != e_success)    //decodes 1 byte of secret msg
            return e_failure;
        fwrite(&temp, 1, 1, decInfo->fptr_output_file);             //writes decode byte to file
    }
    return e_success;
}
// decodes 1 byte of data from encoded image
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    char temp = 0;
    //fetching lsb from each byte of encoded image
    for (int i = 0; i < 8; i++)
    {
        if (image_buffer[i] & 1)
            temp = temp | (1 << (7 - i));   //data is encode from msb to lsb,shifting to right by i times 
    }
    *data = temp;
    return e_success;
}

// decodes the size i.e int of 4 bytes
Status decode_size_from_lsb(int *size, char *image_buffer)
{
    *size = 0;
    for (int i = 0; i < 32; i++)
    {
        if (image_buffer[i] & 1)
            *size |= (1 << (31 - i));
        else
            *size = *size & (~(1 << (31 - i)));
    }
    return e_success;
}

// Does all decoding calls all other required functions
Status do_decoding(DecodeInfo *decInfo)
{
    printf(">>Opening Required Files....");
    if (open_files_decode(decInfo) == e_success) 
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        return e_failure;
    }

    // skips BMP header as no changes are made to header
    printf(">>Skipping Header....");
    if ((skip_bmp_header(decInfo->fptr_stego_image)) == e_success) 
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Deocoding Magic String....");
    if (decode_magic_string(MAGIC_STRING, decInfo) == e_success)
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Decoding Extension Size....");
    if (decode_secret_file_extn_size(decInfo) == e_success)
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Deconding Extension of secret file ....");
    if (decode_secret_file_extn(decInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Decoding Secret file Size....");
    if (decode_secret_file_size(decInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Opening output file....");
    if (open_output_file(decInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf(">>Decoding Secret data....");
    if(decode_secret_file_data(decInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_decode_files(decInfo);
        return e_failure;
    }
    close_decode_files(decInfo);
    return e_success;
}