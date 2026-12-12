/*
===============================================================================
                        Project 2: Steganography
===============================================================================

Project Name : Image Steganography using LSB

Description:
    This project implements Image Steganography in C using the Least Significant Bit (LSB) encoding technique. 
    The application hides a secret file inside a BMP image without making noticeable changes to the image.
    The hidden data can later be extracted from the stego image using the decoding module.

Features:
    - Multi-Format Secret File Support : Supports .txt, .c, and .sh files as secret files.
    - LSB-Based Data Embedding : Uses Least Significant Bit (LSB) substitution technique for secure data hiding.
    - Stores and retrieves: Magic String (Authentication), Secret File Extension Size, Secret File Extension, Secret File Size, Secret File Data
    - Image Capacity Validation : Verifies image capacity before encoding to prevent data loss.
    - Stego Image Generation : Generates a stego BMP image containing the hidden information.
    - Secret Data Extraction : Decodes and reconstructs the original secret file from the stego image.

Usage:
    - For Encoding : ./a.out -e source.bmp secret.txt stego.bmp
    - Decoding : ./a.out -d stego.bmp output

Start Date : 28/09/2026
End Date : 14/10/2026

Author : Preeti Maile

=================================================================================================
*/


#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

int main(int argc, char *argv[])
{
    if (argc < 3)
    {
        printf("Invalid Input\n"); // prompting error to user
        printf("--------------------Usage-----------------------------\n");
        printf("For encoding : ./a.out -e source.bmp secret.txt stego.bmp\n");
        printf("For decoding : ./a.out -d stego.bmp output.txt\n");
        printf("-------------------------------------------------------\n");
        return 0;
    }
    // Checks the type of operation to be performed
    if (check_operation_type(argv) == e_encode) // if check_operation function return e_encode proceed to encoding
    {
        EncodeInfo encInfo;
        printf("----Selected Encoding----\n");

        // Read and validates encode args for encoding
        printf("Read & validate arguements....");
        if (read_and_validate_encode_args(argv, &encInfo) == e_success) // if return e_success start to do encoding
        {
            printf("[Done]\n");
            if (do_encoding(&encInfo) == e_success)
            {
                printf("----Enconded Secret Data to file [%s]----\n",encInfo.stego_image_fname);
            }
        }

        else
        { // if args are not valid stop execution
            printf("[Failed]\n");
            return 0;
        }
    }

    else if (check_operation_type(argv) == e_decode) // if check_operation function return e_decode proceed to decoding
    {   
        DecodeInfo decInfo;         //varaible creation of structure
        printf("----Selected Decoding----\n");

        // Read and validates decode args for decoding
        printf("Read & Validate arguments....");
        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("[Done]\n");
            //does the deconding
            if (do_decoding(&decInfo) == e_success)
            {
                printf("----Decoded Secret Data to file [%s]----\n",decInfo.output_fname);
            }
        }
        else         // if args are not valid stop execution
        {
            printf("[Failed]\n");
            return e_failure;
        }
    }

    else // if check_operation function return e_unsupported stops execution
    {
        printf("Unsupported operation\n"); // prompting error to user
        printf("--------------------Usage-----------------------------\n");
        printf("For encoding : ./a.out -e source.bmp secret.txt stego.bmp\n");
        printf("For decoding : ./a.out -d stego.bmp output.txt\n");
        printf("-------------------------------------------------------\n");
    }

    return 0;
}


// it checks the operation type entered by user ans whether it's valid or not
OperationType check_operation_type(char *argv[])
{
    if (!strcmp(argv[1], "-e")) // if user entered -e
        return e_encode;        // return e_encode means encoding

    else if (!strcmp(argv[1], "-d")) // if user entered -d means decoding is selected
        return e_decode;

    else
        return e_unsupported; // if operation tyhpe if other than -e -d the operation is unsupported
}
