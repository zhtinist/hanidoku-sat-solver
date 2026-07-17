/*原始版本的SAT求解器，采用了类似于邻接表的数据结构，每次选取第一个子句的第一个变元赋值*/
#include"head.h"
#include<string.h>
#include<math.h>
#include<time.h>
#define DEBUG 0
#define CHECK 0
#define LIMIT 1//是否对运行时间作限制

int* ans,op=0,cnt=0;//储存答案的数组
int *single_clause;//队列储存单子句
int qhead, qtail;
clock_t start, end;

typedef struct del_save//存储被删除的节点，回溯时恢复
{
	int tag;//1表示子句节点，2表示文字节点
	union  cur//删除节点指针
	{
		Clause* clau;
		Literal* liter;
	}pcur;
	union pre//前驱节点指针
	{
		Clause* clau;
		struct Liter
		{
			Clause* c;//储存文字所属子句以恢复原长度
			Literal* l;
		}liter;
	}ppre;
	struct del_save* next;
}del_save;

void InitQueue();
void find_single();
double DpllSolve(char *filename);
status DPLL1();
void ChooseOp();
void back(del_save* h);
status SingleOperate(del_save *&h);
void RemoveClause(Clause *pre,Clause *del_pre,del_save *&h);
void RemoveLiteral(Literal* last,Literal *del_last,del_save *&h,Clause *now);
void AddClause();
status check(char *filename);
void FileSave(int flag,char *filename,double t);
int check_time();//检查程序运行时间是否大于上限

void InitQueue()
//初始化储存单子句的队列
{
	single_clause = (int*)malloc((clause_num + literal_num) * sizeof(int));
	//根据子句个数申请对应内存空间
	qhead = -1, qtail = -1;
}

void find_single()
//遍历子句节点寻找单子句
{
	Clause* p = root->next;
	while (p)
	{
		if (p->len == 1)
			single_clause[++qtail] = p->first->next->num;//识别单子句
		p = p->next;
	}
}

double DpllSolve(char *filename)
//基于DPLL过程实现一个SAT求解器
{
	InitQueue();
	find_single();
	ans = (int*)malloc((literal_num+1) * sizeof(int));
	int i;
	for (i = 1; i <= literal_num; i++)
		ans[i] = 1;//数组初始化
	start = clock();//开始时间
	int flag=DPLL1();
	end = clock();//结束时间
	double t = -1;
	t = (double)(end - start) / CLOCKS_PER_SEC * 1000;
	if (flag == FALSE)
	{
		printf("无解\n");
		FileSave(flag,filename,t);
		printf("分支规则执行次数：%d\n用时：%lfms\n", cnt, t);
	}
	else
		if (flag == EXCEED)
		{
			printf("程序运行超时\n");
			FileSave(flag, filename, t);
			printf("分支规则执行次数：%d\n用时：%lfms\n", cnt, t);
		}
		else
			if (check(filename) == FALSE)
				printf("答案错误\n");
			else
			{
				printf("答案正确\n");
				FileSave(flag,filename,t);
				printf("分支规则执行次数：%d\n用时：%lfms\n", cnt, t);
			}
	printf("\n");
	return t;
}

void ChooseOp()
//按某种策略选取变元进行赋值
{
	op = root->next->first->next->num;//选取第一个子句的第一个变元作为待赋值的变元
}

