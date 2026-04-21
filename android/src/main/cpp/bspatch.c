/*-
 * Copyright 2003-2005 Colin Percival
 * Copyright 2012 Matthew Endsley
 * All rights reserved
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted providing that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include "bspatch.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <bzlib.h>

static int64_t offtin(uint8_t *buf)
{
    int64_t y;

    y = buf[7] & 0x7F;
    y = y * 256; y += buf[6];
    y = y * 256; y += buf[5];
    y = y * 256; y += buf[4];
    y = y * 256; y += buf[3];
    y = y * 256; y += buf[2];
    y = y * 256; y += buf[1];
    y = y * 256; y += buf[0];

    if (buf[7] & 0x80) y = -y;

    return y;
}

static int bspatch_apply(const uint8_t *oldData, int64_t oldSize,
                         const uint8_t *patchData, int64_t patchSize,
                         uint8_t **newData, int64_t *newSize)
{
    int64_t newsize;
    int64_t bzctrllen, bzdatalen;
    uint8_t header[32];
    uint8_t *new_buf;
    int64_t oldpos, newpos;
    int64_t ctrl[3];
    int64_t i;
    bz_stream cpfbz2, dpfbz2, epfbz2;
    int cbz2err, dbz2err, ebz2err;

    if (patchSize < 32) return -1;

    /* Read header */
    memcpy(header, patchData, 32);

    /* Check for appropriate magic */
    if (memcmp(header, "BSDIFF40", 8) != 0) return -1;

    /* Read lengths from header */
    bzctrllen = offtin(header + 8);
    bzdatalen = offtin(header + 16);
    newsize = offtin(header + 24);

    if (bzctrllen < 0 || bzdatalen < 0 || newsize < 0) return -1;
    if (32 + bzctrllen + bzdatalen > patchSize) return -1;

    /* Allocate new buffer */
    new_buf = (uint8_t *)malloc(newsize + 1);
    if (new_buf == NULL) return -1;

    /* Decompress control block */
    memset(&cpfbz2, 0, sizeof(cpfbz2));
    cpfbz2.next_in = (char *)(patchData + 32);
    cpfbz2.avail_in = (unsigned int)bzctrllen;
    if (BZ2_bzDecompressInit(&cpfbz2, 0, 0) != BZ_OK) {
        free(new_buf);
        return -1;
    }

    /* Decompress diff block */
    memset(&dpfbz2, 0, sizeof(dpfbz2));
    dpfbz2.next_in = (char *)(patchData + 32 + bzctrllen);
    dpfbz2.avail_in = (unsigned int)bzdatalen;
    if (BZ2_bzDecompressInit(&dpfbz2, 0, 0) != BZ_OK) {
        BZ2_bzDecompressEnd(&cpfbz2);
        free(new_buf);
        return -1;
    }

    /* Decompress extra block */
    memset(&epfbz2, 0, sizeof(epfbz2));
    epfbz2.next_in = (char *)(patchData + 32 + bzctrllen + bzdatalen);
    epfbz2.avail_in = (unsigned int)(patchSize - 32 - bzctrllen - bzdatalen);
    if (BZ2_bzDecompressInit(&epfbz2, 0, 0) != BZ_OK) {
        BZ2_bzDecompressEnd(&dpfbz2);
        BZ2_bzDecompressEnd(&cpfbz2);
        free(new_buf);
        return -1;
    }

    oldpos = 0;
    newpos = 0;
    while (newpos < newsize) {
        /* Read control data */
        uint8_t buf[8];
        for (i = 0; i <= 2; i++) {
            cpfbz2.next_out = (char *)buf;
            cpfbz2.avail_out = 8;
            cbz2err = BZ2_bzDecompress(&cpfbz2);
            if (cbz2err != BZ_OK && cbz2err != BZ_STREAM_END) goto cleanup;
            if (cpfbz2.avail_out != 0) goto cleanup;
            ctrl[i] = offtin(buf);
        }

        /* Sanity-check */
        if (ctrl[0] < 0 || ctrl[0] > newsize - newpos) goto cleanup;

        /* Read diff string */
        dpfbz2.next_out = (char *)(new_buf + newpos);
        dpfbz2.avail_out = (unsigned int)ctrl[0];
        dbz2err = BZ2_bzDecompress(&dpfbz2);
        if (dbz2err != BZ_OK && dbz2err != BZ_STREAM_END) goto cleanup;
        if (dpfbz2.avail_out != 0) goto cleanup;

        /* Add old data to diff string */
        for (i = 0; i < ctrl[0]; i++) {
            if ((oldpos + i >= 0) && (oldpos + i < oldSize)) {
                new_buf[newpos + i] += oldData[oldpos + i];
            }
        }

        /* Adjust pointers */
        newpos += ctrl[0];
        oldpos += ctrl[0];

        /* Sanity-check */
        if (ctrl[1] < 0 || ctrl[1] > newsize - newpos) goto cleanup;

        /* Read extra string */
        epfbz2.next_out = (char *)(new_buf + newpos);
        epfbz2.avail_out = (unsigned int)ctrl[1];
        ebz2err = BZ2_bzDecompress(&epfbz2);
        if (ebz2err != BZ_OK && ebz2err != BZ_STREAM_END) goto cleanup;
        if (epfbz2.avail_out != 0) goto cleanup;

        /* Adjust pointers */
        newpos += ctrl[1];
        oldpos += ctrl[2];
    }

    /* Clean up bzip2 streams */
    BZ2_bzDecompressEnd(&cpfbz2);
    BZ2_bzDecompressEnd(&dpfbz2);
    BZ2_bzDecompressEnd(&epfbz2);

    *newData = new_buf;
    *newSize = newsize;
    return 0;

cleanup:
    BZ2_bzDecompressEnd(&cpfbz2);
    BZ2_bzDecompressEnd(&dpfbz2);
    BZ2_bzDecompressEnd(&epfbz2);
    free(new_buf);
    return -1;
}

int bspatch_apply_file(const char *oldPath, const char *patchPath, const char *newPath)
{
    FILE *f;
    uint8_t *oldData = NULL, *patchData = NULL, *newData = NULL;
    int64_t oldSize, patchSize, newSize;
    int result = -1;

    /* Read old file */
    f = fopen(oldPath, "rb");
    if (f == NULL) return -1;
    fseek(f, 0, SEEK_END);
    oldSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    oldData = (uint8_t *)malloc(oldSize);
    if (oldData == NULL) { fclose(f); return -1; }
    if ((int64_t)fread(oldData, 1, oldSize, f) != oldSize) { fclose(f); free(oldData); return -1; }
    fclose(f);

    /* Read patch file */
    f = fopen(patchPath, "rb");
    if (f == NULL) { free(oldData); return -1; }
    fseek(f, 0, SEEK_END);
    patchSize = ftell(f);
    fseek(f, 0, SEEK_SET);
    patchData = (uint8_t *)malloc(patchSize);
    if (patchData == NULL) { fclose(f); free(oldData); return -1; }
    if ((int64_t)fread(patchData, 1, patchSize, f) != patchSize) { fclose(f); free(patchData); free(oldData); return -1; }
    fclose(f);

    /* Apply patch */
    result = bspatch_apply(oldData, oldSize, patchData, patchSize, &newData, &newSize);

    if (result == 0) {
        /* Write new file */
        f = fopen(newPath, "wb");
        if (f == NULL) {
            result = -1;
        } else {
            if ((int64_t)fwrite(newData, 1, newSize, f) != newSize) {
                result = -1;
            }
            fclose(f);
        }
    }

    free(oldData);
    free(patchData);
    free(newData);
    return result;
}
