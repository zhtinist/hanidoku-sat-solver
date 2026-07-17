#include"head.h"
#include<time.h>
#include<math.h>
#include<string.h>
#define N 100//终盘格局个数，每次在 N 个终盘中随机挑选一个生成初始格局。
//注意：N 必须与“蜂窝数独游戏格局文件”文件夹中 map1.cnf ~ mapN.cnf 的实际数量一致。
//本仓库为控制体积仅内置 100 个终盘；如需完整 5194 个终盘，请参见 README 用 produce_final_map() 重新生成后把 N 改回对应数量。

const int cnt_lit = 999, cnt_cl = 7468;//蜂窝数独固定约束子句中文字和子句的数量，为常量
int init[10][10] ;//储存初始格局
int vis[10][10] ;//记录已知格子
extern int* solu;//答案
//将以不同角度摆放的蜂窝格坐标编号
int xpos[4][10][10] =//行坐标,每一行第0个元素储存当前所含列数
{
	{0},
	{//正放
		{0},
		{5,1,1,1,1,1},
		{6,2,2,2,2,2,2},
		{7,3,3,3,3,3,3,3},
		{8,4,4,4,4,4,4,4,4},
		{9,5,5,5,5,5,5,5,5,5},
		{8,6,6,6,6,6,6,6,6},
		{7,7,7,7,7,7,7,7},
		{6,8,8,8,8,8,8},
		{5,9,9,9,9,9}
	},
	{//逆时针旋转120度
		{0},
		{5,1,2,3,4,5},
		{6,1,2,3,4,5,6},
		{7,1,2,3,4,5,6,7},
		{8,1,2,3,4,5,6,7,8},
		{9,1,2,3,4,5,6,7,8,9},
		{8,2,3,4,5,6,7,8,9},
		{7,3,4,5,6,7,8,9},
		{6,4,5,6,7,8,9},
		{5,5,6,7,8,9}
	},
	{//顺时针旋转120度
		{0},
		{5,5,4,3,2,1},
		{6,6,5,4,3,2,1},
		{7,7,6,5,4,3,2,1},
		{8,8,7,6,5,4,3,2,1},
		{9,9,8,7,6,5,4,3,2,1},
		{8,9,8,7,6,5,4,3,2},
		{7,9,8,7,6,5,4,3},
		{6,9,8,7,6,5,4},
		{5,9,8,7,6,5}
	},
};

int ypos[4][10][10] =//列坐标,每一行第0个元素储存当前所含列数
{
	{0},
	{//正放
		{0},
		{5,1,2,3,4,5},
		{6,1,2,3,4,5,6},
		{7,1,2,3,4,5,6,7},
		{8,1,2,3,4,5,6,7,8},
		{9,1,2,3,4,5,6,7,8,9},
		{8,1,2,3,4,5,6,7,8},
		{7,1,2,3,4,5,6,7},
		{6,1,2,3,4,5,6},
		{5,1,2,3,4,5}
	},
	{//逆时针旋转120度
		{0},
		{5,5,6,7,8,9},
		{6,4,5,6,7,8,8},
		{7,3,4,5,6,7,7,7},
		{8,2,3,4,5,6,6,6,6},
		{9,1,2,3,4,5,5,5,5,5},
		{8,1,2,3,4,4,4,4,4},
		{7,1,2,3,3,3,3,3},
		{6,1,2,2,2,2,2},
		{5,1,1,1,1,1}
	},
	{//顺时针旋转120度
		{0},
		{5,1,1,1,1,1},
		{6,1,2,2,2,2,2},
		{7,1,2,3,3,3,3,3},
		{8,1,2,3,4,4,4,4,4},
		{9,1,2,3,4,5,5,5,5,5},
		{8,2,3,4,5,6,6,6,6},
		{7,3,4,5,6,7,7,7},
		{6,4,5,6,7,8,8},
		{5,5,6,7,8,9}
	}
};

void show(int ans[10][10]);;
int Num(int x, int y, int n);
void InitMap(int fixed);
void Translate();
void grid(FILE *fp,int x,int y);
void line1(FILE* fp, int i, int j, int l, int r);
void line2(FILE* fp,int i, int j, int a, int b);
void line3(FILE* fp, int i, int j);
int in(int x, int y);
void num_to_pos(int num,int& x, int& y);
void produce_final_map();
void FileSave(char* filename);
char * produce_filename(int num);

