#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _DecodeInfo
{
    char *secret_fname;
    FILE *fptr_stego_image;
    FILE *fptr_output;
    char output_fname[100];
    char extn_secret_file[16];
    long size_secret_file;
    char *stego_image_fname;
    long size_secret_file_extn;
} DecodeInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);
Status do_decoding(DecodeInfo *decInfo);
Status open_decode_files(DecodeInfo *decInfo);
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);
Status decode_secret_file_extn_size(long *extn_size, DecodeInfo *decInfo);
Status decode_secret_file_extn(char *extn, DecodeInfo *decInfo);
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);
Status decode_byte_from_lsb(char *data, const char *image_buffer);
void close_decode_files(DecodeInfo *decInfo);

#endif
