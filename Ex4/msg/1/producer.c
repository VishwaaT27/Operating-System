#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
struct Message
{
    long type;
    char text[100];
};
int main()
{
    key_t key;
    int msgid;
    struct Message msg;
    key = ftok(".", 'A');
    msgid = msgget(key, IPC_CREAT | 0666);
    msg.type = 1;
    printf("Producer: Enter a message: ");
    fgets(msg.text, 100, stdin);
    msgsnd(msgid, &msg, sizeof(msg.text), 0);
    printf("Producer: Message sent.\n");
    return 0;
}