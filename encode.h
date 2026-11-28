#ifndef ENCODE_H
#define ENCODE_H

#include <stdio.h>
#include "types.h"

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _EncodeInfo
{
    char *src_image_fname;
    FILE *fptr_src_image;
    char *secret_fname;
    FILE *fptr_secret;
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char secret_data[MAX_SECRET_BUF_SIZE];
    char image_data[MAX_IMAGE_BUF_SIZE];
    long image_capacity;
    long size_secret_file;
    char extn_secret_file[16];
} EncodeInfo;

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo);
Status do_encoding(EncodeInfo *encInfo);
Status open_files(EncodeInfo *encInfo);
Status check_capacity(EncodeInfo *encInfo);
uint get_image_size_for_bmp(FILE *fptr_image);
uint get_file_size(FILE *fptr);
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image);
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo);
Status encode_secret_file_extn_size(long extn_size, EncodeInfo *encInfo);
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo);
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo);
Status encode_secret_file_data(EncodeInfo *encInfo);
Status encode_byte_to_lsb(char data, char *image_buffer);
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest);

#endif
