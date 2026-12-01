#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "types.h"
#include"common.h"

/* Function Definitions */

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
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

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
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{       
    if(argv[2]==NULL||argv[3]==NULL)
    {
        return e_failure;
    }   
    // Calculate the starting position of the last four characters of the source filename
    int l=strlen(argv[2])-4;
      if(l>=4 && strcmp((argv[2]+l),".bmp")==0)//check whether source image file name ends with .bmp
      {
        encInfo->src_image_fname = argv[2];//storing the image file name
      }
      else
        { 
            printf("Error\n");
             return e_failure;
        }
    char*ptr=(strrchr(argv[3],'.'));// Find the last dot in the secret filename to locate its extension
    if(ptr==NULL||*(ptr+1)=='\0')//check if . was present in secret file name
        {
            return e_failure;
        }
        else 
        {
            encInfo->secret_fname = argv[3];
            // Copy the extension, including the dot, into the structure
          strcpy(encInfo->extn_secret_file,ptr);
        }
    
    
    
    if (argv[4] !=NULL)
        {
            int len = strlen(argv[4]);
            // Check whether the destination filename ends with ".bmp".
            if(len >= 4 && strcmp(argv[4] + len - 4, ".bmp") == 0)
            {
                    encInfo->stego_image_fname = argv[4];
            }
            else
            {
                    printf("Error\n");
                    return e_failure;
            }
        }
    else{
         encInfo->stego_image_fname = "stego.bmp";// Use "stego.bmp" as the default destination filename
        }
    if (strcmp(encInfo->src_image_fname,encInfo->stego_image_fname) == 0)// Reject identical source and destination filenames.
       {
        printf("Error\n");
        return e_failure;
        }
return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    fseek(encInfo->fptr_secret, 0, SEEK_END);

    encInfo->size_secret_file = ftell(encInfo->fptr_secret);

    rewind(encInfo->fptr_secret);
 // Calculate the number of bytes required for the magic string, extension length, extension, secret file size, and secret data.
    int size_of_info = strlen(MAGIC_STRING) + sizeof(int) + strlen(encInfo->extn_secret_file) + sizeof(int) + encInfo->size_secret_file;

    int image_size = get_image_size_for_bmp(encInfo->fptr_src_image);//get source image capacity

    if(image_size > (size_of_info * 8))//check if image has enough capacity
    {
        return e_success;
    }

    return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char arr[54];//array for storing the 54 header bytes
   rewind(fptr_src_image);
   if(fread(arr, 1, 54, fptr_src_image) != 54)//read 54 bytes header from source image
   {
    return e_failure;
   }
    if(fwrite(arr, 1, 54, fptr_dest_image)!=54)//write 54 bytes header to array
    {
        return e_failure;
    }
    return e_success;
}
void encode_int_to_lsb(int size,FILE*fptr_src,FILE*fptr_stego)
{       
        char arr[32];//declare array to store 32 bytes
          fread(arr,32,1,fptr_src);//read 32 bytes from the source
            for(int i = 0; i < 32; i++)
    {
        char get = ((size>>(31-i))&1);// Extract one bit from the integer, starting from the msb

        arr[i] = arr[i] & (~1);//clearing the lsb of current image byte

        arr[i] = arr[i] | get;// Insert the extracted integer bit into the lsb
    }
    fwrite(arr,1,32,fptr_stego);//write the modified 32 bits to the destination image
}
Status encode_size_extn(EncodeInfo*encInfo)
{ 
    // Calculate the extension length and encode it into 32 image bytes
       encode_int_to_lsb(strlen(encInfo->extn_secret_file),encInfo->fptr_src_image,encInfo->fptr_stego_image);
       return e_success;
}
//encode secret file extension
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    //encode each extension character into 8 image bytes 
    encode_string_to_image(file_extn, strlen(file_extn), encInfo);
    
    return e_success;
}

//encoding size of secret file 
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    //store secret file size in lsb of 32 image bytes
    encode_int_to_lsb(file_size, encInfo -> fptr_src_image, encInfo -> fptr_stego_image);

    return e_success;
}