void show(int ans[10][10])
//打印蜂窝格局
{
	int i, j;
	for (i = 1; i <= 4; i++)
	{
		for (j = 1; j <= 5 - i; j++)
			putchar(' ');
		for (j = 1; j <= i + 4; j++)
		{
			printf("%d ", ans[i][j]);
		}
		putchar('\n');
	}
	for (j = 1; j <= 9; j++)
	{
		printf("%d ", ans[5][j]);
	}
	putchar('\n');
	for (i = 4; i >= 1; i--)
	{
		for (j = 1; j <= 5 - i; j++)
			putchar(' ');
		for (j = 1; j <= i + 4; j++)
		{
			printf("%d ", ans[10 - i][j]);
		}
		putchar('\n');
	}
}

int Num(int x, int y, int n)
//将第x行第y列填数字n编号为cnf公式中的变元
{
	return x * 100 + y * 10 + n;//将行、列和数字分别作为百、十、个位进行编号
}

void num_to_pos(int num, int& x, int& y)
//根据蜂巢的编号确定其坐标
{
	int len[10] = { 0,5,6,7,8,9,8,7,6,5 };//储存每一行的长度
	x = 1;
	while (num > len[x])
	{
		num -= len[x];
		x++;
	}
	y = num;
}

int in(int x, int y)
//按照蜂巢的标号方式，判断坐标点是否位于蜂窝内
{
	switch (abs(x - 5))
	{
	case 4:return y >= 1 && y <= 5;
	case 3:return y >= 1 && y <= 6;
	case 2:return y >= 1 && y <= 7;
	case 1:return y >= 1 && y <= 8;
	case 0:return y >= 1 && y <= 9;
	}
	return 0;
}

void grid(FILE *fp,int x, int y)
//将格约束的条件存入cnf文件
{
	int i,j;
	for (i = 1; i <= 9; i++)//每个格子必须填入1-9中的一个数
		fprintf(fp, "%d ", Num(x, y, i));
	fprintf(fp, "0\n");
	for (i = 1; i <= 9; i++)//每个格子只能填入一个数
	{
		for (j = i + 1; j <= 9; j++)
			fprintf(fp, "-%d -%d 0\n", Num(x, y, i), Num(x, y, j));
	}
}

void line1(FILE* fp, int i, int j,int l,int r)
//行约束和对角线约束1：数字l-r必须出现在第j行
{
	int n,k;
	for (n = l; n <= r; n++)
	{
		for (k = 1; k <= xpos[i][j][0]; k++)//遍历该行的所有格子
			fprintf(fp, "%d ", Num(xpos[i][j][k], ypos[i][j][k], n));//第j行第k个数字为n
		fprintf(fp, "0\n");
	}
}

void line2(FILE* fp,int i, int j, int a, int b)
//行约束和对角线约束2：a或b出现在第j行
{
	int k;
	for (k = 1; k <= xpos[i][j][0]; k++)//遍历该行的所有格子
		fprintf(fp, "%d ", Num(xpos[i][j][k], ypos[i][j][k], a));//第j行第k个数字为a
	for (k = 1; k <= xpos[i][j][0]; k++)//遍历该行的所有格子
		fprintf(fp, "%d ", Num(xpos[i][j][k], ypos[i][j][k], b));//第j行第k个数字为b
	fprintf(fp, "0\n");
}

void line3(FILE* fp, int i, int j)
//行约束和对角线约束3：任意两格不能填同一数字
{
	int n, x, y, k;
	int tot = xpos[i][j][0];//该行共有tot个数字
	for (n = 1; n <= 9; n++)
	{
		for (x = 1; x <= tot; x++)
		{
			for (y = x + 1; y <= tot; y++)//第j行第x个数字和第y个数字不能同时为n
			{
				fprintf(fp, "-%d ", Num(xpos[i][j][x], ypos[i][j][x], n));//第j行第x个数字不能为n
				fprintf(fp, "-%d ", Num(xpos[i][j][y], ypos[i][j][y], n));//第j行第y个数字不能为n
				fprintf(fp, "0\n");
			}
		}
	}
}

