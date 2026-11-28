#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "common.h"

static Status read_exact(FILE *fp, void *buffer, size_t size)
{
    return fread(buffer, 1, size, fp) == size ? e_success : e_failure;
}

static Status write_exact(FILE *fp, const void *buffer, size_t size)
{
    return fwrite(buffer, 1, size, fp) == size ? e_success : e_failure;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    unsigned int width = 0, height = 0;

    if (fseek(fptr_image, 18, SEEK_SET) != 0)
        return 0;

    if (fread(&width, sizeof(width), 1, fptr_image) != 1)
        return 0;
    if (fread(&height, sizeof(height), 1, fptr_image) != 1)
        return 0;

    printf("width = %u\n", width);
    printf("height = %u\n", height);

    return width * height * 3U;
}

Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->fptr_src_image == NULL)
    {
        perror(encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    if (encInfo->fptr_secret == NULL)
    {
        perror(encInfo->secret_fname);
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror(encInfo->stego_image_fname);
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;
        return e_failure;
    }

    return e_success;
}

static int has_extension(const char *filename, const char *extension)
{
    const char *dot = strrchr(filename, '.');
    return dot != NULL && strcmp(dot, extension) == 0;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    const char *dot;

    if (argv[2] == NULL || !has_extension(argv[2], ".bmp"))
        return e_failure;

    if (argv[3] == NULL)
        return e_failure;

    dot = strrchr(argv[3], '.');
    if (dot == NULL || strlen(dot) >= sizeof(encInfo->extn_secret_file))
        return e_failure;

    FILE *fp = fopen(argv[3], "rb");
    if (fp == NULL)
        return e_failure;
    fclose(fp);

    if (argv[4] != NULL)
    {
        if (!has_extension(argv[4], ".bmp"))
            return e_failure;
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "secret_image.bmp";
    }

    encInfo->src_image_fname = argv[2];
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, dot);

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    Status ret;

    ret = open_files(encInfo);
    if (ret != e_success)
    {
        printf("Failed to open file\n");
        return e_failure;
    }

    printf("Open file is done\n");
    printf("## Encoding Procedure Started ##\n");

    ret = check_capacity(encInfo);
    if (ret != e_success)
    {
        printf("Failed to check Capacity\n");
        goto cleanup;
    }
    printf("Check capacity is done\n");

    if (fseek(encInfo->fptr_src_image, 0, SEEK_SET) != 0)
    {
        ret = e_failure;
        goto cleanup;
    }

    ret = copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    if (ret != e_success)
    {
        printf("Failed to copy BMP header\n");
        goto cleanup;
    }
    printf("copied bmp header\n");

    ret = encode_magic_string(MAGIC_STRING, encInfo);
    if (ret != e_success)
    {
        printf("Failed to encode magic string\n");
        goto cleanup;
    }
    printf("encoded magic string was successful\n");

    ret = encode_secret_file_extn_size((long)strlen(encInfo->extn_secret_file), encInfo);
    if (ret != e_success)
    {
        printf("Failed to encode secret file extension size\n");
        goto cleanup;
    }
    printf("secret file extn size was encoded\n");

    ret = encode_secret_file_extn(encInfo->extn_secret_file, encInfo);
    if (ret != e_success)
    {
        printf("Failed to encode secret file extension\n");
        goto cleanup;
    }
    printf("secret file extn is encoded\n");

    ret = encode_secret_file_size(encInfo->size_secret_file, encInfo);
    if (ret != e_success)
    {
        printf("Failed to encode secret file size\n");
        goto cleanup;
    }
    printf("secret file size is encoded\n");

    ret = encode_secret_file_data(encInfo);
    if (ret != e_success)
    {
        printf("Failed to encode secret file data\n");
        goto cleanup;
    }
    printf("secret file data is encoded\n");

    ret = copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    if (ret != e_success)
    {
        printf("Failed to copy remaining image data\n");
        goto cleanup;
    }

    printf("Encoding was done successfully\n");

cleanup:
    if (encInfo->fptr_src_image != NULL)
        fclose(encInfo->fptr_src_image);
    if (encInfo->fptr_secret != NULL)
        fclose(encInfo->fptr_secret);
    if (encInfo->fptr_stego_image != NULL)
        fclose(encInfo->fptr_stego_image);

    return ret;
}

Status check_capacity(EncodeInfo *encInfo)
{
    long magic_bytes = (long)strlen(MAGIC_STRING);
    long extn_bytes = (long)strlen(encInfo->extn_secret_file);
    long required_bytes;

    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    if (encInfo->image_capacity == 0 || encInfo->size_secret_file < 0)
        return e_failure;

    required_bytes = (magic_bytes * 8L) + 32L + (extn_bytes * 8L) + 32L + (encInfo->size_secret_file * 8L);

    return encInfo->image_capacity >= required_bytes ? e_success : e_failure;
}

uint get_file_size(FILE *fptr)
{
    long current = ftell(fptr);
    long size;

    if (current < 0 || fseek(fptr, 0, SEEK_END) != 0)
        return 0;

    size = ftell(fptr);
    fseek(fptr, 0, SEEK_SET);

    return size < 0 ? 0 : (uint)size;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];

    if (read_exact(fptr_src_image, buffer, sizeof(buffer)) != e_success)
        return e_failure;

    return write_exact(fptr_dest_image, buffer, sizeof(buffer));
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned char value = (unsigned char)data;

    for (int i = 0; i < 8; i++)
    {
        unsigned char bit = (value >> i) & 1U;
        image_buffer[i] = (char)(((unsigned char)image_buffer[i] & 0xFEU) | bit);
    }

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char buffer[8];

    for (size_t i = 0; i < strlen(magic_string); i++)
    {
        if (read_exact(encInfo->fptr_src_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        encode_byte_to_lsb(magic_string[i], buffer);
        if (write_exact(encInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
    }

    return e_success;
}

static Status encode_4_bytes(long value, EncodeInfo *encInfo)
{
    unsigned int number = (unsigned int)value;
    char buffer[8];

    for (int i = 0; i < 4; i++)
    {
        if (read_exact(encInfo->fptr_src_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        encode_byte_to_lsb((char)((number >> (8 * i)) & 0xFFU), buffer);
        if (write_exact(encInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn_size(long extn_size, EncodeInfo *encInfo)
{
    return encode_4_bytes(extn_size, encInfo);
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char buffer[8];

    for (size_t i = 0; i < strlen(file_extn); i++)
    {
        if (read_exact(encInfo->fptr_src_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        encode_byte_to_lsb(file_extn[i], buffer);
        if (write_exact(encInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    return encode_4_bytes(file_size, encInfo);
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[8];

    while (fread(encInfo->secret_data, 1, 1, encInfo->fptr_secret) == 1)
    {
        if (read_exact(encInfo->fptr_src_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
        encode_byte_to_lsb(encInfo->secret_data[0], buffer);
        if (write_exact(encInfo->fptr_stego_image, buffer, sizeof(buffer)) != e_success)
            return e_failure;
    }

    if (ferror(encInfo->fptr_secret))
        return e_failure;

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[4096];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, bytes_read, fptr_dest) != bytes_read)
            return e_failure;
    }

    return ferror(fptr_src) ? e_failure : e_success;
}
