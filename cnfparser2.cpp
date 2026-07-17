#include"head.h"
#include<math.h>

Clause2* root2, * rear2;//子句链表的头指针和尾指针
Literal2** nhead, ** ntail;//将相同的变元串成一个链表acc,nhead为表头节点

void ParseCnf2(char* filename);
void ReadCnf2(char* filename);
void PrintCnf2();
void FreeCnf2();
void InitFomula2();
void InitAcc();
void CreateClause2();

void ParseCnf2(char* filename)
//调用ReadCnf和PrintCnf两个函数解析cnf算例文件
{
	ReadCnf2(filename);
	//PrintCnf2();
}

void ReadCnf2(char* filename)
//读取cnf算例文件，基于一定的物理结构，建立公式的内部表示
{
	FILE* fp;
	fopen_s(&fp, filename, "r");
	if (fp == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	char s[1027];//文本文件一行最多1024个字符
	do
	{
		fgets(s, 1027, fp);
	} while (s[0] == 'c'||s[0]!='p');//跳过注释
	int i;
	literal_num = clause_num = 0;
	for (i = 6; s[i] != ' '; i++)//逐个读取数字获取变元数目
		literal_num = literal_num * 10 + s[i] - '0';
	for (i = i + 1; s[i] != '\n'; i++)//逐个读取数字获取子句数目
		clause_num = clause_num * 10 + s[i] - '0';
	InitFomula2();
	InitAcc();
	for (i = 1; i <= clause_num; i++)
	{
		CreateClause2();//rear指向当前创建的子句
		int tmp;//临时储存变元编号
		Literal2* tail = rear2->first;//当前子句链表的尾指针
		fscanf_s(fp, "%d", &tmp);
		while (tmp)
		{
			Literal2* f = (Literal2*)malloc(sizeof(Literal2));//创建一个文字节点
			f->num = tmp;
			tail->right = f,f->left=tail;
			tail = f;
			rear2->len++;
			tail->right = NULL;
			//在子句链表尾部插入新增文字节点
			int val = abs(tmp);
			ntail[val]->down = f, f->up = ntail[val];
			f->down = NULL;
			f->fa = rear2;
			ntail[val] = f;
			//在acc链表中插入新增文字节点
			fscanf_s(fp, "%d", &tmp);
		}
	}
	fclose(fp);
}

void PrintCnf2()
//输出储存在邻接表中的cnf文件，实现对其正确性的验证
{
	Clause2* pc = root2->next;//让子句指针指向第一个子句
	printf("p cnf %d %d\n", literal_num, clause_num);
	while (pc)
	{
		Literal2* pl = pc->first->right;//文字指针指向当前子句第一个文字
		while (pl)
		{
			printf("%d ", pl->num);
			pl = pl->right;
		}
		printf("子句长度%d%c\n", pc->len, pc->len == 1 ? '*' : ' ');
		pc = pc->next;
	}
}

void FreeCnf2()
//释放邻接表的节点空间
{
	Clause2* pc = root2->next, * pc_pre;//让子句指针指向第一个子句
	while (pc)
	{
		Literal2* pl = pc->first, * pl_pre;//文字指针指向当前子句第一个文字
		while (pl)
		{
			pl_pre = pl;
			pl = pl->right;
			free(pl_pre);
		}
		pc_pre = pc;
		pc = pc->next;
		free(pc_pre);
	}
	free(root2);
	int i;
	for (i = 1; i <= literal_num; i++)
		free(nhead[i]);//释放acc链表的表头节点
	printf("空间释放成功!\n");
}

void InitFomula2()
//为子句链表创建表头节点，完成公式初始化
{
	root2 = (Clause2*)malloc(sizeof(Clause2));
	rear2 = root2;
	root2->next = NULL;
}

void InitAcc()
//初始化acc链表，即连接相同变元的纵向链表
{
	nhead = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	ntail = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	//由于变元个数事先未知，因此动态分配内存空间
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		nhead[i] = (Literal2*)malloc(sizeof(Literal2));//创建表头节点
		ntail[i] = nhead[i];
		nhead[i]->down = NULL;
	}
}

void CreateClause2()
//创建子句并插入到子句链表表尾
{
	Clause2* f = (Clause2*)malloc(sizeof(Clause2));
	f->next = NULL;
	rear2->next = f, f->pre = rear2;
	rear2 = f;
	f->first = (Literal2*)malloc(sizeof(Literal2));//创建子句的表头节点
	f->len = 0;
	f->del = 0;
}