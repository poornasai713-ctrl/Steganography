#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
        return e_encode;
    if (strcmp(argv[1], "-d") == 0)
        return e_decode;
    return e_unsupported;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Usage:\n");
        printf("  Encode: %s -e source.bmp secret.txt stego.bmp\n", argv[0]);
        printf("  Decode: %s -d stego.bmp [output_name]\n", argv[0]);
        return e_failure;
    }

    OperationType operation = check_operation_type(argv);

    if (operation == e_encode)
    {
        EncodeInfo encInfo = {0};
        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            return do_encoding(&encInfo);
        }
        printf("ERROR: Invalid encoding arguments\n");
        return e_failure;
    }

    if (operation == e_decode)
    {
        DecodeInfo decInfo = {0};
        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            return do_decoding(&decInfo);
        }
        printf("ERROR: Invalid decoding arguments\n");
        return e_failure;
    }

    printf("ERROR: Unsupported operation\n");
    return e_failure;
}
