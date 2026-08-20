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
    int msgid, i , count = 0;
    struct Message msg;
    key = ftok(".", 'A');
    msgid = msgget(key, 0666);
    msgrcv(msgid, &msg, sizeof(msg.text), 1, 0);
    printf("Consumer: Message received = %s", msg.text);
    for (i = 0; msg.text[i] != '\0'; i++) if (msg.text[i] == ' ' && msg.text[i + 1] != ' ') count++;
    if (strlen(msg.text) > 1) count++;
    printf("Consumer: Number of words = %d\n", count);
    msgctl(msgid, IPC_RMID, NULL);
    return 0;
}