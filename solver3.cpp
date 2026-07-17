/*在优化数据结构的基础上对变元选择策略进行优化，每次遍历公式找到最短子句中频率最大的变元优先赋值*/
#include"head.h"
#include<string.h>
#include<math.h>
#include<time.h>
#define DEBUG 0
#define CHECK 0
#define LIMIT 1//是否对运行时间作限制

int* ans3, op3 = 0, cnt3 = 0;//储存答案的数组
int* single_clause3;//队列储存单子句
int qhead3, qtail3;
clock_t start3, end3;
int* inq3;//标记某一单子句是否入队,0表示未入队，-1表示反文字入队，1表示正文字入队
double* Jt,*Jf;
double acc[31];
/*extern int* tfreq, * ffreq;//记录正文字和反文字出现的频率*/

void Init3();
void find_single3();
double DpllSolve3(char* filename);
status DPLL3();
void ChooseOp3();
void back3(del_save2* h);
status SingleOperate3(del_save2*& h);
void RemoveClause3(del_save2*& h, Clause2* now);
void RemoveLiteral3(del_save2*& h, Literal2* now);
void AddClause3();
status check3(char* filename);
void FileSave3(int flag, char* filename, double t);
int check_time3();//检查程序运行时间是否大于上限

void Init3()
//初始化储存单子句的队列、储存答案的数组和标记已进队单子句的数组
{
	cnt3 = 0, op3 = 0;
	single_clause3 = (int*)malloc((clause_num + literal_num) * sizeof(int));
	//根据子句个数申请对应内存空间
	qhead3 = -1, qtail3 = -1;
	ans3 = (int*)malloc((literal_num + 1) * sizeof(int));
	inq3 = (int*)malloc((literal_num + 1) * sizeof(int));
	int i;
	for (i = 1; i <= literal_num; i++)
	{
		ans3[i] = 1;//数组初始化
		inq3[i] = 0;
	}
	Jt = (double*)malloc((literal_num + 1) * sizeof(double));
	Jf = (double*)malloc((literal_num + 1) * sizeof(double));
	for (i = 1; i <= 30; i++)
		acc[i] = pow(2, -i);
}

void find_single3()
//遍历子句节点寻找单子句
{
	Clause2* p = root3->next;
	while (p)
	{
		if (p->len == 1)
		{
			int sin = p->first->right->num;
			if (sin * inq3[abs(sin)] > 0)//重复进队
			{
				p = p->next;
				continue;
			}
			single_clause3[++qtail3] = sin;//识别单子句
			if (sin > 0)//防止同一单子句重复进队
				inq3[sin] = 1;
			else
				inq3[-sin] = -1;
		}
		p = p->next;
	}
}

double DpllSolve3(char* filename)
//基于DPLL过程实现一个SAT求解器,返回算例求解时间
{
	Init3();
	find_single3();
	start3 = clock();//开始时间
	int flag = DPLL3();
	end3 = clock();//结束时间
	double t = -1;
	t = (double)(end3 - start3) / CLOCKS_PER_SEC * 1000;
	if (flag == FALSE)
	{
		printf("无解\n");
		FileSave3(flag, filename, t);
		printf("分支规则执行次数：%d\n用时：%lfms\n", cnt3, t);
	}
	else
		if (flag == EXCEED)
		{
			printf("程序运行超时\n");
			FileSave3(flag, filename, t);
			printf("分支规则执行次数：%d\n用时：%lfms\n", cnt3, t);
		}
		else
			if (check3(filename) == FALSE)
				printf("答案错误\n");
			else
			{
				printf("答案正确\n");
				FileSave3(flag, filename, t);
				printf("分支规则执行次数：%d\n用时：%lfms\n", cnt3, t);
			}
	printf("\n");
	return t;
}

void ChooseOp3()
//按某种策略选取变元进行赋值
//寻找最短子句中频率最大的文字赋值
{
	Clause2* f;
	Literal2* p;
	int i;
	for (i = 1; i <= literal_num; i++)
		Jt[i] = Jf[i] = 0;
	for (f = root3->next; f; f = f->next)
	{
		for (p = f->first->right; p; p = p->right)
		{
			if (p->num > 0)
				Jt[p->num] += acc[f->len];
			else
				Jf[-p->num] += acc[f->len];
		}
	}
	double max = -1;
	for (i = 1; i <= literal_num; i++)
	{
		if (Jt[i] > max)
		{
			op3 = i;
			max = Jt[i];
		}
		if (Jf[i] > max)
		{
			op3 = -i;
			max = Jf[i];
		}
	}
}

