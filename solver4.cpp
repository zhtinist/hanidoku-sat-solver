/*在优化数据结构的基础上对变元选择策略进行优化，每次遍历公式找到最短子句，选择其第一个变元优先赋值*/
#include"head.h"
#include<string.h>
#include<math.h>
#include<time.h>
#define DEBUG 0
#define CHECK 0
#define LIMIT 1//是否对运行时间作限制

int* ans4, op4 = 0, cnt4 = 0;//储存答案的数组
int* single_clause4;//队列储存单子句
int qhead4,qtail4;
clock_t start4, end4;
int* inq4;//标记某一单子句是否入队,0表示未入队，-1表示反文字入队，1表示正文字入队

void Init4();
void find_single4();
double DpllSolve4(char* filename);
status DPLL4();
void ChooseOp4();
void back4(del_save2* h);
status SingleOperate4(del_save2*& h);
void RemoveClause4(del_save2*& h, Clause2* now);
void RemoveLiteral4(del_save2*& h, Literal2* now);
void AddClause4();
status check4(char* filename);
void FileSave4(int flag, char* filename, double t);
int check_time4();//检查程序运行时间是否大于上限

void Init4()
//初始化储存单子句的队列、储存答案的数组和标记已进队单子句的数组
{
	cnt4 = 0, op4 = 0;
	single_clause4 = (int*)malloc((clause_num + literal_num) * sizeof(int));
	//根据子句个数申请对应内存空间
	qhead4 = -1, qtail4 = -1;
	ans4 = (int*)malloc((literal_num + 1) * sizeof(int));
	inq4 = (int*)malloc((literal_num + 1) * sizeof(int));
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		ans4[i] = 0;//数组初始化
		inq4[i] = 0;
	}
	//J = (int*)malloc((literal_num + 1) * sizeof(int));
}

void find_single4()
//遍历子句节点寻找单子句
{
	Clause2* p = root4->next;
	while (p)
	{
		if (p->len == 1)
		{
			int sin = p->first->right->num;
			if (sin * inq4[abs(sin)] > 0)//重复进队
			{
				p = p->next;
				continue;
			}
			single_clause4[++qtail4] = sin;//识别单子句
			if (sin > 0)//防止同一单子句重复进队
				inq4[sin] = 1;
			else
				inq4[-sin] = -1;
		}
		p = p->next;
	}
}

double DpllSolve4(char* filename)
//基于DPLL过程实现一个SAT求解器,返回算例求解时间
{
	Init4();
	find_single4();
	start4 = clock();//开始时间
	int flag = DPLL4();
	end4 = clock();//结束时间
	double t = -1;
	t = (double)(end4 - start4) / CLOCKS_PER_SEC * 1000;
	if (flag == FALSE)
	{
		printf("无解\n");
		FileSave4(flag, filename, t);
		printf("分支规则执行次数：%d\n用时：%lfms\n", cnt4, t);
	}
	else
		if (flag == EXCEED)
		{
			printf("程序运行超时\n");
			FileSave4(flag, filename, t);
			printf("分支规则执行次数：%d\n用时：%lfms\n", cnt4, t);
		}
		else
			if (check4(filename) == FALSE)
				printf("答案错误\n");
			else
			{
				printf("答案正确\n");
				FileSave4(flag, filename, t);
				printf("分支规则执行次数：%d\n用时：%lfms\n", cnt4, t);
			}
	printf("\n");
	return t;
}

void ChooseOp4()
//按某种策略选取变元进行赋值
{
	int min=literal_num+1;
	Clause2* f;
	for (f = root4->next; f; f = f->next)
	{
		if (f->len < min)
		{
			op4 = f->first->right->num;
			if (f->len == 2)
				return;
			min = f->len;
		}
	}
}

status DPLL4()
//DPLL算法
{
#if LIMIT
	if (!check_time4())
		return EXCEED;
#endif
	int flag, tmp = op4;//临时储存上一次的变元选择
	del_save2* h = NULL;//头指针指向所删节点链栈
	while (qhead4 < qtail4)//当子句集中含有单子句时，利用规则化简
	{
		flag = SingleOperate4(h);
#if DEBUG
		printf("\n一次单子句操作\n"); //PrintCnf4();
#endif
		if (flag == TRUE)
			return TRUE;
		if (flag == FALSE)
		{
			if (op4 != 0)//非第一层
			{
#if CHECKF
				checkf4();
#endif
				back4(h);//复原为上一步选择前的子句集
#if DEBUG
				//PrintCnf4(); 
				printf("\n冲突，回溯\n\n");
#if CHECKF
				checkf4();
#endif
#endif
			}
			return FALSE;
		}
	}
#if CHECKF
	checkf4();
#endif
	cnt4++; //if (!(cnt4 % 10))	printf("%d\n", cnt4);
	ChooseOp4();//按某种策略选取变元
	AddClause4();//根据变元添加单子句
#if DEBUG
	printf("\nop=%d\n\n", op4);
#endif
	flag = DPLL4();
	if (flag == FALSE)
	{
		op4 = -op4;
		AddClause4();//根据变元的反文字添加单子句
		flag = DPLL4();
		if (flag == FALSE)
		{
			op4 = tmp;//op也要回溯!!!
			if (op4 != 0)//非第一层
				back4(h);//别忘了还有一种情况需要回溯
		}
	}
	return flag;
}

