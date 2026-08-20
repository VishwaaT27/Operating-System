#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <unistd.h>
#include <sys/wait.h>
struct Student
{
    long type;
    int marks[5];
};
int main()
{
    struct Student student;
    int i, total = 0, msgid;
    float average;
    char grade;
    key_t key = ftok(".", 'A');
    msgid = msgget(key, IPC_CREAT | 0666);
    if (fork() == 0)
    {
        /* Producer */
        student.type = 1;
        printf("Enter marks for 5 subjects:\n");
        for (i = 0; i < 5; i++)
        {
            printf("Subject %d: ", i + 1);
            scanf("%d", &student.marks[i]);
        }
        msgsnd(msgid, &student, sizeof(student.marks), 0);
        printf("Producer: Marks sent.\n");
    }
    else
    {
        /* Consumer */
        wait(NULL);
        msgrcv(msgid, &student, sizeof(student.marks), 1, 0);
        printf("\n--- Grade Sheet ---\n");
        for (i = 0; i < 5; i++)
        {
            printf("Subject %d: %d\n", i + 1, student.marks[i]);
            total += student.marks[i];
        }
        average = total / 5.0;
        if (average >= 90) grade = 'A';
        else if (average >= 80) grade = 'B';
        else if (average >= 70) grade = 'C';
        else if (average >= 60) grade = 'D';
        else grade = 'F';
        printf("Total = %d\n", total);
        printf("Average = %.2f\n", average);
        printf("Grade = %c\n", grade);
        msgctl(msgid, IPC_RMID, NULL);
    }
    return 0;
}