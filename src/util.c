#include "util.h"
#include <sys/syscall.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <stdarg.h>

int write_file(const char *path,const char *data){
	long fd = syscall(SYS_openat,AT_FDCWD,path,O_WRONLY,0);
	if(fd<0)return 1;
	size_t left_to_write = strlen(data);
	const char *char_ptr = data;
	while(left_to_write>0){
		int total_written = syscall(SYS_write,(int)fd,char_ptr,left_to_write);
		if(total_written<0){
			if(errno==EINTR)continue;
			syscall(SYS_close,(int)fd);
			return 1;
		}
		if(total_written == 0)break;
		left_to_write -=total_written;
		char_ptr += total_written;
	
	}
	syscall(SYS_close,(int)fd);
	return left_to_write == 0?0:(int)left_to_write;

}
static void print_msg(const char *msg,int msg_len){
	long written_ok = 0;
	int to_write = msg_len;
	const char *write_ptr = msg;
	while(to_write>0){
		written_ok = syscall(SYS_write,1,msg,to_write);
		if(written_ok<0){
			if(errno==EINTR)continue;
			return;
		}
		if(written_ok == 0)break;
		to_write -= written_ok;
		write_ptr+= written_ok;
	}
	return;

}
static void vlog(const char *prefix,const char *fmsg,va_list ap){
	char buff[1024];
	int written_from_prefix = snprintf(buff,sizeof(buff),"[minidock]:%s",prefix);
	if(written_from_prefix < 0)return;
	if(written_from_prefix > sizeof(buff)-1)return;
	buff[written_from_prefix] = '\n';
	written_from_prefix++;
	int written_from_ap = vsnprintf(buff+written_from_prefix,sizeof(buff)- written_from_prefix,fmsg,ap);
	if(written_from_ap<0){
		print_msg(buff,written_from_prefix);
		return;
	}
	if(written_from_ap > sizeof(buff)-written_from_prefix-1){
		print_msg(buff,sizeof(buff)-1);
		return;
	}
	int total_to_print = written_from_prefix+written_from_ap;
	print_msg(buff,total_to_print);

}


void die(const char *fmt,...){
	va_list ap;
	va_start(ap,fmt);
	vlog("warn:",fmt,ap);
	va_end(ap);
	syscall(SYS_exit_group,1);
	__builtin_unreachable();

}
void warn(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vlog("warn: ", fmt, ap);
    va_end(ap);
}

void info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    vlog("", fmt, ap);
    va_end(ap);
}
