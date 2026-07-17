/*用于求解数独的SAT求解器，不会自动输出求解时间、分支次数等信息；
读取hanidoku.cnf数独算例文件，将答案输入至ans.res文件*/
#include"head.h"
#include<string.h>
#include<math.h>
#include<time.h>
#define DEBUG 0
#define CHECK 0
#define MAX_TIME (1e3*10)//程序执行时间上限，单位毫秒

int* ans0, op0 = 0, cnt0 = 0,*solu;//储存答案的数组
int* single_clause0;//队列储存单子句
int qhead0, qtail0;
clock_t start0, end0;
int* inq0;//标记某一单子句是否入队,0表示未入队，-1表示反文字入队，1表示正文字入队
int cntans = 0,MUL=0;//记录解的个数
char* str;//储存文件名，以便所有函数都能访问

void Init0();
void find_single0();
int DpllSolve0(char* filename,int mul);
status DPLL0();
void ChooseOp0();
void back0(del_save2* h);
status SingleOperate0(del_save2*& h);
void RemoveClause0(del_save2*& h, Clause2* now);
void RemoveLiteral0(del_save2*& h, Literal2* now);
void AddClause0();
status check0();
void FileSave0(int flag, double t);

void Init0()
//初始化储存单子句的队列、储存答案的数组和标记已进队单子句的数组
{
	cnt0 = 0, op0 = 0,cntans=0;//全局变量，解的个数初始化
	single_clause0 = (int*)malloc((clause_num + literal_num) * sizeof(int));
	//根据子句个数申请对应内存空间
	qhead0 = -1, qtail0 = -1;
	ans0 = (int*)malloc((literal_num + 1) * sizeof(int));
	solu= (int*)malloc((literal_num + 1) * sizeof(int));
	inq0 = (int*)malloc((literal_num + 1) * sizeof(int));
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		ans0[i] = 0;//数组初始化
		inq0[i] = 0;
	}
}

void find_single0()
//遍历子句节点寻找单子句
{
	Clause2* p = root0->next;
	while (p)
	{
		if (p->len == 1)
		{
			int sin = p->first->right->num;
			if (sin * inq0[abs(sin)] > 0)//重复进队
			{
				p = p->next;
				continue;
			}
			single_clause0[++qtail0] = sin;//识别单子句
			if (sin > 0)//防止同一单子句重复进队
				inq0[sin] = 1;
			else
				inq0[-sin] = -1;
		}
		p = p->next;
	}
}

int DpllSolve0(char* filename,int mul)
//基于DPLL过程实现一个SAT求解器,返回算例求解时间
{
	str = filename, MUL = mul;//是否开启多解模式
	Init0();
	find_single0();
	start0 = clock();//开始时间
	DPLL0();
	end0 = clock();//结束时间
	double t = -1;
	t = (double)(end0 - start0) / CLOCKS_PER_SEC * 1000;
	FileSave0(cntans ? TRUE : FALSE, t);
	//printf("一共%d个解\n",cntans);
	return cntans;
}

void ChooseOp0()
//按某种策略选取变元进行赋值
{
	int min = literal_num + 1;
	Clause2* f;
	for (f = root0->next; f; f = f->next)
	{
		if (f->len < min)
		{
			op0 = f->first->right->num;
			if (f->len == 2)
				return;
			min = f->len;
		}
	}
}

status DPLL0()
//DPLL算法
{
	int flag, tmp = op0;//临时储存上一次的变元选择
	del_save2* h = NULL;//头指针指向所删节点链栈
	while (qhead0 < qtail0)//当子句集中含有单子句时，利用规则化简
	{
		flag = SingleOperate0(h);
#if DEBUG
		printf("\n一次单子句操作\n"); //PrintCnf0();
#endif
		if (flag == TRUE)
		{
			cntans++;//记录解的个数
			if (check0())
			{
				// printf("答案正确\n");
				int i;
				for (i = 1; i <= literal_num; i++)
					solu[i] = ans0[i];//复制答案，以免覆盖
			}
			else
				exit(-1);
			if (!MUL||cntans==2)
				return TRUE;
			else
				flag=FALSE;//强行让程序执行下一分支
		}
		if (flag == FALSE)
		{
			if (op0 != 0)//非第一层
			{
				back0(h);//复原为上一步选择前的子句集
#if DEBUG
				//PrintCnf0(); 
				printf("\n冲突，回溯\n\n");
#endif
			}
			return FALSE;
		}
	}
	cnt0++; //if (!(cnt0 % 100))	printf("%d\n", cnt0);
	ChooseOp0();//按某种策略选取变元
	AddClause0();//根据变元添加单子句
#if DEBUG
	printf("\nop=%d\n\n", op4);
#endif
	flag = DPLL0();
	if (flag == FALSE)
	{
		op0 = -op0;
		AddClause0();//根据变元的反文字添加单子句
		flag = DPLL0();
		if (flag == FALSE)
		{
			op0 = tmp;//op也要回溯!!!
			if (op0 != 0)//非第一层
				back0(h);//别忘了还有一种情况需要回溯
		}
	}
	return flag;
}

