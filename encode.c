#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
static const char *get_file_extension(const char *fname)
{
    if (fname == NULL)
        return NULL;
    return strrchr(fname, '.');
}

static void close_encode_files(EncodeInfo *encInfo)
{
    if (encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }
    if (encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }
    if (encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width = 0, height = 0;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    if (fread(&width, sizeof(uint), 1, fptr_image) != 1)
        return 0;
    printf("[width = %u]", width);

    // Read the height (an int)
    if (fread(&height, sizeof(uint), 1, fptr_image) != 1)
        return 0;
    printf("[height = %u]", height);

    // Return image capacity
    return width * height * 3;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen"); // if error is generated system call to print error
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        close_encode_files(encInfo);
        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb+");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        close_encode_files(encInfo);
        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    const char *src_ext = get_file_extension(argv[2]);
    if (src_ext != NULL && strcmp(src_ext, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2]; // if valid extension storing it to structure
    }
    else
    {
        printf("ERROR : Source image file should be a .bmp file\n");
        return e_failure;
    }

    const char *secret_ext = (argv[3] != NULL) ? get_file_extension(argv[3]) : NULL;
    const char *allowed_ext[] = {".txt", ".sh", ".c"};
    int valid_secret = 0;
    if (secret_ext != NULL)
    {
        for (size_t i = 0; i < sizeof(allowed_ext) / sizeof(allowed_ext[0]); i++)
        {
            if (strcmp(secret_ext, allowed_ext[i]) == 0)
            {
                encInfo->secret_fname = argv[3];
                snprintf(encInfo->extn_secret_file, MAX_FILE_SUFFIX, "%s", secret_ext);
                printf("[%s]", encInfo->extn_secret_file);
                valid_secret = 1;
                break;
            }
        }
    }
    if (!valid_secret)
    {
        printf("ERROR : Secret file should be a .txt/.c/.sh file\n");
        return e_failure;
    }

    // Check whether user has passed the output file or not
    if (argv[4] != NULL) // user entered output file name
    {
        const char *out_ext = get_file_extension(argv[4]);
        if (out_ext != NULL && strcmp(out_ext, ".bmp") == 0)
            encInfo->stego_image_fname = argv[4]; // if valid extension storing it to structure
        else
        {
            printf("ERROR : output file should be a .bmp file\n");
            return e_failure;
        }
    }
    else
    {
        // if user didn't give output file system stores default output file in structure
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success; // all file extension valid, return success
}

// get size of secret file
uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END); // bring fptr to the start position of file
    return ftell(fptr);       // return the current file position, gives size of secret file
}

// checks the capacity of image
Status check_capacity(EncodeInfo *encInfo)
{
    // get img size first to check capacity
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); // stores size of .bmp img to image_capacity

    // gets the size of secret file using get_file_size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret); //

    // header + magic str 2 + secret ext_size 4 + secret ext 4 + secret file size 4 + secret file data
    if (encInfo->size_secret_file >= 0 &&
        (unsigned long)encInfo->image_capacity >= (54UL + (2UL + 4UL + 4UL + 4UL + (unsigned long)encInfo->size_secret_file) * 8UL))
        return e_success;
    else
    {
        printf("ERROR : Source image does not have enough capacity to hold secret data\n");
        return e_failure;
    }
}

// Copies header data RGB of src img(beautiful.bmp) to  output img(stego.bmp)
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char header[54];                                   // string to store headeer data after reading
    fseek(fptr_src_image, 0, SEEK_SET);                // bring file pointer to start of file
    fread(header, sizeof(char), 54, fptr_src_image);   // reads 54 bytes(header data) from  src img
    fwrite(header, sizeof(char), 54, fptr_dest_image); // writes reads data to output img
    return e_success;
}

// Does the actual encoding of data char by char
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned mask = 1 << 7;
    // to encode the data at lbs of image buffer data
    for (int i = 0; i < 8; i++)
    {
        image_buffer[i] = ((image_buffer[i] & 0xFE) | ((data & mask) >> (7 - i)));
        mask = mask >> 1;
    }
    return e_success;
}

