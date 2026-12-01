
#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"

// Check the selected operation.
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

int main(int argc, char *argv[])
{
    // Check whether an operation is provided.
    if (argc < 2)
    {
        printf("Invalid arguments\n");
        return 1;
    }

    // Identify the operation.
    OperationType res = check_operation_type(argv);

    // Handle unsupported operations such as -h.
    if (res == e_unsupported)
    {
        printf("Invalid operation\n");
        return 1;
    }

    // Encoding operation.
    if (res == e_encode)
    {
        // Check the number of encoding arguments.
        if (argc < 4 || argc > 5)
        {
            printf("Invalid arguments\n");
            return 1;
        }

        // Store encoding information.
        EncodeInfo encinfo;

        // Validate the encoding arguments.
        if (read_and_validate_encode_args(argv, &encinfo) != e_success)
        {
            printf("Invalid arguments\n");
            return 1;
        }

        // Perform encoding.
        if (do_encoding(&encinfo) != e_success)
        {
            printf("Encoding failed\n");
            return 1;
        }

        printf("Encoding successful\n");
    }
    // Decoding operation.
    else if (res == e_decode)
    {
        // Check the number of decoding arguments.
        if (argc < 3 || argc > 4)
        {
            printf("Invalid arguments\n");
            return 1;
        }

        // Store decoding information.
        DecodeInfo decinfo;

        // Validate the decoding arguments.
        if (read_and_validate_decode_args(argv, &decinfo) != e_success)
        {
            printf("Invalid arguments\n");
            return 1;
        }

        // Perform decoding.
        if (do_decoding(&decinfo) != e_success)
        {
            printf("Decoding failed\n");
            return 1;
        }

        printf("Decoding successful\n");
    }

    return 0;
}