void Translate()
//将蜂窝数独转化成cnf公式
{
	FILE* fp;
	fopen_s(&fp, "other cnf\\hanidoku.cnf", "a");
	if (fp == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	//格约束
	int i, j,k,n;
	for (i = 1; i <= 4; i++)//行
	{
		for (j = 1; j <= i + 4; j++)//列		
			grid(fp,i, j);
	}
	for (j = 1; j <= 9; j++)
		grid(fp,5, j);
	for (i = 4; i >=1; i--)
	{
		for (j = 1; j <= i + 4; j++)
			grid(fp,10-i,j);
	}
	//行、对角线约束
	for (i = 1; i <= 3; i++)
	{
		for (j = 1; j <= 9; j++)//遍历蜂窝的每一行
		{
			switch (xpos[i][j][0])//根据当前行含有多少列生成对应约束子句
			{
			case 5:
				//必填数字
				line1(fp, i, j, 5, 5);
				//选填数字
				//(1∧2∧3∧4)∨(2∧3∧4∧6)∨(3∧4∧6∧7)∨(4∧6∧7∧8)∨(6∧7∧8∧9)<=>
				//(1∨6)∧(2∨6)∧(2∨7)∧(3∨6)∧(3∨7)∧(3∨8)∧(4∨6)∧(4∨7)∧(4∨8)∧(4∨9)
				line2(fp, i, j, 1, 6);
				line2(fp, i, j, 2, 6);
				line2(fp, i, j, 2, 7);
				line2(fp, i, j, 3, 6);
				line2(fp, i, j, 3, 7);
				line2(fp, i, j, 3, 8);
				line2(fp, i, j, 4, 6);
				line2(fp, i, j, 4, 7);
				line2(fp, i, j, 4, 8);
				line2(fp, i, j, 4, 9);
				//任两格不能填同一个数字
				line3(fp, i, j);
				break;
			case 6:
				//必填数字
				line1(fp, i, j, 4, 6);
				//选填数字
				//(1∧2∧3)∨(2∧3∧7)∨(3∧7∧8)∨(7∧8∧9)<=>
				//(1∨7)∧(2∨7)∧(2∨8)∧(3∨7)∧(3∨8)∧(3∨9)
				line2(fp, i, j, 1, 7);
				line2(fp, i, j, 2, 7);
				line2(fp, i, j, 2, 8);
				line2(fp, i, j, 3, 7);
				line2(fp, i, j, 3, 8);
				line2(fp, i, j, 3, 9);
				//任两格不能填同一个数字
				line3(fp, i, j);
				break;
			case 7:
				//必填数字
				line1(fp, i, j, 3, 7);
				//选填数字
				//(1∧2)∨(2∧8)∨(8∧9)<=>(1∨8)∧(2∨8)∧(2∨9)
				line2(fp, i, j, 1, 8);
				line2(fp, i, j, 2, 8);
				line2(fp, i, j, 2, 9);
				//任两格不能填同一个数字
				line3(fp, i, j);
				break;
			case 8:
				//必填数字
				line1(fp, i, j, 2, 8);
				//选填数字
				//1∨9
				line2(fp, i, j, 1, 9);
				//任两格不能填同一个数字
				line3(fp, i, j);
				break;
			case 9:
				//必填数字
				line1(fp, i, j, 1, 9);
				//任两格不能填同一个数字
				line3(fp, i, j);
				//无选填数字
				break;
			}//end_switch
		}//end_for_j
	}//end_for_i
	fclose(fp);
}

char * produce_filename(int num)
//为文件名进行编号,生成形如"蜂窝数独游戏格局文件\\mapnum.cnf"形式的文件
{
	int a[10], pa, ps;
	char* s;
	s = (char*)malloc(100 * sizeof(char));
	strcpy_s(s, 100, "蜂窝数独游戏格局文件\\map");
	int len1 = strlen(s);
	for (pa = 0; num; pa++, num /= 10)
		a[pa] = num % 10;
	for (ps = len1,pa--; pa >= 0; ps++, pa--)//将编号逐位打印到文件名中
		s[ps] = a[pa] + '0';
	s[ps] = 0;
	int len2 = strlen(s) + strlen(".cnf") + 1;//把.cnf拼接到文件名尾部
	strcat_s(s, len2, ".cnf");
	return s;
}

void FileSave(char* filename)
//将求解完成后的终盘储存到文件中，玩游戏时随机选取
{
	FILE* fp = NULL;
	fopen_s(&fp, filename, "w");
	if (fp == NULL)
	{
		printf("file open error!\n");
		exit(-1);
	}
	fprintf(fp, "s 1\nv");
	int i;
	for (i = 1; i <= 999; i++)
		fprintf(fp, " %d", solu[i] > 0 ? i : -i);
	fclose(fp);
}

void produce_final_map()
//读取提供的蜂窝数独格局文件，依次求解生成数独终盘
{
	int cnt_file = 0;
	char t[1027], s[] = "other cnf\\hanidoku.cnf";
	FILE* fp1 = NULL,*fp2=NULL;
	/*fopen_s(&fp1, "蜂窝数独游戏格局文件\\easy_hanidoku.txt", "r");
	//共5190条初始格局
	if (fp1 == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	while (fgets(t, 1027, fp1))//依次读取每一行格局，完成求解和文件储存
	{
		cnt_file++;//统计已生成的文件个数 
		int i, num, x, y, cnt = 0;
		for (i = 5;t[i]&&t[i] != '\n'; i++)
			if (t[i] != '0')
				cnt++;//统计已知格子个数
		fopen_s(&fp2, s, "w");
		if (fp2 == NULL)
		{
			printf("file open error!");
			exit(-1);
		}
		fprintf(fp2, "p cnf %d %d\n", cnt_lit, cnt_cl + cnt);
		for (i = 5, num = 1; t[i]&&t[i] != '\n'; i++, num++)
			if (t[i] != '0')//该格有数字
			{
				num_to_pos(num, x, y);//编号转坐标
				fprintf(fp2, "%d 0\n", Num(x, y, t[i] - '0'));//规约成cnf公式
			}
		fclose(fp2);
		Translate();//加上固定约束
		ReadCnf0(s);
		DpllSolve0(s, 0);//求解
		FileSave(produce_filename(cnt_file));//文件保存
	}
	fclose(fp1);*/

	cnt_file = 5190;
	fopen_s(&fp1, "蜂窝数独游戏格局文件\\hard_hanidoku.txt", "r");
	//共1050条初始格局
	if (fp1 == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	while (fgets(t, 1027, fp1))//依次读取每一行格局，完成求解和文件储存
	{
		cnt_file++;//统计已生成的文件个数 
		if (cnt_file <= 5194)	continue;
		int i, num, x, y, cnt = 0;
		for (i = 5; t[i] != '\n'; i++)
			if (t[i] != '0')
				cnt++;//统计已知格子个数
		fopen_s(&fp2, s, "w");
		if (fp2 == NULL)
		{
			printf("file open error!");
			exit(-1);
		}
		fprintf(fp2, "p cnf %d %d\n", cnt_lit, cnt_cl + cnt);
		for (i = 5, num = 1; t[i] != '\n'; i++, num++)
			if (t[i] != '0')//该格有数字
			{
				num_to_pos(num, x, y);//编号转坐标
				fprintf(fp2, "%d 0\n", Num(x, y, t[i] - '0'));//规约成cnf公式
			}
		fclose(fp2);
		Translate();//加上固定约束
		ReadCnf0(s);
		DpllSolve0(s, 0);//求解
		print_map(); printf("\n");
		FileSave(produce_filename(cnt_file));//文件保存
	}
	fclose(fp1);
}

void InitMap(int fixed)
//根据设定的难度初始化数独格局
{
	//produce_final_map();
	srand(time(NULL));
	char s[] = "other cnf\\hanidoku.cnf";
	FILE* fp1 = NULL, * fp2 = NULL;
	fopen_s(&fp2, produce_filename(rand()%N+1), "r");//在文件夹的N个终盘文件中随机选取
	if (fp2 == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	/*fprintf(fp, "%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n",
		Num(1,4,3),Num(2,1,4),Num(2,2,3), Num(3,5,1), Num(4,3,9), Num(5,1,3), Num(5,2,8),
		Num(5,3,7), Num(5,6,1), Num(5,9,6), Num(6,3,9), Num(7,7,2), Num(8,5,4));*/
		/*fprintf(fp, "%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n%d 0\n",
			Num(7,5,2),Num(7,7,5),Num(8,1,3), Num(8,6,4), Num(9,2,3), Num(9,3,5));*/
	//首先根据已经保存的答案还原数独终盘储存在init数组里
	int ans[1000], i, x, y, n;//储存答案
	char t[1027], ch;
	fgets(t, 1027, fp2);//读掉第一行
	fscanf_s(fp2, "%c", &ch);//读掉第一个字母
	for (i = 1; i <= 999; i++)
		fscanf_s(fp2, "%d", &ans[i]);
	for (i = 1; i <= 61; i++)//将初始格局读入init数组
	{
		num_to_pos(i, x, y);//第i个蜂巢位于x行y列
		for (n = 1; n <= 9; n++)
			if (ans[Num(x, y, n)] > 0)//填入x行y列的数字
			{
				init[x][y] = n;
				break;
			}
	}
	fclose(fp2);
	//然后随机选取若干蜂巢生成初始格局
	do
	{
		int temp = fixed;
		memset(vis, 0, 100 * sizeof(int));
		fopen_s(&fp1, s, "w");
		if (fp1 == NULL)
		{
			printf("file open error!");
			exit(-1);
		}
		fprintf(fp1, "p cnf %d %d\n", cnt_lit, cnt_cl + fixed);
		while (temp--)//在终盘中随机选择fixed个格子
		{
			do
			{
				x = rand() % 9 + 1;
				y = rand() % 9 + 1;
			} while (!in(x, y) || vis[x][y]);
			vis[x][y] = init[x][y];
			fprintf(fp1, "%d 0\n", Num(x, y, init[x][y]));
		}
		fclose(fp1);
		Translate();
		printf("生成初始格局：\n");
		show(vis); printf("\n");
		ReadCnf0(s);
	} while (DpllSolve0(s, 1) != 1);
	//当随机生成的格局存在多解时，格局作废，重新生成
	//生成的约束条件储存在文件"other cnf\\hanidoku.cnf"中
}