status DPLL1()
//DPLL算法
{
#if LIMIT
	if (!check_time())
		return EXCEED;
#endif
	int flag, tmp = op;//临时储存上一次的变元选择
	del_save* h = NULL;//头指针指向所删节点链栈
	while (qhead < qtail)//当子句集中含有单子句时，利用规则化简
	{
		flag = SingleOperate(h);
#if DEBUG
		printf("\n一次单子句操作\n"); //PrintCnf();
#endif
		if (flag == TRUE)
			return TRUE;
		if (flag == FALSE)
		{
			if (op != 0)//非第一层
			{
				back(h);//复原为上一步选择前的子句集
#if DEBUG
				//PrintCnf(); 
				printf("\n冲突，回溯\n\n");
#endif
			}
			return FALSE;
		}
	}
	cnt++; //if (!(cnt % 10))	printf("%d\n", cnt);
	ChooseOp();//按某种策略选取变元
	AddClause();//根据变元添加单子句
	#if DEBUG
	printf("\nop=%d\n\n", op);
	#endif
	flag = DPLL1();
	if (flag == FALSE)
	{
		op = -op;
		AddClause();//根据变元的反文字添加单子句
		flag = DPLL1();
		if (flag == FALSE)
		{
			op = tmp;//op也要回溯!!!
			if (op != 0)//非第一层
				back(h);//别忘了还有一种情况需要回溯
		}
	}
	return flag;
}

status SingleOperate(del_save *&h)
//利用单子句化简子句集
{
#if DEBUG
	int t;
	printf("目前单子句：");
	for (t = qhead + 1; t <= qtail; t++)
		printf("%d ", single_clause[t]);
	printf("\n"); getchar();
#endif
	int delc,dell;//标记是否子句被删
	Clause *f,*pre,*del_pre;
	Literal *p,*last,*del_last;//令p指向L
	int tmp = single_clause[++qhead]; 
#if DEBUG
	printf("使用单子句：%d\n", tmp);
#endif
	ans[abs(tmp)] = tmp > 0 ? 1 : 0;//会被覆盖，回溯时不用考虑
	f = root->next,pre=root,del_pre=root;//f指向第一个子句
	//遍历子句集，删除带有p->num的子句，删除p->num的反文字
	while (f)
	{
		last = f->first,p=last->next,del_last=last;
		delc = 0;
		while (p)
		{
			dell = 0;
			if (p->num == tmp)//子句中包含L
			{
				RemoveClause(pre,del_pre,h);
				delc = 1;
				break;
			}
			if (p->num==-tmp)//子句包含反L
			{
				RemoveLiteral(last,del_last,h,f);
				dell = 1;
				f->len--;
				if (f->len == 1&&f->first->next->num!=-tmp)//出现单子句
					single_clause[++qtail] = f->first->next->num;
				//注意语句放置的位置，保证只记录新出现的单子句
				if (f->len == 0)//出现空子句
					return FALSE;
			}
			last = p;
			if (dell != 1)
				del_last = last;
			p = p->next;
		}
		pre = f;
		if (delc != 1)//未删除子句
			del_pre = f;//若删除子句，实际前驱节点不变
		f = f->next;
	}
	if (root->next == NULL)//子句集为空
		return TRUE;
	return GOON;
}

void RemoveClause(Clause* pre,Clause *del_pre,del_save *&h)
//移除子句节点
{
	del_save *f = (del_save*)malloc(sizeof(del_save));
	//创建新节点储存删除节点信息
	f->tag = 1;
	f->pcur.clau = pre->next;
	f->ppre.clau = pre;//标记用pre
	f->next=h;//头插法
	h = f;
	//在子句集中删除
	del_pre->next = del_pre->next->next;//删除用del_pre
}
void RemoveLiteral(Literal* last,Literal *del_last, del_save* &h,Clause* now)
//移除文字节点
{
	del_save* f = (del_save*)malloc(sizeof(del_save));
	//创建新节点储存删除节点信息
	f->tag = 2;
	f->pcur.liter = last->next;
	f->ppre.liter.l=last;
	f->ppre.liter.c = now;
	f->next = h;//头插法
	h = f;
	//在子句集中删除
	del_last->next = del_last->next->next;
}

void AddClause()
//在选取变元op后增加一个仅包含op的单子句
{
	qhead = -1, qtail = -1;//此时队列必然为空
	single_clause[++qtail] = op;//将该节点加入单子句集
}

