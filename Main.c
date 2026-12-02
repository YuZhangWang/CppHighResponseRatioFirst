/*
 * @author: YuZhangWang
 * @date: 2022-02-13 17:30:58
 * @link: https://yuzhang.wang/
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MaximumJobCount 10
#define MaximumJobNameLength 31

typedef struct JobControlBlock
{
    char JobName[MaximumJobNameLength + 1];
    long MemoryRequired;
    int TapeRequired;
    int PrinterRequired;
    int WaitingTime;
    int EstimatedRuntime;
    int IsScheduled;
} JobControlBlock;

static void RemoveTrailingNewline(char* Text)
{
    const size_t TextLength = strlen(Text);
    if (TextLength > 0 && Text[TextLength - 1] == '\n')
    {
        Text[TextLength - 1] = '\0';
    }
}

static int ReadInteger(const char* PromptText, long MinimumValue, long MaximumValue, long* OutputValue)
{
    char InputText[128];
    while (1)
    {
        printf("%s", PromptText);
        if (fgets(InputText, sizeof(InputText), stdin) == NULL)
        {
            return 0;
        }

        RemoveTrailingNewline(InputText);
        char* EndPointer = NULL;
        errno = 0;
        const long Value = strtol(InputText, &EndPointer, 10);
        while (EndPointer != NULL && isspace((unsigned char)*EndPointer))
        {
            EndPointer++;
        }

        if (errno == 0 && EndPointer != InputText && *EndPointer == '\0' && Value >= MinimumValue &&
            Value <= MaximumValue)
        {
            *OutputValue = Value;
            return 1;
        }

        printf("输入无效，请输入 %ld 到 %ld 之间的整数。\n", MinimumValue, MaximumValue);
    }
}

static int ReadJobName(char* JobName)
{
    char InputText[128];
    while (1)
    {
        printf("作业名：");
        if (fgets(InputText, sizeof(InputText), stdin) == NULL)
        {
            return 0;
        }

        RemoveTrailingNewline(InputText);
        if (strchr(InputText, ' ') == NULL && InputText[0] != '\0' && strlen(InputText) <= MaximumJobNameLength)
        {
            strcpy(JobName, InputText);
            return 1;
        }

        printf("作业名不能为空、不能包含空格，且不能超过 %d 个字符。\n", MaximumJobNameLength);
    }
}

static double CalculateResponseRatio(const JobControlBlock* Job)
{
    return (double)(Job->WaitingTime + Job->EstimatedRuntime) / (double)Job->EstimatedRuntime;
}

static void ScheduleJobs(JobControlBlock* Jobs, int JobCount, long AvailableMemory, int AvailableTapes,
                         int AvailablePrinters)
{
    int ScheduledCount = 0;
    while (ScheduledCount < JobCount)
    {
        int SelectedIndex = -1;
        double HighestResponseRatio = -1.0;

        for (int Index = 0; Index < JobCount; Index++)
        {
            if (Jobs[Index].IsScheduled)
            {
                continue;
            }

            const int CanRun = Jobs[Index].MemoryRequired <= AvailableMemory &&
                               Jobs[Index].TapeRequired <= AvailableTapes &&
                               Jobs[Index].PrinterRequired <= AvailablePrinters;
            if (!CanRun)
            {
                continue;
            }

            const double ResponseRatio = CalculateResponseRatio(&Jobs[Index]);
            if (ResponseRatio > HighestResponseRatio)
            {
                HighestResponseRatio = ResponseRatio;
                SelectedIndex = Index;
            }
        }

        if (SelectedIndex < 0)
        {
            printf("当前资源不足，已调度 %d 个作业，其余作业无法继续。\n", ScheduledCount);
            return;
        }

        JobControlBlock* SelectedJob = &Jobs[SelectedIndex];
        printf("%d. 选中的作业：%s，响应比：%.3f\n", ScheduledCount + 1, SelectedJob->JobName, HighestResponseRatio);

        AvailableMemory -= SelectedJob->MemoryRequired;
        AvailableTapes -= SelectedJob->TapeRequired;
        AvailablePrinters -= SelectedJob->PrinterRequired;
        SelectedJob->IsScheduled = 1;
        ScheduledCount++;

        for (int Index = 0; Index < JobCount; Index++)
        {
            if (!Jobs[Index].IsScheduled)
            {
                Jobs[Index].WaitingTime += SelectedJob->EstimatedRuntime;
            }
        }
    }

    printf("全部作业调度完成。\n");
}

int main(void)
{
    JobControlBlock Jobs[MaximumJobCount];
    int JobCount = 0;

    printf("请输入作业。作业名输入 END 时停止。\n");
    while (JobCount < MaximumJobCount)
    {
        JobControlBlock* Job = &Jobs[JobCount];
        if (!ReadJobName(Job->JobName))
        {
            return 1;
        }
        if (strcmp(Job->JobName, "END") == 0)
        {
            break;
        }

        long Value = 0;
        if (!ReadInteger("作业大小（KB）：", 1, LONG_MAX, &Value))
        {
            return 1;
        }
        Job->MemoryRequired = Value;
        if (!ReadInteger("磁带机数：", 0, INT_MAX, &Value))
        {
            return 1;
        }
        Job->TapeRequired = (int)Value;
        if (!ReadInteger("打印机数：", 0, INT_MAX, &Value))
        {
            return 1;
        }
        Job->PrinterRequired = (int)Value;
        if (!ReadInteger("已等待时间：", 0, INT_MAX, &Value))
        {
            return 1;
        }
        Job->WaitingTime = (int)Value;
        if (!ReadInteger("估计运行时间：", 1, INT_MAX, &Value))
        {
            return 1;
        }
        Job->EstimatedRuntime = (int)Value;
        Job->IsScheduled = 0;
        JobCount++;
    }

    if (JobCount == 0)
    {
        printf("没有输入任何作业。\n");
        return 0;
    }

    ScheduleJobs(Jobs, JobCount, 65536L, 4, 2);
    return 0;
}
