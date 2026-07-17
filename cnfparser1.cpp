#include"head.h"

int literal_num, clause_num;
Clause* root, * rear;//子句链表的头指针和尾指针

void ParseCnf(char* filename);
void ReadCnf(char* filename);
void PrintCnf();
void FreeCnf();
void InitFomula();
void CreateClause();

void ParseCnf(char* filename)
//调用ReadCnf和PrintCnf两个函数解析cnf算例文件
{
	ReadCnf(filename);
	//PrintCnf();
}

void ReadCnf(char* filename)
//读取cnf算例文件，基于一定的物理结构，建立公式的内部表示
{
	FILE *fp;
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
	} while (s[0]=='c'||s[0] != 'p');//跳过注释
	int i;
	literal_num = clause_num = 0;
	for (i = 6; s[i] != ' '; i++)//逐个读取数字获取变元数目
		literal_num = literal_num * 10 + s[i] - '0';
	for (i=i+1; s[i] != '\n'; i++)//逐个读取数字获取子句数目
		clause_num = clause_num * 10 + s[i] - '0';
	InitFomula();
	for (i = 1; i <= clause_num; i++)
	{
		CreateClause();//rear指向当前创建的子句
		int tmp;//临时储存变元编号
		Literal* tail=rear->first;//当前子句链表的尾指针
		fscanf_s(fp, "%d", &tmp);
		while(tmp)
		{
			Literal* f = (Literal*)malloc(sizeof(Literal));//创建一个文字节点
			f->num = tmp;
			tail->next = f;
			tail = f;
			rear->len++;
			tail->next = NULL;
			fscanf_s(fp, "%d", &tmp);
		}
	}
	fclose(fp);
}

void PrintCnf()
//输出储存在邻接表中的cnf文件，实现对其正确性的验证
{
	Clause* pc=root->next;//让子句指针指向第一个子句
	printf("p cnf %d %d\n", literal_num, clause_num);
	while (pc)
	{
		Literal* pl=pc->first->next;//文字指针指向当前子句第一个文字
		while (pl)
		{
			printf("%d ", pl->num);
			pl = pl->next;
		}
		printf("子句长度%d%c\n",pc->len,pc->len==1?'*':' ');
		pc = pc->next;
	}
}

void FreeCnf()
//释放邻接表的节点空间
{
	Clause* pc = root->next,*pc_pre;//让子句指针指向第一个子句
	while (pc)
	{
		Literal* pl = pc->first,*pl_pre;//文字指针指向当前子句第一个文字
		while (pl)
		{
			pl_pre = pl;
			pl = pl->next;
			free(pl_pre);
		}
		pc_pre = pc;
		pc = pc->next;
		free(pc_pre);
	}
	free(root);
	printf("空间释放成功!\n");
}

void InitFomula()
//为子句链表创建表头节点，完成公式初始化
{
	root = (Clause*)malloc(sizeof(Clause));
	root->next=NULL;
	rear = root;
}

void CreateClause()
//创建子句并插入到子句链表表尾
{
	Clause* f = (Clause*)malloc(sizeof(Clause));
	f->next = NULL;
	f->first= (Literal*)malloc(sizeof(Literal));//创建子句的表头节点
	f->len = 0;
	rear->next = f;
	rear = f;
}