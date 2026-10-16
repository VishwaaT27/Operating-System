#ifndef SHARED_H
#define SHARED_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>

#define SIZE 5
#define MUTEX 0
#define EMPTY 1
#define FULL 2

#define SHM_KEY_PATH "shared.h"
#define PROJ_ID 65

union semun
{
    int val;
    struct semid_ds *buf;
    unsigned short *array;
    struct seminfo *__buf;
};

struct SharedData
{
    int buffer[SIZE];
    int in;
    int out;
    pid_t producer_pid;
    pid_t consumer_pid;
    int consumer_active;
    int shutdown;
};

void signal_sem(int semid,int semnum)
{
    struct sembuf sb;

    sb.sem_num=semnum;
    sb.sem_op=1;
    sb.sem_flg=0;

    semop(semid,&sb,1);
}

int process_alive(pid_t pid)
{
    if(pid<=0)
        return 0;

    if(kill(pid,0)==0)
        return 1;

    if(errno==EPERM)
        return 1;

    return 0;
}

int wait_sem(int semid,int semnum,struct SharedData *data,pid_t other_pid,volatile sig_atomic_t *stop_requested)
{
    struct sembuf sb;

    while(1)
    {
        if(*stop_requested)
            return 0;

        if(data->shutdown)
            return 0;

        if(other_pid>0 && !process_alive(other_pid))
        {
            data->shutdown=1;
            return 0;
        }

        sb.sem_num=semnum;
        sb.sem_op=-1;
        sb.sem_flg=IPC_NOWAIT;

        if(semop(semid,&sb,1)==0)
            return 1;

        if(errno!=EAGAIN && errno!=EINTR)
            return 0;

        usleep(100000);
    }
}

#endif