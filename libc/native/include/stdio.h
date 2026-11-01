/* !DEFINES!

$define %type FILE as native C stream object

$define %func printf as function with args const char *fmt, ...
$define %func fprintf as function with args FILE *stream, const char *fmt, ...
$define %func vprintf as function with args const char *fmt, va_list ap
$define %func vfprintf as function with args FILE *stream, const char *fmt,
	va_list ap
$define %func snprintf as function with args char *buf, size_t size, const char
	*fmt, ...
$define %func vsnprintf as function with args char *buf, size_t size, const char
	*fmt, va_list ap
$define %func sscanf as function with args const char *str, const char *fmt, ...
$define %func vsscanf as function with args const char *str, const char *fmt,
	va_list ap
$define %func putchar as function with args int c
$define %func puts as function with args const char *s
$define %func fputs as function with args const char *s, FILE *stream
$define %func fopen as function with args const char *path, const char *mode
$define %func fclose as function with args FILE *stream
$define %func fflush as function with args FILE *stream
$define %func fread as function with args void *ptr, size_t size, size_t nmemb,
	FILE *stream
$define %func fwrite as function with args const void *ptr, size_t size, size_t
	nmemb, FILE *stream
$define %func fgetc as function with args FILE *stream
$define %func fputc as function with args int c, FILE *stream
$define %func fgets as function with args char *s, int size, FILE *stream
$define %func fseek as function with args FILE *stream, long offset, int whence
$define %func ftell as function with args FILE *stream
$define %func feof as function with args FILE *stream
$define %func ferror as function with args FILE *stream
$define %func clearerr as procedure with args FILE *stream
$define %func remove as function with args const char *pathname
$define %func rename as function with args const char *oldpath, const char
	*newpath

*/

/* !SPACE!

$space %export printf
$space %export fprintf
$space %export vprintf
$space %export vfprintf
$space %export snprintf
$space %export vsnprintf
$space %export sscanf
$space %export vsscanf
$space %export putchar
$space %export puts
$space %export fputs
$space %export fopen
$space %export fclose
$space %export fflush
$space %export fread
$space %export fwrite
$space %export fgetc
$space %export fputc
$space %export fgets
$space %export fseek
$space %export ftell
$space %export feof
$space %export ferror
$space %export clearerr
$space %export remove
$space %export rename
$space %export FILE
$space %export stdin
$space %export stdout
$space %export stderr

*/

#ifndef _STDIO_H
#define _STDIO_H

#include <stdarg.h>
#include <stddef.h>

#define EOF	(-1)
#define BUFSIZ	1024

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

typedef struct FILE FILE;

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

int
printf(const char *fmt, ...);
int
fprintf(FILE *stream, const char *fmt, ...);
int
vprintf(const char *fmt, va_list ap);
int
vfprintf(FILE *stream, const char *fmt, va_list ap);
int
snprintf(char *buf, size_t size, const char *fmt, ...);
int
vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);
int
sscanf(const char *str, const char *fmt, ...);
int
vsscanf(const char *str, const char *fmt, va_list ap);
int
putchar(int c);
int
puts(const char *s);
int
fputs(const char *s, FILE *stream);
FILE *
fopen(const char *path, const char *mode);
int
fclose(FILE *stream);
int
fflush(FILE *stream);
size_t
fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t
fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
int
fgetc(FILE *stream);
int
fputc(int c, FILE *stream);
char *
fgets(char *s, int size, FILE *stream);
int
fseek(FILE *stream, long offset, int whence);
long
ftell(FILE *stream);
int
feof(FILE *stream);
int
ferror(FILE *stream);
void
clearerr(FILE *stream);
int
remove(const char *pathname);
int
rename(const char *oldpath, const char *newpath);

#endif