status DPLL3()
//DPLL算法
{
#if LIMIT
	if (!check_time3())
		return EXCEED;
#endif
	int flag, tmp = op3;//临时储存上一次的变元选择
	del_save2* h = NULL;//头指针指向所删节点链栈
	while (qhead3 < qtail3)//当子句集中含有单子句时，利用规则化简
	{
		flag = SingleOperate3(h);
#if DEBUG
		printf("\n一次单子句操作\n"); PrintCnf3();
#endif
		if (flag == TRUE)
			return TRUE;
		if (flag == FALSE)
		{
			if (op3 != 0)//非第一层
			{
#if CHECKF
				checkf();
#endif
				back3(h);//复原为上一步选择前的子句集
#if DEBUG
				PrintCnf3(); 
				printf("\n冲突，回溯\n\n"); 
#if CHECKF
				checkf();
#endif
#endif
			}
			return FALSE;
		}
	}
#if CHECKF
	checkf();
#endif
	cnt3++; //if (!(cnt3 % 10))	printf("%d\n", cnt3);
	ChooseOp3();//按某种策略选取变元
	AddClause3();//根据变元添加单子句
#if DEBUG
	printf("\nop=%d\n\n", op3);
#endif
	flag = DPLL3();
	if (flag == FALSE)
	{
		op3 = -op3;
		AddClause3();//根据变元的反文字添加单子句
		flag = DPLL3();
		if (flag == FALSE)
		{
			op3 = tmp;//op也要回溯!!!
			if (op3 != 0)//非第一层
				back3(h);//别忘了还有一种情况需要回溯
		}
	}
	return flag;
}

status SingleOperate3(del_save2*& h)
//利用单子句化简子句集
{
#if DEBUG
	int t;
	printf("目前单子句：");
	for (t = qhead3 + 1; t <= qtail3; t++)
		printf("%d ", single_clause3[t]);
	printf("\n");
#endif
	int tmp = single_clause3[++qhead3];
	Literal2* p = nhead3[abs(tmp)]->down;//令p指向L所在的acc链表，遍历所有L出现的节点
#if DEBUG
	printf("使用单子句：%d\n", tmp);
#endif
	ans3[abs(tmp)] = tmp > 0 ? 1 : 0;//会被覆盖，回溯时不用考虑
	//遍历子句集，删除带有tmp的子句，删除tmp的反文字
	while (p)
	{
		if (p->fa->del)//若该行被删，跳过
		{
			p = p->down;
			continue;
		}
		if (p->num == tmp)//子句中包含L
			RemoveClause3(h, p->fa);//删除包含L的子句链表
		if (p->num == -tmp)//子句包含反L
		{
			RemoveLiteral3(h, p);//删除子句节点
			p->fa->len--;
			if (p->fa->len == 0)//出现空子句
				return FALSE;
			int sin = p->fa->first->right->num;//单子句中的文字
			if (p->fa->len == 1)//出现单子句
			{
				if (sin > 0 && inq3[sin] != 1)//第一次入队
				{
					inq3[sin] = 1;
					single_clause3[++qtail3] = sin;
				}
				if (sin < 0 && inq3[-sin] != -1)//第一次入队
				{
					inq3[-sin] = -1;
					single_clause3[++qtail3] = sin;
				}
			}
			//注意语句放置的位置，保证只记录新出现的单子句
		}
		p = p->down;
	}
	if (root3->next == NULL)//子句集为空
		return TRUE;
	return GOON;
}

void RemoveClause3(del_save2*& h, Clause2* now)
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
void RemoveLiteral3(del_save2*& h, Literal2* now)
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

void AddClause3()
//在选取变元op后增加一个仅包含op的单子句
{
	qhead3 = -1, qtail3 = -1;//此时队列必然为空
	single_clause3[++qtail3] = op3;//将该节点加入单子句集
	int i;
	for (i = 1; i <= literal_num; i++)
		inq3[i] = 0;//此时队列里只有op3
	if (op3 > 0)
		inq3[op3] = 1;
	else
		inq3[-op3] = -1;
}

void back3(del_save2* h)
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

status check3(char* filename)
{
	ReadCnf3(filename);
#if CHECK
	printf("\n");
	int i;
	for (i = 1; i <= literal_num; i++)
		printf("%d ", ans3[i]);
	printf("\n");
#endif
	Clause2* p1;
	Literal2* p2;
	for (p1 = root3->next; p1; p1 = p1->next)
	{
		int tmp = 0;
		for (p2 = p1->first->right; p2; p2 = p2->right)
		{
			int val = p2->num > 0 ? ans3[p2->num] : !ans3[-p2->num];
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
			FreeCnf3();
			return FALSE;
		}
	}
#if CHECK
	printf("\n");
#endif
	FreeCnf3();
	return TRUE;
}

void FileSave3(int flag, char* filename, double t)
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
	len = strlen(s1) + strlen("_DPLL3.res") + 1;//字符串未初始化时sizeof才能正确反映其大小
	strcat_s(s1, len, "_DPLL3.res");//为文件添加版本信息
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
			fprintf(fp, " %d", ans3[i] > 0 ? i : -i);
	}
	fprintf(fp, "\nt %.0lf %d", t, cnt3);
	fclose(fp);
}

int check_time3()
{
	clock_t now = clock();
	double t = (double)(now - start3) / CLOCKS_PER_SEC * 1000;
	if (t >= MAX_TIME)
		return 0;
	else
		return 1;
}
