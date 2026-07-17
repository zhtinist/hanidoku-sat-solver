#include"head.h"
#include<math.h>

Clause2* root0, * rear0;//子句链表的头指针和尾指针
Literal2** nhead0, ** ntail0;//将相同的变元串成一个链表acc,nhead为表头节点
int* pre0, * flag0;//用于cnf公式预处理的数组

void ReadCnf0(char* filename);
void FreeCnf0();
void InitFomula0();
void InitAcc0();
void CreateClause0();
void prepro0(FILE* fp);

void ReadCnf0(char* filename)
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

	InitFomula0();//创建表头节点，初始化公式
	InitAcc0();//创建表头节点，初始化列链表
	pre0 = (int*)malloc((clause_num + 1) * sizeof(int));//储存单子句里的文字
	flag0 = (int*)malloc((literal_num + 1) * sizeof(int));//标记某一文字是否出现

	for (i = 1; i <= clause_num; i++)
	{
		prepro0(fp);//对cnf公式预处理，删除永真的子句，消除重复出现的文字
		if (pre0[1] == 0)//永真，子句不予储存
			continue;
		CreateClause0();//初始化行链表，令rear指向当前创建的子句
		Literal2* tail = rear0->first;//当前子句链表的尾指针
		int j;
		for (j = 1; pre0[j]; j++)
		{
			Literal2* f = (Literal2*)malloc(sizeof(Literal2));//创建一个文字节点
			f->num = pre0[j];
			tail->right = f, f->left = tail;
			tail = f;
			rear0->len++;
			tail->right = NULL;
			//在行链表尾部插入新增文字节点
			int val = abs(pre0[j]);
			ntail0[val]->down = f, f->up = ntail0[val];
			f->down = NULL;
			f->fa = rear0;
			ntail0[val] = f;
			//在列链表中插入新增文字节点
		}
	}
	free(pre0);
	free(flag0);
	fclose(fp);
}

void prepro0(FILE* fp)
//读取文件内容，储存目前单子句中的文字，剔除重复文字和相反文字，保证同一个文字只在子句中出现一次
{
	int tmp = 1, i;
	for (i = 0; i <= literal_num; i++)
		flag0[i] = 0;//初始化
	for (i = 1; tmp; i++)
	{
		fscanf_s(fp, "%d", &tmp);
		if (flag0[abs(tmp)] == 0)//文字第一次出现
		{
			pre0[i] = tmp;
			flag0[abs(tmp)] = tmp > 0 ? 1 : -1;
		}
		else
		{
			if (tmp * flag0[abs(tmp)] > 0)//重复文字
				i--;//不予存入
			else//相反文字，删除子句
			{
				pre0[1] = 0;
				while (tmp)
					fscanf_s(fp, "%d", &tmp);//把剩余的子句读完，然后抛弃
				return;
			}
		}
	}
}

void FreeCnf0()
//释放邻接表的节点空间
{
	Clause2* pc = root0->next, * pc_pre;//让子句指针指向第一个子句
	while (pc)//遍历所有子句
	{
		Literal2* pl = pc->first, * pl_pre;//文字指针指向当前子句第一个文字
		while (pl)//遍历子句里的所有文字
		{
			pl_pre = pl;
			pl = pl->right;
			free(pl_pre);
		}
		pc_pre = pc;
		pc = pc->next;
		free(pc_pre);
	}
	free(root0);
	int i;
	for (i = 1; i <= literal_num; i++)
		free(nhead0[i]);//释放acc链表的表头节点
}

void InitFomula0()
//为子句链表创建表头节点，完成公式初始化
{
	root0 = (Clause2*)malloc(sizeof(Clause2));
	rear0 = root0;
	root0->next = NULL;
}

void InitAcc0()
//初始化acc链表，即连接相同变元的纵向链表
{
	nhead0 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	ntail0 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	//由于变元个数事先未知，因此动态分配内存空间
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		nhead0[i] = (Literal2*)malloc(sizeof(Literal2));//创建表头节点
		ntail0[i] = nhead0[i];
		nhead0[i]->down = NULL;
	}
}

void CreateClause0()
//创建子句并插入到子句链表表尾
{
	Clause2* f = (Clause2*)malloc(sizeof(Clause2));//新的子句结点
	f->next = NULL;
	rear0->next = f, f->pre = rear0;
	rear0 = f;//新节点插入列链表
	f->first = (Literal2*)malloc(sizeof(Literal2));//创建文字的表头节点
	f->len = 0;
	f->del = 0;
}