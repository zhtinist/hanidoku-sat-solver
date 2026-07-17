#include"head.h"
#include<graphics.h>
#include<windows.h>
#include<time.h>
#define WAIT_TIME 1000
#define STARTX 180//蜂窝左界横坐标
#define STARTY 0//蜂窝上界纵坐标
#define LEAPX 90//x方向上每隔90像素打印一格
#define LEAPY 80//y方向上每隔80像素打印一格
#define COMB_SIZE 150//蜂巢图片尺寸
#define BG_SIZE 54//覆盖图片尺寸
#define EASY 20//简单模式20个格子已知
#define MODERATE 15//中等模式15个格子已知
#define HARD 10//困难模式10个格子已知

extern int init[10][10]; //终盘(正确答案）
extern int vis[10][10];//初始可见蜂窝格局
extern int* solu;//数独答案
int empty[10][10];//供打印空蜂窝时使用
IMAGE img[10], bimg;//蜂巢和背景图结构体
/*char comb[10][22] = {"蜂巢图片\\ima0.jpg","蜂巢图片\\ima1.jpg","蜂巢图片\\ima2.jpg",
"蜂巢图片\\ima3.jpg","蜂巢图片\\ima4.jpg","蜂巢图片\\ima5.jpg","蜂巢图片\\ima6.jpg",
"蜂巢图片\\ima7.jpg","蜂巢图片\\ima8.jpg","蜂巢图片\\ima9.jpg" };*/
struct Comb
{
	int x, y;//蜂巢图片左上角坐标
	int val;
	IMAGE bg;//此蜂巢内部的背景，以便切换数字时还原
	int bgx, bgy;//覆盖图片左上角坐标
};//记录每一个蜂巢的位置及当前的值
//蜂巢图片大小：150*150；中心覆盖图片大小：54*54（单位：像素）

int in(int x, int y);
void print_map();
void show(int ans[10][10]);
void ShowMap(int array[10][10]);
void control();
void f_SAT();
void f_Hanidoku();
void InitImg();
void InitBackground();
void InitComb(struct Comb comb[10][10]);
int FixLevel();
void ClearComb(struct Comb comb[10][10]);
void ProduceTip(struct Comb comb[10][10]);
int CheckComb(struct Comb comb[10][10]);
void PrintInfo();

void control()
//主控函数，输出菜单界面和提示信息，接收用户输入条件
{
	printf("The curriculum design of data structure is loading...\n");
	Sleep(WAIT_TIME);
	IMAGE mimg;//菜单图片结构体;
	loadimage(&mimg, L"蜂巢图片\\menu.jpg");
	label:
	initgraph(mimg.getwidth(), mimg.getheight());	// 根据背景图片大小创建绘图窗口
	putimage(0, 0, &mimg);//打印图片
	MOUSEMSG msg;
	while (1)//实时检测鼠标点击位置，根据左键的坐标跳转到相应功能模块
	{
		msg = GetMouseMsg();
		if (msg.uMsg == WM_LBUTTONDOWN&&msg.x>=259&& msg.x<=579)//点击左键且横坐标符合要求
		{
			if (msg.y >= 167 && msg.y <= 297)//左键点击到SAT模块选项内
			{
				closegraph();
				f_SAT();
				goto label;
			}
			if (msg.y >= 335 && msg.y <= 466)//左键点击到Hanidoku模块选项内
			{
				closegraph();
				f_Hanidoku();
				goto label;
			}
			if (msg.y >= 496 && msg.y <= 627)//左键点击到exit模块选项内
			{
				closegraph();
				return;
			}
		}
	}
}