//encoding secret data to image
Status encode_data_to_image(EncodeInfo *encInfo)
{
    unsigned char arr[8];

    
    for(int i = 0; i < encInfo -> size_secret_file; i++)
    {
        //read one byte from secret file
        fread(encInfo -> secret_data, 1, 1, encInfo -> fptr_secret);
       
        //read 8 image bytes to store secret byte
        fread(arr, 1, 8, encInfo -> fptr_src_image);

        //encode secret byte into lsb of 8 image bytes
        encode_byte_to_lsb(encInfo -> secret_data[0], (char *)arr);

        //write encoded image bytes to output image
        fwrite(arr, 1, 8, encInfo -> fptr_stego_image);
    }

    return e_success;
}

//encode secret file data into output image
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    //encoding of secret file contents
    if(encode_data_to_image(encInfo) == e_success)
    {
        return e_success;
    }
    else
        return e_failure;
}

//encode string into lsb of image bytes
void encode_string_to_image(const char *str, int size, EncodeInfo *encInfo)
{
    //process eacch character of string
    for(int i = 0; i < size; i++)
    {
        char arr[8];
       
        //read 8 bytes of pixel data from the source image
        fread(arr, 1, 8, encInfo -> fptr_src_image);
       
        //encode current character into image bytes
        encode_byte_to_lsb(str[i], arr);
        
        //write 8 bytes of encoded pixel data to output image
        fwrite(arr, 1, 8, encInfo -> fptr_stego_image);
    }
}

//encode one byte of data into lsb of 8 image bytes
void encode_byte_to_lsb(char data, char *arr)
{
    for(int i = 0; i < 8; i++)
    {
        //extract one bits of data, starting from msb
        char get = (data >> (7-i)) & 1;
        
        //clear the lsb of the pixel data
        arr[i] = arr[i] & (~1);
        
        //store the extracted data bit in lsb of image byte
        arr[i] = arr[i] | get;

    }
}

//encode magic string
Status encode_magic_string(char *magic_string, EncodeInfo *encInfo)
{
    //encode each character of magic string into image
    encode_string_to_image(magic_string, strlen(magic_string), encInfo);
   
    return e_success;
}

//copy remaining bytes of data in image
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    //read and copy remaining image data one byte at a time
    while(fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("error\n");
        return e_failure;
    }
    else
    {
        printf("succes\n");
    }

    if(check_capacity(encInfo)==e_failure)
    {
        printf("error:image size is less than secret file size\n");
        return e_failure;
    }

   if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image)!=e_success)
   {
    printf("error:failed to copy bmp header\n");
    return e_failure;
   }
   else
   {
    printf("bmp header copied successfully\n");

   }

    if(encode_magic_string(MAGIC_STRING, encInfo)!=e_success)
    {
        printf("error:encoding magic string failed\n");
        return e_failure;
    }
    else
    printf("encoded magic string\n");

    if(encode_size_extn(encInfo)!=e_success)
    {
        printf("encoding code extension failed\n");
        return e_failure;
    }
    else 
    {
        printf("encoded size of extension\n");
    }
    if(encode_secret_file_extn(encInfo -> extn_secret_file, encInfo) != e_success)
    {
        printf("Error : Encoding secret file extension failed\n");
        return e_failure;
    }
    else
    {
        printf("Encoded secret file extension\n");
    }

    //encoding size of secret file
    if(encode_secret_file_size(encInfo -> size_secret_file, encInfo) != e_success)
    {
        printf("Error : Encoding secret file size failed\n");
        return e_failure;
    }
    else
    {
        printf("Encoded secret file size\n");
    }

    //encoding secret data to image
    if(encode_secret_file_data(encInfo) != e_success)
    {
        printf("Error : Encoding secret data failed\n");
        return e_failure;
    }
    else
    {
        printf("Encoded secret data\n");
    }
    
    //copy rest of the image data to the encoded image
    if(copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image) != e_success)
    {
        printf("Error : copying image data failed\n");
        return e_failure;
    }
    else
    {
        printf("Copied remaining data\n");
    }
    
    //close all files
    fclose(encInfo -> fptr_src_image);
    fclose(encInfo -> fptr_secret);
    fclose(encInfo -> fptr_stego_image);

    return e_success;
}
    





