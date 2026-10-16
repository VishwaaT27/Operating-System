#include "shared.h"

volatile sig_atomic_t stop_requested=0;

void handle_signal(int sig)
{
    stop_requested=1;
}

int main()
{
    int shmid,semid,i;
    key_t key;
    struct SharedData *data;
    struct sigaction sa;

    sa.sa_handler=handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags=0;

    sigaction(SIGINT,&sa,NULL);
    sigaction(SIGTERM,&sa,NULL);
    sigaction(SIGUSR1,&sa,NULL);

    key=ftok(SHM_KEY_PATH,PROJ_ID);

    if(key==-1)
    {
        perror("ftok");
        return 1;
    }

    shmid=shmget(key,sizeof(struct SharedData),0666);

    if(shmid==-1)
    {
        perror("shmget (Make sure producer is running first)");
        return 1;
    }

    data=(struct SharedData *)shmat(shmid,NULL,0);

    if(data==(struct SharedData *)-1)
    {
        perror("shmat");
        return 1;
    }

    semid=semget(key,3,0666);

    if(semid==-1)
    {
        perror("semget");
        shmdt(data);
        return 1;
    }

    data->consumer_pid=getpid();
    data->consumer_active=1;

    printf("Consumer started.\n");

    if(!process_alive(data->producer_pid))
    {
        printf("Producer is not running.\n");

        data->consumer_active=0;
        data->shutdown=1;

        shmdt(data);

        return 1;
    }

    i=1;

    while(i<=10 &&
          !stop_requested &&
          !data->shutdown)
    {
        int num;

        if(!wait_sem(semid,FULL,data,data->producer_pid,&stop_requested))
            break;

        if(stop_requested || data->shutdown)
            break;

        if(!wait_sem(semid,MUTEX,data,data->producer_pid,&stop_requested))
            break;

        if(stop_requested || data->shutdown)
        {
            signal_sem(semid,MUTEX);
            break;
        }

        num=data->buffer[data->out];

        data->out=(data->out+1)%SIZE;

        signal_sem(semid,MUTEX);
        signal_sem(semid,EMPTY);

        printf("Consumer read: %d\tSquare: %d\n",
               num,
               num*num);

        i++;
    }

    data->consumer_active=0;
    data->shutdown=1;

    if(process_alive(data->producer_pid) &&
       data->producer_pid!=getpid())
    {
        kill(data->producer_pid,SIGUSR1);
    }

    signal_sem(semid,EMPTY);
    signal_sem(semid,FULL);
    signal_sem(semid,MUTEX);

    shmdt(data);

    shmctl(shmid,IPC_RMID,NULL);
    semctl(semid,0,IPC_RMID);

    printf("\nConsumer complete. System memory and semaphore resources cleaned up.\n");

    return 0;
}