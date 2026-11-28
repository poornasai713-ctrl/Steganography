#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"

static Status read_exact(FILE *fp, void *buffer, size_t size)
{
    return fread(buffer, 1, size, fp) == size ? e_success : e_failure;
}

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    const char *dot;

    if (argv[2] == NULL)
        return e_failure;

    dot = strrchr(argv[2], '.');
    if (dot == NULL || strcmp(dot, ".bmp") != 0)
        return e_failure;

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
    {
        if (strlen(argv[3]) >= sizeof(decInfo->output_fname) - 5)
            return e_failure;
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded_output");
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    Status ret = open_decode_files(decInfo);

    if (ret != e_success)
    {
        printf("Error: In open files\n");
        return e_failure;
    }

    printf("Open files was Done\n");

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        ret = e_failure;
        goto cleanup;
    }

    ret = decode_magic_string(MAGIC_STRING, decInfo);
    if (ret != e_success)
    {
        printf("Error: Invalid magic string / not a valid stego image\n");
        goto cleanup;
    }
    printf("Magic string was decoded\n");

    ret = decode_secret_file_extn_size(&decInfo->size_secret_file_extn, decInfo);
    if (ret != e_success)
    {
        printf("Error: in decoding secret file extn size\n");
        goto cleanup;
    }
    printf("Decoded secret file extn size was done\n");

    if (decInfo->size_secret_file_extn <= 0 || decInfo->size_secret_file_extn >= (long)sizeof(decInfo->extn_secret_file))
    {
        printf("Error: Invalid secret file extension size\n");
        ret = e_failure;
        goto cleanup;
    }

    ret = decode_secret_file_extn(decInfo->extn_secret_file, decInfo);
    if (ret != e_success)
    {
        printf("Error: in decoding secret file extn\n");
        goto cleanup;
    }
    printf("Decoded secret extn\n");

    ret = decode_secret_file_size(&decInfo->size_secret_file, decInfo);
    if (ret != e_success)
    {
        printf("Error: in decoding secret file size\n");
        goto cleanup;
    }
    printf("Decoded secret file size\n");

    if (decInfo->size_secret_file < 0)
    {
        ret = e_failure;
        goto cleanup;
    }

    ret = decode_secret_file_data(decInfo);
    if (ret != e_success)
    {
        printf("Error: in decoding secret file data\n");
        goto cleanup;
    }

    printf("Decoded secret file data was done\n");

cleanup:
    close_decode_files(decInfo);
    return ret;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror(decInfo->stego_image_fname);
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        perror(decInfo->output_fname);
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
        return e_failure;
    }

    return e_success;
}

void close_decode_files(DecodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }
}

Status decode_byte_from_lsb(char *data, const char *image_buffer)
{
    unsigned char value = 0;

    for (int i = 0; i < 8; i++)
    {
        value |= ((unsigned char)image_buffer[i] & 1U) << i;
    }

    *data = (char)value;
    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char buffer[8];
    char decoded[32];
    size_t length = strlen(magic_string);

    if (length >= sizeof(decoded))
        return e_failure;

    for (size_t i = 0; i < length; i++)
    {
        if (read_exact(decInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        decode_byte_from_lsb(&decoded[i], buffer);
    }

    decoded[length] = '\0';
    return strcmp(decoded, magic_string) == 0 ? e_success : e_failure;
}

Status decode_secret_file_extn_size(long *extn_size, DecodeInfo *decInfo)
{
    char buffer[8];
    unsigned int value = 0;

    for (int i = 0; i < 4; i++)
    {
        char byte;
        if (read_exact(decInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        decode_byte_from_lsb(&byte, buffer);
        value |= ((unsigned int)(unsigned char)byte) << (8 * i);
    }

    *extn_size = (long)value;
    return e_success;
}

Status decode_secret_file_extn(char *extn, DecodeInfo *decInfo)
{
    char buffer[8];

    for (long i = 0; i < decInfo->size_secret_file_extn; i++)
    {
        if (read_exact(decInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        decode_byte_from_lsb(&extn[i], buffer);
    }

    extn[decInfo->size_secret_file_extn] = '\0';

    if (strlen(decInfo->output_fname) + strlen(extn) >= sizeof(decInfo->output_fname))
        return e_failure;

    strcat(decInfo->output_fname, extn);
    return e_success;
}

Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo)
{
    char buffer[8];
    unsigned int value = 0;

    for (int i = 0; i < 4; i++)
    {
        char byte;
        if (read_exact(decInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        decode_byte_from_lsb(&byte, buffer);
        value |= ((unsigned int)(unsigned char)byte) << (8 * i);
    }

    *file_size = (long)value;
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char data;

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (read_exact(decInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        decode_byte_from_lsb(&data, buffer);
        if (fwrite(&data, 1, 1, decInfo->fptr_output) != 1)
            return e_failure;
    }

    return e_success;
}