Status encode_data_to_image(const char *data, int size, EncodeInfo *encInfo)
{
    // Take a char from data and fetch 8 bytes from RGB from drc img t0 encode
    for (int i = 0; i < size; i++)
    {
        // read 8 bytes from RGB from source image to image_data
        fread(encInfo->image_data, 8, sizeof(char), encInfo->fptr_src_image);
        encode_byte_to_lsb(data[i], encInfo->image_data);                        // does the real encoding of data
        fwrite(encInfo->image_data, 8, sizeof(char), encInfo->fptr_stego_image); // write the encoded datat to stego.bmp
    }
    return e_success;
}
Status encode_magic_string(const char *magic_str, EncodeInfo *encInfo)
{
    // every character encoding needs to call encode_data_to_image
    return encode_data_to_image(magic_str, (int)strlen(magic_str), encInfo); // it encodes data to the image and return e_success
}

Status encode_size_to_lsb(char *image_buffer, int size)
{
    for (int i = 0; i < 32; i++)
    {
        if (size & (1 << (31 - i))) // checks bit is 1 or 0
            image_buffer[i] = image_buffer[i] | 1; // sets lsb bit of img_buffer[i]
        else
            image_buffer[i] = image_buffer[i] & ~1; // clears lsb bit of img_buffer[i]
    }
    return e_success;
}

Status encode_secret_file_extn_size(int size, FILE *fptr_src, FILE *fptr_stego)
{
    // to encode size of 4 bytes integer 32 bytes of rgb are required
    char rgb[32];
    fread(rgb, 32, sizeof(char), fptr_src);
    encode_size_to_lsb(rgb, size);
    fwrite(rgb, 32, sizeof(char), fptr_stego);
    return e_success;
}

// Encodes the secret file extension
Status encode_secret_file_extn(EncodeInfo *encInfo)
{
    char image_buffer[8];
    for(size_t i=0;i<strlen(encInfo->extn_secret_file);i++)    //loop runs upto length of extn  
    {
        if (fread(image_buffer,1,8,encInfo->fptr_src_image) != 8)
            return e_failure;
        encode_byte_to_lsb(encInfo->extn_secret_file[i],image_buffer); //encodes extn char by char
        fwrite(image_buffer,1,8,encInfo->fptr_stego_image);    
    }
    return e_success;
}

// Encodes size of secret file
Status encode_secret_file_size(long int size, EncodeInfo *encInfo)
{
    // to encode size of 4 bytes integer 32 bytes of rgb are required
    char rgb[32];
    fread(rgb, 32, sizeof(char), encInfo->fptr_src_image);
    encode_size_to_lsb(rgb, size);
    fwrite(rgb, 32, sizeof(char), encInfo->fptr_stego_image);
    return e_success;
}

// Encodes secret file data to setgo.bmp
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    // bring file ptr to 0th position
    fseek(encInfo->fptr_secret, 0, SEEK_SET);
    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(&ch, 1, sizeof(char), encInfo->fptr_secret);
        fread(encInfo->image_data, sizeof(char), 8, encInfo->fptr_src_image); // reads 8 bytes from rgb
        encode_byte_to_lsb(ch, encInfo->image_data);
        fwrite(encInfo->image_data, 8, sizeof(char), encInfo->fptr_stego_image);
    }
    return e_success;
}

// Copies the reaming data of beautiful.bmp file to output bmp file
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_stego)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        fwrite(&ch, 1, 1, fptr_stego);
    }
    return e_success;
}

// All the rest of encoding functions will be called here
Status do_encoding(EncodeInfo *encInfo)
{
    printf(">>Opening Required files....");
    if (open_files(encInfo) == e_success) 
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        return e_failure;
    }

    printf(">>Checking Image Capacity....");
    if (check_capacity(encInfo) == e_success)
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    
    printf(">>Copiying BMP header to output file....");
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success) 
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Encoding Magic String....");
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
        printf("[Done]\n");
    else 
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Encoding secret file Extension Size....");
    if (encode_secret_file_extn_size((int)strlen(encInfo->extn_secret_file), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Encoding secret file Extension....");
    if (encode_secret_file_extn(encInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Encoding secret File Size....");
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
        printf("[Done]\n");
    else
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Encoding Secret Data....");
    if (encode_secret_file_data(encInfo) == e_success)
        printf("[Data]\n");
    else
    {
        printf("[Failed]\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    printf(">>Copying Remaining image data to output file....");
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
        printf("[Done]\n");
    else
    {
        printf("Failed toncopy remaining image data\n");
        close_encode_files(encInfo);
        return e_failure;
    }

    close_encode_files(encInfo);
    return e_success;
}