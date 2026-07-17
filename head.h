#ifndef HEAD_H
#define HEAD_H
/*保证头文件不会被重复定义*/

#include<stdio.h>
#include<stdlib.h>
/*包含库函数*/

#define TRUE 1//找到一组解
#define FALSE 0//问题无解
#define GOON 2//子句仍需继续化简
#define EXCEED -1//运行超时
/*函数结果状态代码*/
#define MAX_TIME (30*60*1e3)
/*程序执行时间上限，单位毫秒*/

typedef int status;
/*函数返回值定义*/

typedef struct Literal//文字节点
{
	int num;//变元编号
	struct Literal* next;//指向下一个变元节点
}Literal;
typedef struct Clause//子句节点
{
	Literal* first;//指向该子句的第一个变元
	struct Clause* next;//指向下一个子句
	int len;//子句长度
}Clause;

typedef struct Literal2//文字节点
{
	int num;//变元编号
	struct Literal2* left;//指向子句链表中的前一个变元节点
	struct Literal2* right;//指向子句链表中的下一个变元节点
	struct Literal2* up;//指向acc链表中的上一个变元节点
	struct Literal2* down;//指向acc链表中的下一个变元节点
	struct Clause2* fa;//指向其子句节点
}Literal2;
typedef struct Clause2//子句节点
{
	Literal2* first;//指向该子句的第一个变元
	struct Clause2* pre;//指向前一个子句
	struct Clause2* next;//指向下一个子句
	int len;//子句长度
	int del;//标记是否被删
}Clause2;

extern Clause2* root0, * rear0;//子句链表的头指针和尾指针
extern Clause* root, * rear;//子句链表的头指针和尾指针
extern Clause2* root2, * rear2;//子句链表的头指针和尾指针
extern Clause2* root3, * rear3;//子句链表的头指针和尾指针
extern Clause2* root4, * rear4;//子句链表的头指针和尾指针
extern Literal2** nhead0, ** ntail0;//将相同的变元串成一个链表acc,nhead为表头节点
extern Literal2** nhead, ** ntail;//将相同的变元串成一个链表acc,nhead为表头节点
extern Literal2** nhead3, ** ntail3;//将相同的变元串成一个链表acc,nhead为表头节点
extern Literal2** nhead4, ** ntail4;//将相同的变元串成一个链表acc,nhead为表头节点
extern int literal_num, clause_num;

typedef struct del_save2//存储被删除的节点，回溯时恢复
{
	int tag;//1表示子句节点，2表示文字节点
	union  cur//删除节点指针
	{
		Clause2* clau;
		Literal2* liter;
	}pcur;
	struct del_save2* next;
}del_save2;
/*全局变量声明*/

void ReadCnf0(char* filename);
int DpllSolve0(char* filename,int mul);
void FreeCnf0();

void ParseCnf(char* filename);
void ReadCnf(char* filename);
void PrintCnf();
double DpllSolve(char *filename);
void FreeCnf();

void ParseCnf2(char* filename);
void ReadCnf2(char* filename);
void PrintCnf2();
double DpllSolve2(char* filename);
void FreeCnf2();

void ParseCnf3(char* filename);
void ReadCnf3(char* filename);
void PrintCnf3();
double DpllSolve3(char* filename);
void FreeCnf3();

void ParseCnf4(char* filename);
void ReadCnf4(char* filename);
void PrintCnf4();
double DpllSolve4(char* filename);
void FreeCnf4();

void InitMap(int fixed);
int Num(int x, int y, int n);
void control();
void print_map();
/*函数声明*/

#endif