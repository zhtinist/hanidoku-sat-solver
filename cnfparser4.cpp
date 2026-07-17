#include"head.h"
#include<math.h>

Clause2* root4, * rear4;//子句链表的头指针和尾指针
Literal2** nhead4, ** ntail4;//将相同的变元串成一个链表acc,nhead为表头节点
int* pre4, * flag4;

void ParseCnf4(char* filename);
void ReadCnf4(char* filename);
void PrintCnf4();
void FreeCnf4();
void InitFomula4();
void InitAcc4();
void CreateClause4();
void prepro4(FILE* fp);

void ParseCnf4(char* filename)
//调用ReadCnf3和PrintCnf3两个函数解析cnf算例文件
{
	ReadCnf4(filename);
	//PrintCnf4();
}

void ReadCnf4(char* filename)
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
	} while (s[0] == 'c' || s[0] != 'p');//跳过注释
	int i;
	literal_num = clause_num = 0;
	for (i = 6; s[i] != ' '; i++)//逐个读取数字获取变元数目
		literal_num = literal_num * 10 + s[i] - '0';
	for (i = i + 1; s[i] != '\n'; i++)//逐个读取数字获取子句数目
		clause_num = clause_num * 10 + s[i] - '0';
	InitFomula4();//为子句链表创建表头节点
	InitAcc4();//为列链表创建表头节点
	pre4 = (int*)malloc((clause_num + 1) * sizeof(int));//储存单子句里的文字
	flag4 = (int*)malloc((literal_num + 1) * sizeof(int));//标记某一文字是否出现
	for (i = 1; i <= clause_num; i++)
	{
		prepro4(fp);
		if (pre4[1] == 0)
			continue;
		CreateClause4();//rear指向当前创建的子句
		Literal2* tail = rear4->first;//当前子句链表的尾指针
		int j;
		for (j = 1; pre4[j]; j++)
		{
			Literal2* f = (Literal2*)malloc(sizeof(Literal2));//创建一个文字节点
			f->num = pre4[j];
			tail->right = f, f->left = tail;
			tail = f;
			rear4->len++;
			tail->right = NULL;
			//在子句链表尾部插入新增文字节点
			int val = abs(pre4[j]);
			ntail4[val]->down = f, f->up = ntail4[val];
			f->down = NULL;
			f->fa = rear4;
			ntail4[val] = f;
			//在列链表中插入新增文字节点
		}
	}
	free(pre4);
	free(flag4);
	fclose(fp);
}

void prepro4(FILE* fp)
//读取文件内容，储存目前单子句中的文字，剔除重复文字和相反文字，保证同一个文字只在子句中出现一次
{
	int tmp = 1, i;
	for (i = 0; i <= literal_num; i++)
		flag4[i] = 0;//初始化
	for (i = 1; tmp; i++)
	{
		fscanf_s(fp, "%d", &tmp);
		if (flag4[abs(tmp)] == 0)//文字第一次出现
		{
			pre4[i] = tmp;//储存数组
			flag4[abs(tmp)] = tmp > 0 ? 1 : -1;//标记为已出现
		}
		else
		{
			if (tmp * flag4[abs(tmp)] > 0)//重复文字
				i--;//不予存入
			else//相反文字，删除子句
			{
				pre4[1] = 0;
				while (tmp)
					fscanf_s(fp, "%d", &tmp);//把剩余的子句读完，然后抛弃
				return;
			}
		}
	}
}

void PrintCnf4()
//输出储存在邻接表中的cnf文件，实现对其正确性的验证
{
	Clause2* pc = root4->next;//让子句指针指向第一个子句，遍历公式中的所有子句
	printf("p cnf %d %d\n", literal_num, clause_num);
	while (pc)
	{
		Literal2* pl = pc->first->right;//文字指针指向当前子句第一个文字，遍历公式中的所有文字
		while (pl)
		{
			printf("%d ", pl->num);
			pl = pl->right;
		}
		printf("子句长度%d%c\n", pc->len, pc->len == 1 ? '*' : ' ');
		pc = pc->next;
	}
}

void FreeCnf4()
//释放邻接表的节点空间
{
	Clause2* pc = root4->next, * pc_pre;//让子句指针指向第一个子句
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
	free(root4);
	int i;
	for (i = 1; i <= literal_num; i++)
		free(nhead4[i]);//释放acc链表的表头节点
}

void InitFomula4()
//为子句链表创建表头节点，完成公式初始化
{
	root4 = (Clause2*)malloc(sizeof(Clause2));
	rear4 = root4;
	root4->next = NULL;
}

void InitAcc4()
//初始化acc链表，即连接相同变元的纵向链表
{
	nhead4 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	ntail4 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	//由于变元个数事先未知，因此动态分配内存空间
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		nhead4[i] = (Literal2*)malloc(sizeof(Literal2));//创建表头节点
		ntail4[i] = nhead4[i];
		nhead4[i]->down = NULL;
	}
}

void CreateClause4()
//创建子句并插入到子句链表表尾
{
	Clause2* f = (Clause2*)malloc(sizeof(Clause2));
	f->next = NULL;
	rear4->next = f, f->pre = rear4;
	rear4 = f;
	f->first = (Literal2*)malloc(sizeof(Literal2));//创建子句的表头节点
	f->len = 0;
	f->del = 0;
}