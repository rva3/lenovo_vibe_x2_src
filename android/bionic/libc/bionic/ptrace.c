/*
 * Copyright (C) 2008 The Android Open Source Project
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
#include <sys/types.h>
#include <sys/ptrace.h>
/*begin, Lenovo-sw duxu1 2014-08-25,boycotting 3rd-party app's root or unroot injection*/
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <private/libc_logging.h>
#include <errno.h>
#define DLOG(...) __libc_format_log(ANDROID_LOG_DEBUG,"ptrace",__VA_ARGS__)
/*end, Lenovo-sw duxu1 2014-08-25,boycotting 3rd-party app's root or unroot injection*/

extern long __ptrace(int request, pid_t pid, void *addr, void *data);

long ptrace(int request, pid_t pid, void * addr, void * data)
{
    switch (request) {
/*begin, Lenovo-sw duxu1 2014-08-25,boycotting 3rd-party app's root or unroot injection*/
      //case PTRACE_SEIZE:
        case PTRACE_ATTACH:
        {
            FILE *fp=NULL;
            char process_path[PATH_MAX+1];
            long ret;
            char cmd_line[PATH_MAX+1];
            pid_t process_id;
            process_id = getpid();
            char *process_name = NULL;
            if (process_id < 0)
                snprintf(cmd_line,sizeof(cmd_line),"/proc/self/cmdline");
            else
                snprintf(cmd_line,sizeof(cmd_line),"/proc/%d/cmdline",process_id);
            fp = fopen(cmd_line,"r");
            if (fp == NULL)
            {
                DLOG("This process has no cmdline info in procfs\n");
                exit(0);
            }
            DLOG("parse this process which wants to attach\n");
            if (fgets(process_path,sizeof(process_path),fp) != NULL)
            {
                //restrict apk to attach system process
                if(strrchr(process_path,'/') == NULL)
                {
                    process_name = process_path;
                    DLOG("This apk(%s) attemps to utilize ptrace for attaching thread:%d\n",process_name,pid);
                }
                else
                {
                    process_name = strrchr(process_path,'/')+1;
                    //filter some system applications(i.e:gdbserver,strace,lenovo safebox...)
                    //which carried by our optimized android system but not let go of 3rd-apk's injection
                    if (strstr(process_path,"/system/bin") || strstr(process_path,"/system/xbin") || strstr(process_path,"lenovo"))
                    {
                        DLOG("Process %s attempts to utilize this API to attach target thread :%d\n",process_name,pid);
                        ret = __ptrace(request,pid,addr,data);
                        fclose(fp);
                        return ret;
                    }
                    else
                    {
                        DLOG("Process %s has no permission to utilize this API\n",process_name);
                        fclose(fp);
                        int retval = kill(process_id,SIGKILL);
                        if (retval)
                        {
                            DLOG("Process %s attempts to send terminal signal to quit with errno:%s\n",process_name,strerror(errno));
                            exit(EXIT_FAILURE);
                        }
                        exit(EXIT_SUCCESS);
                    }
                }
            }
        }
/*end, Lenovo-sw duxu1 2014-08-25,boycotting 3rd-party app's root or unroot injection*/
        case PTRACE_PEEKUSR:
        case PTRACE_PEEKTEXT:
        case PTRACE_PEEKDATA:
        {
            long word;
            long ret;

            ret = __ptrace(request, pid, addr, &word);
            if (ret == 0) {
                return word;
            } else {
                // __ptrace will set errno for us
                return -1;
            }
        }

        default:
             return __ptrace(request, pid, addr, data);
    }
}

/*
 * Hook for gdb to get notified when a thread is created
 */
#ifdef __i386__
#define ATTRIBUTES __attribute__((noinline)) __attribute__((fastcall))
#else
#define ATTRIBUTES __attribute__((noinline))
#endif

void ATTRIBUTES _thread_created_hook(pid_t thread_id)
{
}
