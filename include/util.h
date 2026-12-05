#ifndef MINIDOCK_UTIL_H
#define MINIDOCK_UTIL_H

#if defined(__GNUC__)
#define PRINTF_LIKE(f,a)__attribute__((format(printf,f,a)))
#define NORETURN __attribute__((noreturn))

#else
#define PRINTF_LIKE(f,a)
#define NORETURN
#endif

void die(const char *fmt, ...) PRINTF_LIKE(1,2) NORETURN;
void warn(const char *fmt, ...) PRINTF_LIKE(1,2);
void info(const char *fmt, ...) PRINTF_LIKE(1,2);


//ret 0 | 1 on succss or failure;
int write_file(const char *path,const char *data);

#endif
