/* !DEFINES!

$define %func lopgp_free as procedure with args pointer
$define %func lopgp_error as function with args error

*/

/* !SPACE!

$space %export lopgp_free, lopgp_error

*/

/*
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES.
 */

#include <openpgp.h>

#include <stdlib.h>

void
lopgp_free(void *pointer)
{
	free(pointer);
}

const char *
lopgp_error(int error)
{
	switch (error) {
	case LOPGP_OK:
		return ("success");
	case LOPGP_EINVAL:
		return ("invalid argument");
	case LOPGP_EFORMAT:
		return ("invalid OpenPGP data");
	case LOPGP_EUNSUPPORTED:
		return ("unsupported OpenPGP algorithm or packet");
	case LOPGP_ENOMEM:
		return ("out of memory");
	case LOPGP_EVERIFY:
		return ("signature verification failed");
	case LOPGP_ENOKEY:
		return ("signature key is not trusted");
	case LOPGP_EOVERFLOW:
		return ("size overflow");
	default:
		return ("unknown OpenPGP error");
	}
}
