#include "Tetris.h"
#include <time.h>
#include <stdlib.h>
#include "Block.h"
#include <conio.h>
#include <mmsystem.h>
#include <fstream>
#include <iostream>
#pragma comment(lib, "winmm.lib")
#define MAX_LEVEL 5
#define RECORDER_FILE "recorder.txt"
const int SPEED_NORMAL[MAX_LEVEL] = { 500,450,400,350,300 };
const int SPEED_QUICK = 30; 

Tetris::Tetris(int rows, int cols, int left, int top, int blockSize)
{
	this->rows = rows;
	this->cols = cols;
	leftMargin = left;
	topMargin = top;
	this->blockSize = blockSize;

	for (int i = 0; i < rows; i++) {
		vector<int> mapRow;
		for (int j = 0; j < cols; j++) {
			mapRow.push_back(0);
		}
		map.push_back(mapRow);
	}
}

void Tetris::init()
{
	delay = SPEED_NORMAL[0];

	
	srand(time(NULL));

	
	initgraph(938, 896);

	
	loadimage(&imgBg, L"res/bg2.png");
	loadimage(&imgover, L"res/over.png");
	loadimage(&imgwin, L"res/win.png");
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			map[i][j] = 0;
		}
	}
	score = 0;
	lineCount = 0;
	level = 1;
	ifstream file(RECORDER_FILE);
	if (!file.is_open()) {
		std::cout << RECORDER_FILE << "打开失败" << endl;
	}
	else {
		file >> highestScore;
	}
	file.close();
	gameover = false;
}

void Tetris::play()
{
	init();
	nextBlock = new Block;
	curBlock = nextBlock;
	nextBlock = new Block;
	int timer = 0;
	while (1) {
		
		keyEvent();

		timer += getDelay();
		if (timer > delay) {
			timer = 0;
			drop();
			update = true;
		}

		if (update) {
			update = false;
			

			updateWindow(); 

			
			clearLine();
		}
		if (gameover) {
			saveScore();
			displayover();
			system("pause");
			init();
		}
	}
}

void Tetris::keyEvent()
{
	unsigned char ch;
	bool rotateflag = false;
	int dx = 0;
		if (_kbhit()) {
		ch = _getch();
		if (ch == 224) {
			ch = _getch();
			switch (ch) {
			case 72: 
				rotateflag = true;
				break;
			case 80:
				delay = SPEED_QUICK;
				break;
			case 75:
				dx = -1;
				break;
			case 77:
				dx = 1;
				break;
			default:
				break;
			}
		}
	}
		if (rotateflag) {
			rotate();
			update = true;
		}
		if (dx != 0) {
			moveLeftRight(dx);
			update = true;
		}
}

void Tetris::updateWindow()
{
	putimage(0, 0, &imgBg); 
	IMAGE** imgs = Block::getimages();
	BeginBatchDraw();
	for (int i = 0; i < rows; i++) {
		for (int j = 0;j < cols; j++) {
			if (map[i][j] == 0) {
				continue;
			}
			int x = leftMargin + j * blockSize;
			int y = topMargin + i * blockSize;
			putimage(x, y, imgs[map[i][j] - 1]);
		}
	}
	curBlock->draw(leftMargin, topMargin);
	nextBlock->draw(689, 150);
	drawScore();
	EndBatchDraw();
}


int Tetris::getDelay()
{
	static unsigned long long lastTime = 0;
	unsigned long long currentTime = GetTickCount();

	if (lastTime == 0) {
		lastTime = currentTime;
		return 0;
	}
	else {
		int ret = currentTime - lastTime;
		lastTime = currentTime;
		return ret;
	}
}



void Tetris::drop()
{
	bakBlock = *curBlock;
	curBlock->drop();
	if (!curBlock->blockInMap(map)) {
		bakBlock.solidify(map);
		delete curBlock;
		curBlock = nextBlock;
		nextBlock = new Block;
		checkOver();

	}
	delay = SPEED_NORMAL[level-1];
}

