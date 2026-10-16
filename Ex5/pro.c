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
    union semun u;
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

    shmid=shmget(key,sizeof(struct SharedData),IPC_CREAT|IPC_EXCL|0666);

    if(shmid==-1)
    {
        if(errno==EEXIST)
        {
            int oldshmid=shmget(key,sizeof(struct SharedData),0666);

            if(oldshmid!=-1)
            {
                struct SharedData *olddata=(struct SharedData *)shmat(oldshmid,NULL,0);

                if(olddata!=(struct SharedData *)-1)
                {
                    if(process_alive(olddata->producer_pid) ||
                       process_alive(olddata->consumer_pid))
                    {
                        printf("Another producer or consumer is still running.\n");
                        shmdt(olddata);
                        return 1;
                    }

                    shmdt(olddata);
                }

                shmctl(oldshmid,IPC_RMID,NULL);
            }

            int oldsemid=semget(key,3,0666);

            if(oldsemid!=-1)
                semctl(oldsemid,0,IPC_RMID);

            shmid=shmget(key,sizeof(struct SharedData),IPC_CREAT|IPC_EXCL|0666);
        }
    }

    if(shmid==-1)
    {
        perror("shmget");
        return 1;
    }

    data=(struct SharedData *)shmat(shmid,NULL,0);

    if(data==(struct SharedData *)-1)
    {
        perror("shmat");
        shmctl(shmid,IPC_RMID,NULL);
        return 1;
    }

    data->in=0;
    data->out=0;
    data->producer_pid=getpid();
    data->consumer_pid=0;
    data->consumer_active=0;
    data->shutdown=0;

    semid=semget(key,3,IPC_CREAT|0666);

    if(semid==-1)
    {
        perror("semget");
        shmdt(data);
        shmctl(shmid,IPC_RMID,NULL);
        return 1;
    }

    u.val=1;
    semctl(semid,MUTEX,SETVAL,u);

    u.val=SIZE;
    semctl(semid,EMPTY,SETVAL,u);

    u.val=0;
    semctl(semid,FULL,SETVAL,u);

    i=1;

    while(i<=5)
    {
        if(stop_requested)
            break;

        if(!wait_sem(semid,EMPTY,data,0,&stop_requested))
            break;

        if(stop_requested)
            break;

        if(!wait_sem(semid,MUTEX,data,0,&stop_requested))
            break;

        if(data->shutdown)
        {
            signal_sem(semid,MUTEX);
            break;
        }

        data->buffer[data->in]=i;

        printf("Producer produced: %d\n",i);

        data->in=(data->in+1)%SIZE;

        signal_sem(semid,MUTEX);
        signal_sem(semid,FULL);

        i++;
    }

    if(!stop_requested && !data->shutdown)
    {
        printf("\nWaiting for consumer to start...\n");

        while(!data->consumer_active &&
              !data->shutdown &&
              !stop_requested)
        {
            usleep(100000);
        }
    }

    i=6;

    while(i<=10 &&
          !stop_requested &&
          !data->shutdown)
    {
        int num;
        char input[100];
        char *end;
        long value;

        while(!data->consumer_active &&
              !data->shutdown &&
              !stop_requested)
        {
            printf("\nConsumer is not active. Waiting...\n");

            while(!data->consumer_active &&
                  !data->shutdown &&
                  !stop_requested)
            {
                usleep(100000);
            }
        }

        if(stop_requested || data->shutdown)
            break;

        if(!wait_sem(semid,EMPTY,data,data->consumer_pid,&stop_requested))
            break;

        if(stop_requested || data->shutdown)
            break;

        if(!data->consumer_active ||
           !process_alive(data->consumer_pid))
        {
            data->shutdown=1;
            break;
        }

        printf("\nEnter number %d: ",i);
        fflush(stdout);

        errno=0;

        if(fgets(input,sizeof(input),stdin)==NULL)
        {
            if(stop_requested)
                break;

            if(feof(stdin))
            {
                data->shutdown=1;
                break;
            }

            if(errno==EINTR)
            {
                if(stop_requested)
                    break;

                signal_sem(semid,EMPTY);
                continue;
            }

            data->shutdown=1;
            break;
        }

        if(stop_requested || data->shutdown)
            break;

        value=strtol(input,&end,10);

        if(end==input)
        {
            printf("Invalid input. Please enter an integer.\n");
            signal_sem(semid,EMPTY);
            continue;
        }

        while(*end==' ' || *end=='\t' || *end=='\n')
            end++;

        if(*end!='\0')
        {
            printf("Invalid input. Please enter an integer.\n");
            signal_sem(semid,EMPTY);
            continue;
        }

        num=(int)value;

        if(!data->consumer_active ||
           !process_alive(data->consumer_pid))
        {
            data->shutdown=1;
            break;
        }

        if(!wait_sem(semid,MUTEX,data,data->consumer_pid,&stop_requested))
            break;

        if(stop_requested || data->shutdown)
        {
            signal_sem(semid,MUTEX);
            break;
        }

        data->buffer[data->in]=num;

        printf("Producer produced: %d\n",num);

        data->in=(data->in+1)%SIZE;

        signal_sem(semid,MUTEX);
        signal_sem(semid,FULL);

        i++;
    }

    data->shutdown=1;
    data->consumer_active=0;

    if(process_alive(data->consumer_pid))
        kill(data->consumer_pid,SIGUSR1);

    signal_sem(semid,EMPTY);
    signal_sem(semid,FULL);
    signal_sem(semid,MUTEX);

    shmdt(data);

    printf("\nProducer complete.\n");

    return 0;
}