status SingleOperate0(del_save2*& h)
//利用单子句化简子句集
{
#if DEBUG
	int t;
	printf("目前单子句：");
	for (t = qhead0 + 1; t <= qtail0; t++)
		printf("%d ", single_clause0[t]);
	printf("\n");
#endif
	int tmp = single_clause0[++qhead0];
	Literal2* p = nhead0[abs(tmp)]->down;//令p指向L所在的acc链表，遍历所有L出现的节点
#if DEBUG
	printf("使用单子句：%d\n", tmp);
#endif
	ans0[abs(tmp)] = tmp > 0 ? 1 : 0;//会被覆盖，回溯时不用考虑
	//遍历子句集，删除带有tmp的子句，删除tmp的反文字
	while (p)
	{
		if (p->fa->del)//若该行被删，跳过
		{
			p = p->down;
			continue;
		}
		if (p->num == tmp)//子句中包含L
			RemoveClause0(h, p->fa);//删除包含L的子句链表
		if (p->num == -tmp)//子句包含反L
		{
			RemoveLiteral0(h, p);//删除子句节点
			p->fa->len--;
			if (p->fa->len == 0)//出现空子句
				return FALSE;
			int sin = p->fa->first->right->num;//单子句中的文字
			if (p->fa->len == 1)//出现单子句
			{
				if (sin > 0 && inq0[sin] != 1)//第一次入队
				{
					inq0[sin] = 1;
					single_clause0[++qtail0] = sin;
				}
				if (sin < 0 && inq0[-sin] != -1)//第一次入队
				{
					inq0[-sin] = -1;
					single_clause0[++qtail0] = sin;
				}
			}
			//注意语句放置的位置，保证只记录新出现的单子句
		}
		p = p->down;
	}
	if (root0->next == NULL)//子句集为空
		return TRUE;
	return GOON;
}

void RemoveClause0(del_save2*& h, Clause2* now)
//移除子句节点
{
	del_save2* f = (del_save2*)malloc(sizeof(del_save2));
	//创建新节点储存删除节点信息
	f->tag = 1;
	f->pcur.clau = now;
	f->next = h;//头插法
	h = f;
	//在子句集中删除
	now->pre->next = now->next;
	if (now->next)
		now->next->pre = now->pre;
	now->del = 1;
}
void RemoveLiteral0(del_save2*& h, Literal2* now)
//移除文字节点
{
	del_save2* f = (del_save2*)malloc(sizeof(del_save2));
	//创建新节点储存删除节点信息
	f->tag = 2;
	f->pcur.liter = now;
	f->next = h;//头插法
	h = f;
	//在子句集中删除
	now->left->right = now->right;
	if (now->right)
		now->right->left = now->left;
}

void AddClause0()
//在选取变元op后增加一个仅包含op的单子句
{
	qhead0 = -1, qtail0 = -1;//此时队列必然为空
	single_clause0[++qtail0] = op0;//将该节点加入单子句集
	int i;
	for (i = 1; i <= literal_num; i++)
		inq0[i] = 0;//此时队列里只有op0
	if (op0 > 0)
		inq0[op0] = 1;
	else
		inq0[-op0] = -1;
}

void back0(del_save2* h)
//冲突发生后根据链表中的信息复原子句集，同时释放链表节点
{
	del_save2* p = h, * q;//指向第一个删除节点
	while (p)
	{
		if (p->tag == 1)//恢复一个子句节点
		{
			Clause2* f1 = p->pcur.clau;//指向待恢复节点
			f1->del = 0;
			f1->pre->next = f1;
			if (f1->next)
				f1->next->pre = f1;
		}
		else//恢复一个文字节点
		{
			Literal2* f2 = p->pcur.liter;//指向待恢复节点
			f2->left->right = f2;
			if (f2->right)
				f2->right->left = f2;
			f2->fa->len++;
		}
		q = p, p = p->next;
		free(q);
	}
}

status check0()
{
	ReadCnf4(str);//临时借用版本四的数据结构，以便检查完毕后继续搜索答案
#if CHECK
	printf("\n");
	int i;
	for (i = 1; i <= literal_num; i++)
		printf("%d ", ans0[i]);
	printf("\n");
#endif
	Clause2* p1;
	Literal2* p2;
	for (p1 = root4->next; p1; p1 = p1->next)
	{
		int tmp = 0;
		for (p2 = p1->first->right; p2; p2 = p2->right)
		{
			int val = p2->num > 0 ? ans0[p2->num] : !ans0[-p2->num];
/*#if CHECK
			printf("%d ", val);
#endif*/
			if (val == 1)
			{
				tmp = 1;
				break;
			}
		}
/*#if CHECK
		printf("\n");
#endif*/
		if (tmp == 0)
		{
			FreeCnf4();
			return FALSE;
		}
	}
#if CHECK
	printf("\n");
#endif
	FreeCnf4();
	return TRUE;
}

void FileSave0(int flag, double t)
{
	FILE* fp = NULL;
	fopen_s(&fp, "answer to hanidoku\\ans.res", "w");
	if (fp == NULL)
	{
		printf("file open error!\n");
		exit(-1);
	}
	fprintf(fp, "s %d", flag == TRUE ? 1 : flag == FALSE ? 0 : -1);
	fprintf(fp, "\nv");
	if (flag == TRUE)
	{
		int i;
		for (i = 1; i <= literal_num; i++)
			fprintf(fp, " %d", solu[i] > 0 ? i : -i);
	}
	fprintf(fp, "\nt %.0lf %d", t, cnt0);
	fclose(fp);
}