status SingleOperate4(del_save2*& h)
//利用单子句化简子句集
{
#if DEBUG
	int t;
	printf("目前单子句：");
	for (t = qhead4 + 1; t <= qtail4; t++)
		printf("%d ", single_clause4[t]);
	printf("\n");
#endif
	int tmp = single_clause4[++qhead4];
	Literal2* p = nhead4[abs(tmp)]->down;//令p指向L所在的acc链表，遍历所有L出现的节点
#if DEBUG
	printf("使用单子句：%d\n", tmp);
#endif
	ans4[abs(tmp)] = tmp > 0 ? 1 : 0;//会被覆盖，回溯时不用考虑
	//遍历子句集，删除带有tmp的子句，删除tmp的反文字
	while (p)
	{
		if (p->fa->del)//若该行被删，跳过
		{
			p = p->down;
			continue;
		}
		if (p->num == tmp)//子句中包含L
			RemoveClause4(h, p->fa);//删除包含L的子句链表
		if (p->num == -tmp)//子句包含反L
		{
			RemoveLiteral4(h, p);//删除文字节点
			p->fa->len--;
			if (p->fa->len == 0)//出现空子句
				return FALSE;
			int sin = p->fa->first->right->num;//单子句中的文字
			if (p->fa->len == 1)//出现单子句
			{
				if (sin > 0 && inq4[sin] != 1)//第一次入队
				{
					inq4[sin] = 1;
					single_clause4[++qtail4] = sin;
				}
				if (sin < 0 && inq4[-sin] != -1)//第一次入队
				{
					inq4[-sin] = -1;
					single_clause4[++qtail4] = sin;
				}
			}
			//注意语句放置的位置，保证只记录新出现的单子句
		}
		p = p->down;
	}
	if (root4->next == NULL)//子句集为空
		return TRUE;
	return GOON;
}

void RemoveClause4(del_save2*& h, Clause2* now)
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
void RemoveLiteral4(del_save2*& h, Literal2* now)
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

void AddClause4()
//在选取变元op后增加一个仅包含op的单子句
{
	qhead4 = -1, qtail4 = -1;//此时队列必然为空
	single_clause4[++qtail4] = op4;//将该节点加入单子句集
	int i;
	for (i = 1; i <= literal_num; i++)
		inq4[i] = 0;//此时队列里只有op4
	if (op4 > 0)
		inq4[op4] = 1;
	else
		inq4[-op4] = -1;
}

void back4(del_save2* h)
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

status check4(char* filename)
{
	ReadCnf4(filename);
#if CHECK
	printf("\n");
	int i;
	for (i = 1; i <= literal_num; i++)
		printf("%d ", ans4[i]);
	printf("\n");
#endif
	Clause2* p1;
	Literal2* p2;
	for (p1 = root4->next; p1; p1 = p1->next)
	{
		int tmp = 0;
		for (p2 = p1->first->right; p2; p2 = p2->right)
		{
			int val = p2->num > 0 ? ans4[p2->num] : !ans4[-p2->num];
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

void FileSave4(int flag, char* filename, double t)
{
	FILE* fp = NULL;
	char s1[200], s2[200];
	char* p = filename + strlen(filename) - 4, * tmp = p;//指向最后一个字符
	int len;
	*p = 0;
	while (*(p - 1) != '\\')
		p--;
	strcpy_s(s1, sizeof(s1) / sizeof(s1[0]), p);//去除上层目录，把纯文件名复制到s1
	*tmp = '.';//还原
	len = strlen(s1) + strlen("_DPLL4.res") + 1;//字符串未初始化时sizeof才能正确反映其大小
	strcat_s(s1, len, "_DPLL4.res");//为文件添加版本信息
	if (strstr(filename, "不满足"))
		strcpy_s(s2, sizeof(s2) / sizeof(s2[0]), "ans\\不满足算例\\");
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
				if (strstr(filename, "其它"))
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
	fprintf(fp, "s %d", flag == TRUE ? 1 : flag == FALSE ? 0 : -1);
	fprintf(fp, "\nv");
	if (flag == TRUE)
	{
		int i;
		for (i = 1; i <= literal_num; i++)
			fprintf(fp, " %d", ans4[i] > 0 ? i : -i);
	}
	fprintf(fp, "\nt %.0lf %d", t, cnt4);
	fclose(fp);
}

int check_time4()
{
	clock_t now = clock();
	double t = (double)(now - start4) / CLOCKS_PER_SEC * 1000;
	if (t >= MAX_TIME)
		return 0;
	else
		return 1;
}