void Tetris::clearLine()
{
	/*for (int i = 0; i < rows; i++) {
		bool fullLine = true;
		for (int j = 0; j < cols; j++) {
			if (map[i][j] == 0) {
				fullLine = false;
				break;
			}
		}
		if (fullLine) {
			for (int k = i; k > 0; k--) {
				map[k] = map[k - 1];
			}
			map[0] = vector<int>(cols, 0);
		}
	}*/
	int lines = 0;
	int k = rows - 1;
	for (int i = rows - 1;i >= 0;i--) {
		int count = 0;
		for (int j = 0;j < cols;j++) {
			if (map[i][j] != 0) {
				count++;
			}
			map[k][j] = map[i][j];
		}
		if (count < cols) {
			k--;
		}
		else {
			lines++;
		}
		
	}
	if (lines > 0) {
		int addScore[4] = { 10,30,60,80 };
		score += addScore[lines - 1];
		mciSendString(L"play res/xiaochu1.mp3", 0, 0, 0);
		update = true;

		level = (score + 90) / 100;
		if (level > MAX_LEVEL) {
			gameover = true;
		}
		lineCount += lines;

	}
	
}

void Tetris::moveLeftRight(int offset)
{
	bakBlock = *curBlock;
	curBlock->moveLeftRight(offset);
	if (!curBlock->blockInMap(map)) {
		*curBlock = bakBlock;
	}
}

void Tetris::rotate()
{
	if (curBlock->getBlockType() == 7) {
		return;
	}
	bakBlock = *curBlock;
	curBlock->rotate();
	if (!curBlock->blockInMap(map)) {
		*curBlock = bakBlock;
	}
}
void Tetris::drawScore() {
	settextcolor(RGB(180,180,180));
	LOGFONT lf;
	memset(&lf, 0, sizeof(lf));
	lf.lfHeight = 60;
	lf.lfWidth = 30;
	lf.lfWeight = FW_NORMAL;
	lf.lfQuality = ANTIALIASED_QUALITY; // Use ClearType for smooth text
	wcscpy_s(lf.lfFaceName, L"微软雅黑");
	settextstyle(&lf);
	setbkmode(TRANSPARENT);
	wchar_t scoreText[32];
	swprintf_s(scoreText, sizeof(scoreText)/sizeof(wchar_t), L" %d", score);
	outtextxy(670, 727, scoreText);
	swprintf_s(scoreText, sizeof(scoreText) / sizeof(wchar_t), L" %d", lineCount);
	int xPos = 224 - lf.lfWidth * wcslen(scoreText);
	outtextxy(xPos, 817, scoreText);
	swprintf_s(scoreText, sizeof(scoreText) / sizeof(wchar_t), L" %d", level);
	outtextxy(224-30, 727, scoreText);
	swprintf_s(scoreText, sizeof(scoreText) / sizeof(wchar_t), L" %d", highestScore);;
	outtextxy(670, 817, scoreText);
}
void Tetris::checkOver() {
	/*for (int j = 0; j < cols; j++) {
		if (map[0][j] != 0) {
			if (score > highestScore) {
				ofstream file(RECORDER_FILE);
				if (!file.is_open()) {
					std::cout << RECORDER_FILE << "打开失败" << endl;
				}
				else {
					file << score;
				}
				file.close();
			}
			MessageBox(GetHWnd(), L"游戏结束！", L"提示", MB_OK);
			init();
			break;
		}
	}*/
	gameover = (curBlock->blockInMap(map) == false);
}
void Tetris::saveScore() 
{
	if (score > highestScore) {
		highestScore = score;
		ofstream file(RECORDER_FILE);
		file << highestScore;
		file.close();
	}
}
void Tetris::displayover() 
{
	mciSendString(L"stop res/bg.mp3", 0, 0, 0);
	if (level < MAX_LEVEL) {
		putimage(263, 361, &imgover);
		mciSendString(L"play res/over.mp3", 0, 0, 0);
	}
	else {
		putimage(263, 361, &imgwin);
		mciSendString(L"play res/win.mp3", 0, 0, 0);
	}
}