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

#ifndef BSPATCH_H
#define BSPATCH_H

#include <stdint.h>

/**
 * Apply a bsdiff patch.
 *
 * @param oldData     Pointer to the old file data
 * @param oldSize     Size of the old file data in bytes
 * @param patchData   Pointer to the patch data
 * @param patchSize   Size of the patch data in bytes
 * @param newData     Output pointer that will be allocated with the new file data
 * @param newSize     Output size of the new file data
 * @return 0 on success, -1 on failure
 *
 * The caller is responsible for freeing *newData with free().
 */
int bspatch_apply(const uint8_t *oldData, int64_t oldSize,
                  const uint8_t *patchData, int64_t patchSize,
                  uint8_t **newData, int64_t *newSize);

/**
 * Apply a bsdiff patch from file paths.
 *
 * @param oldPath     Path to the old file
 * @param patchPath   Path to the patch file
 * @param newPath     Path to write the new file
 * @return 0 on success, -1 on failure
 */
int bspatch_apply_file(const char *oldPath, const char *patchPath, const char *newPath);

#endif /* BSPATCH_H */
