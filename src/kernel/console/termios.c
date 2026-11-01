/* !DEFINES!

$define %type termios as terminal byte processing settings
$define %type winsize as terminal window geometry

$define %func con_termios_default as procedure with args struct termios *term
$define %func con_termios_export as procedure with args const struct termios
	*term, struct api_con_mode *mode
$define %func con_termios_import as procedure with args struct termios *term,
	const struct api_con_mode *mode
$define %func con_termios_posix_get as procedure with args const struct termios
	*term, posix_termios_t *mode
$define %func con_termios_posix_set as procedure with args struct termios *term,
	const posix_termios_t *mode

*/

/* !SPACE!

$space %export con_termios_default
$space %export con_termios_export
$space %export con_termios_import
$space %export con_termios_posix_get
$space %export con_termios_posix_set

*/

/*
 * BSD 2-Clause License
 *
 * Copyright (c) 2026, otsos team
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#include <kernel/console/termios.h>

void
con_termios_default(struct termios *term)
{
	memset(term, 0, sizeof(*term));
	term->c_iflag = ICRNL | IXON;
	term->c_oflag = OPOST | ONLCR;
	term->c_cflag = CREAD | CS8;
	term->c_lflag = ISIG | ICANON | ECHO | ECHOE | ECHOK | IEXTEN;
	term->c_cc[VINTR] = CINTR;
	term->c_cc[VQUIT] = CQUIT;
	term->c_cc[VERASE] = CERASE;
	term->c_cc[VKILL] = CKILL;
	term->c_cc[VEOF] = CEOF;
	term->c_cc[VMIN] = 1;
	term->c_cc[VSTART] = CSTART;
	term->c_cc[VSTOP] = CSTOP;
	term->c_cc[VSUSP] = CSUSP;
	term->c_cc[VWERASE] = CWERASE;
	term->c_cc[VLNEXT] = CLNEXT;
	term->c_ispeed = B38400;
	term->c_ospeed = B38400;
}

void
con_termios_export(const struct termios *term, struct api_con_mode *mode)
{
	memset(mode, 0, sizeof(*mode));
	mode->iflag = term->c_iflag;
	mode->oflag = term->c_oflag;
	mode->cflag = term->c_cflag;
	mode->lflag = term->c_lflag;
	memcpy(mode->cc, term->c_cc, sizeof(mode->cc));
	mode->ispeed = term->c_ispeed;
	mode->ospeed = term->c_ospeed;
}

void
con_termios_import(struct termios *term, const struct api_con_mode *mode)
{
	term->c_iflag = mode->iflag;
	term->c_oflag = mode->oflag;
	term->c_cflag = mode->cflag;
	term->c_lflag = mode->lflag;
	memcpy(term->c_cc, mode->cc, sizeof(term->c_cc));
	term->c_ispeed = mode->ispeed;
	term->c_ospeed = mode->ospeed;
}

void
con_termios_posix_get(const struct termios *term, posix_termios_t *mode)
{
	memset(mode, 0, sizeof(*mode));
	mode->c_iflag = term->c_iflag;
	mode->c_oflag = term->c_oflag;
	mode->c_cflag = term->c_cflag;
	mode->c_lflag = term->c_lflag;
	mode->c_line = term->c_line;
	memcpy(mode->c_cc, term->c_cc, sizeof(mode->c_cc));
}

void
con_termios_posix_set(struct termios *term, const posix_termios_t *mode)
{
	term->c_iflag = mode->c_iflag;
	term->c_oflag = mode->c_oflag;
	term->c_cflag = mode->c_cflag;
	term->c_lflag = mode->c_lflag;
	term->c_line = mode->c_line;
	memcpy(term->c_cc, mode->c_cc, sizeof(mode->c_cc));
}
