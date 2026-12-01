#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

//decode secret data from encoded image and store it in an output file
Status decode_data_from_image(DecodeInfo *decInfo)
{

    //validating the decoded secret file size
    if(decInfo -> size_secret_file < 0)
    {
        return e_failure;
    }

    //allocate a memory dynamically to store the secret data 
    char *data = malloc(decInfo -> size_secret_file + 1);
    //check if the memory allocation is successful
    if(data == NULL)
    {
        printf("Memory allocation failed\n");
        return e_failure;
    }
    //decode the secret data and store it into the memory allocated dynamically
    decode_string_from_image(decInfo -> fptr_stego_image, decInfo -> size_secret_file, data);

    //writing the decoded data into the output file
    fwrite(data, 1, decInfo -> size_secret_file, decInfo -> fptr_out);
    //free the dynamically allocated memory
    free(data);

    return e_success;
}

//decode the size of secret file from encoded image
Status decode_size_of_data(FILE *fptr_stego_image, long *size_secret_file)
{
    //store decoded secret file size in a variable
    *size_secret_file = decode_int_from_image(fptr_stego_image);
    return e_success;
}

//decoding the secret file extension
Status decode_extn(DecodeInfo *decInfo, int size_extn)
{
    decode_string_from_image(decInfo -> fptr_stego_image, size_extn, extn);
   
    //store the secret file extension 
    strcpy(decInfo -> extn_secret_file, extn);

    //concatenating the secret file extension and the secret file name
    strcat(decInfo -> file_name, decInfo -> extn_secret_file);
   
    //store the complete output file name
    decInfo -> out_fname = decInfo -> file_name;
    
    //opening the output file in write mode
    decInfo -> fptr_out = fopen(decInfo -> out_fname, "w");
    
    //check if file opening successfull or not
    if(decInfo -> fptr_out == NULL)
    {
        printf("Error : secret file opening failed\n");
        return e_failure;
    }
    
    
    return e_success;
}

//decode 32 bit integer from lsb of image bytes
int decode_int_from_image(FILE *fptr_stego_image)
{
    char arr[32], get;
    int num = 0;
   
    //read and store 32 bytes from encoded image
    fread(arr, 1, 32, fptr_stego_image);

    for(int i = 0; i < 32; i++)
    {
        //getting the lsb of each byte
        get = arr[i] & 1;

        //constructing integer one bit at a time
        num = (num << 1) | get;
    }
    return num;
}

//decoding the size of secret file extension
Status decode_size_of_exsn(FILE *fptr_stego_image, int *size_extn)
{
    //store decoded extension in a variable
    *size_extn = decode_int_from_image(fptr_stego_image);
    return e_success;
}

//reconstruct one character from lsb of 8 image bytes
char decode_byte_from_image(unsigned char *arr)
{
    unsigned char ch = 0, get = 0;
    for(int i = 0; i < 8; i++)
    { 
        //extracting lsb of each byte
        get = arr[i] & 1;

        //append extracted bit to reconstruct character
        ch = (ch << 1) | get ;
    }
    return ch;
}

//decoding string from encoded image
void decode_string_from_image(FILE *fptr_stego_image, int size, char *data)
{
    int i;
    unsigned char arr[8];
    for(i = 0; i < size; i++)
    {
        //read 8 bytes of pixel data from the encoded image
        fread(arr, 1, 8, fptr_stego_image);

        //decoding the character and store it
        data[i] = decode_byte_from_image(arr);
    }
    
    data[i] = '\0';//assign end of string with NULL character
}

//decode magic string to identify whether the encoded string is valid or not
Status decode_magic_string(FILE *fptr_stego_image)
{
    //extract magic string from encoded image
    decode_string_from_image(fptr_stego_image, 2, magic_string);
    return e_success;
}

//skip 54 bytes of header
Status skip_header(FILE *fptr_stego_image)
{
    fseek(fptr_stego_image, 54, SEEK_SET);
    return e_success;
}

//read and validate decoding arguments 
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    //locate extension of input image
    char *j = strrchr(argv[2], '.');

    //verify the input image has.bmp extension
    if(j != NULL && !(strcmp(j, ".bmp")))
    {
        decInfo -> stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    //checking if the user give an file name or not
    if(argv[3] != 0)
    {
        //set user given output file name
        strcpy(decInfo -> file_name , strtok(argv[3], "."));
    }
    else
    {
        //else default output file name
        strcpy(decInfo -> file_name, "output");
    }
    //printf("%s\n",decInfo -> file_name);
    return e_success;
}

//open the encoded image for decoding
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo -> stego_image_fname, "rb");
    //check whether input image has opened
    if (decInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    int size_extn, file_size;

    
    if(open_decode_files(decInfo) == e_failure)
    {
        printf("fopen files failed\n");
        return e_failure;
    }
    else
    {
        printf("fopen files successful\n");
    }

    //skip 54 bytes of header
    if(skip_header(decInfo -> fptr_stego_image) == e_success)
    {
        printf("Successfully skipped bmp header\n");
    }
    else
    {
        printf("Error: skipping bmp header failed\n");
        return e_failure;
    }

    //decoding magic string
    if(decode_magic_string(decInfo -> fptr_stego_image) == e_success)
    {
        //if the file has magic string then it is encoded image
        if(!(strcmp(magic_string, MAGIC_STRING)))
        {
            printf("Decoded MAGIC STRING\n");
        }
        else
        {
            printf("Not an encoded file\n");
            return e_failure;   
        }
    }
    else
    {
        printf("Decoding magic string failed\n");
        return e_failure;
    }

    //decoding the size of extension
    if((decode_size_of_exsn(decInfo -> fptr_stego_image, &size_extn)) == e_success)
    {
        printf("Decoded size of extension\n");
    }
    else
    {
        printf("Error : Decoding file extension failed\n");
        return e_failure;
    }

    //decoding the extension based on its size
    if((decode_extn(decInfo, size_extn)) == e_success)
    {
        printf("Decoded extension successfully\n");
    }
    else
    {
        printf("Error : Decoding extension failed\n");
        return e_failure;
    }

    //decode the size of data that is encoded
    if(decode_size_of_data(decInfo -> fptr_stego_image, &(decInfo -> size_secret_file)) == e_success)
    {
        printf("Size of secret data decoded successfully\n");
    }
    else
    {
        printf("Error : decoding size of secret data failed\n");
        return e_failure;
    }

    //decode the secret data from the encoded image
    if(decode_data_from_image(decInfo) == e_success)
    {
        printf("Secret data decoded successfully\n");
    }
    else
    {
        printf("Error : decoding secret data failed\n");
        return e_failure;
    }
    
    //close files
    fclose(decInfo -> fptr_stego_image);
    fclose(decInfo -> fptr_out);

    return e_success;
}