#include"head.h"
#include<math.h>

Clause2* root3, * rear3;//子句链表的头指针和尾指针
Literal2** nhead3, ** ntail3;//将相同的变元串成一个链表acc,nhead为表头节点
int* pre, * flag;
/*int* tfreq, * ffreq;//记录正文字和反文字出现的频率*/

void ParseCnf3(char* filename);
void ReadCnf3(char* filename);
void PrintCnf3();
void FreeCnf3();
void InitFomula3();
void InitAcc3();
void CreateClause3();
void prepro(FILE *fp);

void ParseCnf3(char* filename)
//调用ReadCnf3和PrintCnf3两个函数解析cnf算例文件
{
	ReadCnf3(filename);
	//PrintCnf3();
}

void ReadCnf3(char* filename)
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
	InitFomula3();
	InitAcc3();
	pre = (int*)malloc((clause_num + 1) * sizeof(int));//储存单子句里的文字
	flag = (int*)malloc((literal_num + 1) * sizeof(int));//标记某一文字是否出现
	/*tfreq = (int*)malloc((literal_num + 1) * sizeof(int));
	ffreq = (int*)malloc((literal_num + 1) * sizeof(int));*/
	/*for (i = 1; i <= literal_num; i++)
		tfreq[i] = ffreq[i] = 0;*/
	for (i = 1; i <= clause_num; i++)
	{
		prepro(fp);
		if (pre[1] == 0)
			continue;
		CreateClause3();//rear指向当前创建的子句
		Literal2* tail = rear3->first;//当前子句链表的尾指针
		int j;
		for(j=1;pre[j];j++)
		{
			Literal2* f = (Literal2*)malloc(sizeof(Literal2));//创建一个文字节点
			f->num = pre[j];
			tail->right = f, f->left = tail;
			tail = f;
			rear3->len++;
			tail->right = NULL;
			//在子句链表尾部插入新增文字节点
			int val = abs(pre[j]);
			ntail3[val]->down = f, f->up = ntail3[val];
			f->down = NULL;
			f->fa = rear3;
			ntail3[val] = f;
			//在acc链表中插入新增文字节点
			/*if (pre[j] > 0)
				tfreq[pre[j]]++;
			else
				ffreq[-pre[j]]++;*/
		}
	}
	free(pre);
	free(flag);
	fclose(fp);
}

void prepro(FILE* fp)
//读取文件内容，储存目前单子句中的文字，剔除重复文字和相反文字，保证同一个文字只在子句中出现一次
{
	int tmp=1, i;
	for (i = 0; i <= literal_num; i++)
		flag[i] = 0;//初始化
	for (i = 1; tmp; i++)
	{
		fscanf_s(fp, "%d", &tmp);
		if (flag[abs(tmp)] == 0)//文字第一次出现
		{
			pre[i] = tmp;
			flag[abs(tmp)] = tmp > 0 ? 1 : -1;
		}
		else 
		{
			if (tmp * flag[abs(tmp)] > 0)//重复文字
				i--;//不予存入
			else//相反文字，删除子句
			{
				pre[1] = 0;
				while(tmp)
					fscanf_s(fp, "%d", &tmp);//把剩余的子句读完，然后抛弃
				return;
			}
		}
	}
}

void PrintCnf3()
//输出储存在邻接表中的cnf文件，实现对其正确性的验证
{
	Clause2* pc = root3->next;//让子句指针指向第一个子句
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

void FreeCnf3()
//释放邻接表的节点空间
{
	Clause2* pc = root3->next, * pc_pre;//让子句指针指向第一个子句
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
	free(root3);
	int i;
	for (i = 1; i <= literal_num; i++)
		free(nhead3[i]);//释放acc链表的表头节点
	printf("空间释放成功!\n");
}

void InitFomula3()
//为子句链表创建表头节点，完成公式初始化
{
	root3 = (Clause2*)malloc(sizeof(Clause2));
	rear3 = root3;
	root3->next = NULL;
}

void InitAcc3()
//初始化acc链表，即连接相同变元的纵向链表
{
	nhead3 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	ntail3 = (Literal2**)malloc((literal_num + 1) * sizeof(Literal2*));
	//由于变元个数事先未知，因此动态分配内存空间
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		nhead3[i] = (Literal2*)malloc(sizeof(Literal2));//创建表头节点
		ntail3[i] = nhead3[i];
		nhead3[i]->down = NULL;
	}
}

void CreateClause3()
//创建子句并插入到子句链表表尾
{
	Clause2* f = (Clause2*)malloc(sizeof(Clause2));
	f->next = NULL;
	rear3->next = f, f->pre = rear3;
	rear3 = f;
	f->first = (Literal2*)malloc(sizeof(Literal2));//创建子句的表头节点
	f->len = 0;
	f->del = 0;
}