void f_SAT()
//基于DPLL的SAT求解相关功能模块
{
	FILE* fp;
	char str[] = "算例文件名\\文件名.txt";
	char t[200], filename[200];
	fopen_s(&fp, str, "r");
	if (fp == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	while (fgets(t, 200, fp))//加载储存算例文件名的文件并在屏幕上输出
		printf("%s", t);
	printf("Input Filename:");
	scanf_s("%s", filename,200);
	while (filename[0] != '0')
	{
		double t1, t2, t3, t4;

		ParseCnf4(filename);
		PrintCnf4();
		printf("版本4：改进了变元选择策略（每次选取最短子句中的文字优先赋值）;增加预处理操作\n");
		t4 = DpllSolve4(filename);//改进了变元选择策略（每次选取最短子句中的文字优先赋值）;增加预处理操作

		printf("版本3：改进了变元选择策略（每次选取最短子句出现频率最大者优先赋值）;增加预处理操作\n");
		ParseCnf3(filename);
		t3 = DpllSolve3(filename);//改进了变元选择策略（每次选取最短子句出现频率最大者优先赋值）;增加预处理操作

		printf("版本2：改进了数据结构\n");
		ParseCnf2(filename);
		t2 = DpllSolve2(filename);//改进了数据结构

		printf("版本1：原始版本\n");
		ParseCnf(filename);
		t1 = DpllSolve(filename);//原始版本

		printf("1->2性能优化率:%lf%%\n", t1 == 0 ? 0.000000 : (t1 - t2) / t1 * 100);
		printf("1->3性能优化率:%lf%%\n", t1 == 0 ? 0.000000 : (t1 - t3) / t1 * 100);
		printf("1->4性能优化率:%lf%%\n", t1 == 0 ? 0.000000 : (t1 - t4) / t1 * 100);

		printf("Input Filename:");
		scanf_s("%s", filename, 200);
	}
}

void print_map()
//根据算例求解的结果，输出蜂窝数独的正确答案
{
	int i, j, h, l, n;
	for (i = 1; i <= 4; i++)
	{
		for (j = 1; j <= 5 - i; j++)
			putchar(' ');
		for (j = 1; j <= i + 4; j++)
		{
			h = i, l = j;//第h行第l列
			for (n = 1; n <= 9; n++)//检查该格填哪一个数字
				if (solu[Num(h, l, n)] == 1)
					printf("%d ", n);
		}
		putchar('\n');
	}
	for (j = 1; j <= 9; j++)
	{
		h = 5, l = j;//第h行第l列
		for (n = 1; n <= 9; n++)//检查该格填哪一个数字
			if (solu[Num(h, l, n)] == 1)
				printf("%d ", n);
	}
	putchar('\n');
	for (i = 4; i >= 1; i--)
	{
		for (j = 1; j <= 5 - i; j++)
			putchar(' ');
		for (j = 1; j <= i + 4; j++)
		{
			h = 10 - i, l = j;//第h行第l列
			for (n = 1; n <= 9; n++)//检查该格填哪一个数字
				if (solu[Num(h, l, n)] == 1)
					printf("%d ", n);
		}
		putchar('\n');
	}
}

void InitImg()
//初始化图片数组
{
	loadimage(&img[0], L"蜂巢图片\\ima0.jpg");
	loadimage(&img[1], L"蜂巢图片\\ima1.jpg");
	loadimage(&img[2], L"蜂巢图片\\ima2.jpg");
	loadimage(&img[3], L"蜂巢图片\\ima3.jpg");
	loadimage(&img[4], L"蜂巢图片\\ima4.jpg");
	loadimage(&img[5], L"蜂巢图片\\ima5.jpg");
	loadimage(&img[6], L"蜂巢图片\\ima6.jpg");
	loadimage(&img[7], L"蜂巢图片\\ima7.jpg");
	loadimage(&img[8], L"蜂巢图片\\ima8.jpg");
	loadimage(&img[9], L"蜂巢图片\\ima9.jpg");
}

void InitBackground()
//根据背景图大小初始化图形界面，打印空蜂巢，同时储存背景图
{
	loadimage(&bimg, L"蜂巢图片\\background.jpg");
	initgraph(bimg.getwidth(), bimg.getheight());	// 根据背景图片大小创建绘图窗口
	putimage(0, 0, &bimg);//打印背景
	ShowMap(empty);//打印空蜂巢
}

void ShowMap(int array[10][10])
//打印蜂巢的图形化界面
{
	int x, y;//输出屏幕:x:横坐标;列;y:纵坐标,行
	int i, j, n;//初始化格局:i:行;j:列
	int lenx = 90,leny=80,st;
	
	for (i = 1, y = STARTY; i <= 5; i++,y+=LEAPY)
	{
		for (j = 1, x = STARTX + (5 - i) * LEAPX / 2; j <= i + 4; j++, x += LEAPX)
			putimage(x, y, &img[array[i][j]], SRCAND);
	}	
	for (i = 4; i >=1; i--, y += LEAPY)
	{
		for (j = 1, x = STARTX + (5 - i) * LEAPX / 2; j <= i+4; j++, x += LEAPX)
			putimage(x, y, &img[array[10-i][j]], SRCAND);
	}
}

void InitComb(struct Comb comb[10][10])
//初始化当前蜂窝状况
{
	int i, j, x, y;
	for (i = 1; i <= 9; i++)
		for (j = 1; j <= 9; j++)
			comb[i][j].val = vis[i][j];//给当前蜂巢内的数字赋值
	for (i = 1, y = STARTY; i <= 5; i++, y += LEAPY)
	{
		for (j = 1, x = STARTX + (5 - i) * LEAPX / 2; j <= i + 4; j++, x += LEAPX)
		{
			comb[i][j].x = x;
			comb[i][j].y = y;
			comb[i][j].bgx = x + (COMB_SIZE - BG_SIZE) / 2;
			comb[i][j].bgy = y + (COMB_SIZE - BG_SIZE) / 2;
			getimage(&comb[i][j].bg, comb[i][j].bgx, comb[i][j].bgy, BG_SIZE, BG_SIZE);
			//让bg指向截取的背景图片
		}
	}
	for (i = 4; i >= 1; i--, y += LEAPY)
	{
		for (j = 1, x = STARTX + (5 - i) * LEAPX / 2; j <= i + 4; j++, x += LEAPX)
		{
			comb[10-i][j].x = x;
			comb[10-i][j].y = y;
			comb[10-i][j].bgx = x + (COMB_SIZE - BG_SIZE) / 2;
			comb[10-i][j].bgy = y + (COMB_SIZE - BG_SIZE) / 2;
			getimage(&comb[10-i][j].bg, comb[10-i][j].bgx, comb[10-i][j].bgy, BG_SIZE, BG_SIZE);
			//让bg指向截取的背景图片
		}
	}//为每一个蜂窝的坐标赋值
}

int FixLevel()
//根据玩家选择设定蜂巢已知格子数
{
	MOUSEMSG msg;
	while (1) 
	{
		msg = GetMouseMsg();
		if (msg.uMsg == WM_LBUTTONDOWN) 
		{
			//printf("你点击了鼠标左键%d %d\n", msg.x, msg.y);
			if (msg.x >= 18 && msg.x <= 152)//点击左侧选项
			{
				if (msg.y >= 110 && msg.y <= 164)//简单模式
					return EASY;
				if (msg.y >= 217 && msg.y <= 271)//中等模式
					return MODERATE;
				if (msg.y >= 318 && msg.y <= 372)//困难模式
					return HARD;
				if (msg.y >= 414 && msg.y <= 468)//操作说明
					system("notepad.exe tips\\操作说明.txt");
				if (msg.y >= 510 && msg.y <= 564)//游戏规则
					system("notepad.exe tips\\游戏规则.txt");
				if (msg.y >= 602 && msg.y <= 656)//常见问题
					system("notepad.exe tips\\常见问题.txt");
			}
			if (msg.x >= 1077 && msg.x <= 1211)//点击右侧选项
			{
				if (msg.y >= 602 && msg.y <= 656)//退出游戏
					return -1;
				if (msg.y >= 110 && msg.y <= 164|| msg.y >= 217 && msg.y <= 271||
					msg.y >= 318 && msg.y <= 372|| msg.y >= 414 && msg.y <= 468||
					msg.y >= 510 && msg.y <= 564)//点击无效位置
				{
					char s1[] = "请先设定游戏难度！";
					char s2[] = "错误提示";
					MessageBoxA(0, s1, s2, MB_OK | MB_SYSTEMMODAL);
				}
			}
		}//end_if (msg.uMsg == WM_LBUTTONDOWN) 
	}//end_while
}

void ClearComb(struct Comb comb[10][10])
//清空所有蜂巢
{
	int i, j;
	for (i = 1; i <= 5; i++)
	{
		for (j = 1; j <= i + 4; j++)
			putimage(comb[i][j].bgx, comb[i][j].bgy,&comb[i][j].bg);
		//在每一个蜂巢里打印原始背景
	}
	for (i = 4; i >= 1; i--)
	{
		for (j = 1; j <= i + 4; j++)
			putimage(comb[10-i][j].bgx, comb[10-i][j].bgy, &comb[10-i][j].bg);
		//在每一个蜂巢里打印原始背景
	}
}

void ProduceTip(struct Comb comb[10][10])
//随机挑选一个填写错误的蜂巢提示答案
{
	srand(time(NULL));
	int x, y;
	do
	{
		x = rand() % 9 + 1;
		y = rand() % 9 + 1;
	} while (!in(x, y) || comb[x][y].val == init[x][y]);
	char s1[50];
	sprintf_s(s1, "%d行%d列填数字%d", x, y, init[x][y]);//将提示信息输入字符串
	char s2[] = "答案提示";
	MessageBoxA(0, s1, s2, MB_OK | MB_SYSTEMMODAL);
}

int CheckComb(struct Comb comb[10][10])
//检查答案是否正确并输出提示
{
	int i, j, True=1;
	for (i = 1; i <= 5; i++)//遍历每一个蜂巢检查所填数字是否与答案一致
	{
		for (j = 1; j <= i + 4; j++)
			if (comb[i][j].val != init[i][j])
			{
				True = 0;
				break;
			}
		if (!True)
			break;
	}
	if(True)//继续检查下一部分
		for (i = 4; i >= 1; i--)
		{
			for (j = 1; j <= i + 4; j++)
				if (comb[10 - i][j].val != init[10 - i][j])
				{
					True = 0;
					break;
				}
			if (!True)
				break;
		}
	char s1[20];
	if(True)
		strcpy_s(s1,sizeof(s1)/ sizeof(s1[0]), "答案正确");
	else
		strcpy_s(s1,sizeof(s1)/ sizeof(s1[0]), "答案错误");
	char s2[] = "检查结论";
	MessageBoxA(0, s1, s2, MB_OK | MB_SYSTEMMODAL);
	return True;
}

void PrintInfo()
//在显示答案后打印求解信息
{
	char filename[] = "answer to hanidoku\\ans.res", t[1027];
	FILE* fp;
	fopen_s(&fp, filename, "r");
	if (fp == NULL)
	{
		printf("file open error!");
		exit(-1);
	}
	do
	{
		fgets(t, 1027, fp);
	} while (t[0] != 't');//读取最后一行的时间信息
	int time=0, cnt=0,i;
	for (i = 2; t[i] != ' '; i++)//先逐位读取时间
		time = time * 10 + t[i] - '0';
	for (i = i + 1; t[i] != 0 && t[i] != '\n'; i++)//再逐位读取分支执行次数
		cnt = cnt * 10 + t[i] - '0';
	printf("数独求解耗时:%dms,分支执行次数:%d\n", time, cnt);
	fclose(fp);
}

void f_Hanidoku()
//游戏生成、转化、求解等处理模块
{
	int fixed;
	struct Comb comb[10][10] = { 0 };//记录蜂巢信息的数组，包括坐标，数字，背景图

	InitImg();//初始化图片数组，让函数能够调用1-9的图片
	InitBackground();//打印背景图和空蜂巢
label:
	/*等待用户输入*/
	fixed=FixLevel();//设定游戏难度
	if (fixed == -1)//退出游戏
	{
		closegraph();
		return;
	}
	InitMap(fixed);
	//随机选取一个终盘，根据设定的难度初始化蜂窝，答案储存在init中,初始格局储存在vis中
	InitComb(comb);//将每一个蜂巢的相关信息存入结构体数组

	//控制台信息
	printf("预览：\n");
	printf("初始格局：\n");
	show(vis); printf("\n");
	printf("答案：\n"); 
	show(init); printf("\n");
	
	ShowMap(vis);//在画布上打印初始化格局
	//开始游戏
	int i,j,find;
	MOUSEMSG msg;
	/*等待用户输入*/
	while (1) 
	{
		msg = GetMouseMsg();
		if (msg.uMsg == WM_LBUTTONDOWN)//首先判断是否左键点击选项
		{
			//printf("你点击了鼠标左键%d %d\n", msg.x, msg.y);
			if (msg.x >= 18 && msg.x <= 152)//点击左侧选项
			{
				if (msg.y >= 414 && msg.y <= 468)//操作说明
					system("notepad.exe tips\\操作说明.txt");
				if (msg.y >= 510 && msg.y <= 564)//游戏规则
					system("notepad.exe tips\\游戏规则.txt");
				if (msg.y >= 602 && msg.y <= 656)//常见问题
					system("notepad.exe tips\\常见问题.txt");
			}
			else
			if (msg.x >= 1077 && msg.x <= 1211)//点击右侧选项
			{
				if (msg.y >= 110 && msg.y <= 164)//清空
				{
					ClearComb(comb);//先清空蜂巢
					ShowMap(vis);//再打印游戏开始时的初始格局
				}
				if (msg.y >= 217 && msg.y <= 271)//提示
				{
					ProduceTip(comb);//随机挑选一个填写错误的蜂巢提示答案
				}
				if (msg.y >= 318 && msg.y <= 372)//重来
				{
					ClearComb(comb);//先清空蜂巢
					goto label;
				}
				if (msg.y >= 414 && msg.y <= 468)//提交答案
				{
					int flag=CheckComb(comb);
					//答案正确则重新开始
					if (flag == 1)
					{
						ClearComb(comb);//先清空蜂巢
						goto label;
					}
					//答案错误则游戏继续
				}
				if (msg.y >= 510 && msg.y <= 564)//显示答案
				{
					ClearComb(comb);//先清空蜂巢
					ShowMap(init);//打印答案
					//在控制台上打印求解信息
					PrintInfo();
					while (1)//游戏结束，判断是否点击重来或退出
					{
						msg = GetMouseMsg();
						if (msg.uMsg == WM_LBUTTONDOWN && msg.x >= 1077 && msg.x <= 1211)
						{
							if (msg.y >= 318 && msg.y <= 372)//重来
							{
								ClearComb(comb);//先清空蜂巢
								goto label;
							}
							if (msg.y >= 602 && msg.y <= 656)//退出游戏
								break;
						}
					}
					break;//退出循环只可能是选择了退出
				}
				if (msg.y >= 602 && msg.y <= 656)//退出游戏
					break;
			}//end_if(msg.x >= 1077 && msg.x <= 1211)
		}//end_if (msg.uMsg == WM_LBUTTONDOWN) 
		//若有鼠标点击，遍历所有蜂巢，定位点击区域所在的巢穴，对其中的数字进行增减操作
		if (msg.uMsg == WM_LBUTTONDOWN|| msg.uMsg == WM_RBUTTONDOWN)
		{
			//printf("你点击了鼠标键%d %d\n",msg.x,msg.y);
			find = 0;
			for (i = 1; i <= 9; i++)
			{
				for (j = 1; j <= 9; j++)
				{
					if (comb[i][j].bgx == 0)//非蜂窝元素
						continue;
					if (msg.x >= comb[i][j].bgx && msg.x <= comb[i][j].bgx + BG_SIZE
						&& msg.y >= comb[i][j].bgy && msg.y <= comb[i][j].bgy + BG_SIZE)
						//判断点击区域是否位于蜂窝内部的方框内
					{
						if (vis[i][j] != 0)//初始化时就已确定的蜂巢
						{
							//wchar_t ws1[] = L"固定数字，无法修改!";
							//wchar_t ws2[] = L"错误提示";
							char s1[] = "固定数字，无法修改!";
							char s2[]= "错误提示";
							MessageBoxA(0, s1, s2, MB_OK| MB_SYSTEMMODAL);
							find = 1;
							break;
						}
						switch (msg.uMsg)
						{
						case WM_LBUTTONDOWN:
							comb[i][j].val++;//该蜂巢的数字自增一;
							if (comb[i][j].val == 10)
								comb[i][j].val = 0;
							break;
						case WM_RBUTTONDOWN:
							comb[i][j].val--;//该蜂巢的数字自减一;
							if (comb[i][j].val == -1)
								comb[i][j].val = 9;
							break;
						}
						putimage(comb[i][j].bgx, comb[i][j].bgy, &comb[i][j].bg);//打印原背景覆盖数字
						putimage(comb[i][j].x, comb[i][j].y, &img[comb[i][j].val], SRCAND);
						//更新图片，打印新数字，与原图像素进行与操作
						find = 1;
						break;
					}//end_if_msg
				}//end_for_j
				if (find)
					break;
			}//end_for_i
		}//end_if (msg.uMsg == WM_LBUTTONDOWN|| msg.uMsg == WM_RBUTTONDOWN)
	}//end_while
	closegraph();
	/*while (1) {
		msg = GetMouseMsg();
		if (msg.uMsg == WM_LBUTTONDOWN) {
			printf("你点击了鼠标左键%d %d\n",msg.x,msg.y);
		}
		if (msg.uMsg == WM_RBUTTONDOWN) {
			printf("你点击了鼠标右键%d,%d\n",msg.x, msg.y);
		}
	}*/
}