void back(del_save* h)
//冲突发生后根据链表中的信息复原子句集，同时释放链表节点
{
	del_save* p = h,*q;//指向第一个删除节点
	while (p)
	{
		if (p->tag == 1)//恢复一个子句节点
		{
			Clause* f1 = p->pcur.clau;//指向待恢复节点
			Clause* f1_pre = p->ppre.clau;//指向前驱节点
			f1_pre->next = f1;//由于删除时只改变了前驱指针的值，因此只需回复前驱指针
		}
		else//恢复一个文字节点
		{
			Literal* f2 = p->pcur.liter;//指向待恢复节点
			Literal* f2_pre = p->ppre.liter.l;//指向待恢复节点的前驱节点
			f2_pre->next = f2;
			p->ppre.liter.c->len++;//所属子句长度加一

		}
		q=p,p = p->next;
		free(q);
	}
}

status check(char *filename)
//检查答案的正确性，只有对每一个子句都存在一个文字的值为真，整个cnf公式的值才为真
{
	ReadCnf(filename);
#if CHECK
	printf("\n");
	int i;
	for (i = 1; i <= literal_num; i++)
		printf("%d ", ans[i]);
	printf("\n");
#endif
	Clause* p1;
	Literal* p2;
	for(p1=root->next;p1;p1=p1->next)
	{
		int tmp = 0;
		for (p2 = p1->first->next; p2; p2 = p2->next)
		{
			int val= p2->num > 0 ? ans[p2->num] : !ans[-p2->num];
#if CHECK
			printf("%d ", val);
#endif
			if (val == 1)
			{
				tmp = 1;
				break;
			}
		}
#if CHECK
		printf("\n");
#endif
		if (tmp == 0)
		{
			FreeCnf();
			return FALSE;
		}
	}
#if CHECK
	printf("\n");
#endif
	FreeCnf();
	return TRUE;
}

void FileSave(int flag,char *filename,double t)
{
	FILE* fp=NULL;
	char s1[200],s2[200];
	char* p = filename + strlen(filename) - 4,*tmp=p;//指向最后一个字符
	int len;
	*p = 0;
	while (*(p - 1) != '\\')
		p--;
	strcpy_s(s1,sizeof(s1)/sizeof(s1[0]), p);//去除上层目录，把纯文件名复制到s1
	*tmp = '.';//还原
	len = strlen(s1) + strlen("_DPLL1.res") + 1;//字符串未初始化时sizeof才能正确反映其大小
	strcat_s(s1,len,"_DPLL1.res");//为文件添加版本信息
	if (strstr(filename, "不满足"))
		strcpy_s(s2, sizeof(s2) / sizeof(s2[0]),"ans\\不满足算例\\");
	else
		if (strstr(filename, "基准"))
			strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\基准算例\\");
		else
			if (strstr(filename, "满足"))
			{
				if (strstr(filename, "\\L"))
					strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\满足算例\\L\\");
				if (strstr(filename, "\\M"))
					strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\满足算例\\M\\");
				if (strstr(filename, "\\S"))
					strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\满足算例\\S\\");
			}
			else
				if(strstr(filename, "其它"))
					strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\其它可供选择使用的算例\\");
	len = strlen(s1) + strlen(s2) + 1;
	strcat_s(s2, len, s1);
	//根据cnf文件名将程序的运行结果分类存入文件夹中
	fopen_s(&fp, s2, "w");
	if (fp == NULL)
	{
		printf("file open error!\n");
		exit(-1);
	}
	fprintf(fp, "s %d", flag == TRUE ? 1 : flag==FALSE?0:-1);
	fprintf(fp, "\nv");
	if (flag == TRUE)
	{
		int i;
		for (i = 1; i <= literal_num; i++)
			fprintf(fp, " %d", ans[i] > 0 ? i : -i);
	}
	fprintf(fp,"\nt %.0lf %d",t,cnt);
	fclose(fp);
}

int check_time()
//检查算例求解是否超过限定时间
{
	clock_t now = clock();
	double t = (double)(now - start) / CLOCKS_PER_SEC * 1000;
	if (t >= MAX_TIME)
		return 0;
	else
		return 1;
}
