#include "Windows.h"
#include "string"
#pragma comment(lib, "Msimg32.lib") // библиотека нужна для работы метода TransparentBlt

//стурктура где храняться данные о windows окне
struct
{
	//дескрипторы, контейнеры и буфферы для windows
	RECT rc;
	HINSTANCE hIns;
	HWND hWnd;
	HDC dev_cont, contx;
	MSG msg;
	BOOL gbool = true;

	//определяет размер экрана в вашей сиситеме
	int width = GetSystemMetrics(SM_CXSCREEN), height = GetSystemMetrics(SM_CYSCREEN);
	int startPosX = 0, startPosY = 0;
	bool fullscreen = false;

} window;
struct {
	int x;
	int y;
}player;

struct {
	int x = 200;
	int y = 300;
}cup;
struct {
	int x = player.x + 102;
	int y = player.y + 100;
}shot;
struct {
	int x = 100;
	int y = 200;
}bandit;

bool ddddd (
	int x1, int y1, 
	int w1, int h1,
	int x2, int y2,
	int w2, int h2
)
{
	if (x1 < x2 + w2 &&
		x1 + w1 > x2 &&
		y1 < y2 + h2 &&
		y1 + h1 > y2)
	{
		return true;
	}
	else
	{
		return false;
	}
}



//обработка потока сообщений
static LRESULT CALLBACK WindowProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_CLOSE:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, msg, wParam, lParam);
	}
};

//создания windows окна
void InitWindow()
{
	//имя класса окна
	const char* NameClass = "Window";

	//размер окна
	window.rc = { 0,0,window.width,window.height
	};

	//учет размера
	AdjustWindowRect(&window.rc, WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU, FALSE);

	//дескриптор класса окна
	WNDCLASSEX wc = { 0 };
	wc.cbSize = sizeof(wc);
	wc.lpszClassName = NameClass;
	wc.hInstance = window.hIns;
	wc.lpfnWndProc = &WindowProc;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);

	//регистрация класса окна
	auto NameClassId = RegisterClassEx(&wc);

	// диструкторы окна
	if (window.fullscreen)
	{
		window.hWnd = CreateWindowEx(
			WS_EX_TOPMOST,
			MAKEINTATOM(NameClassId),
			"project_test",
			WS_POPUP | WS_VISIBLE,
			window.startPosX, window.startPosY,
			window.rc.right - window.rc.left,
			window.rc.bottom - window.rc.top,
			NULL,
			NULL,
			window.hIns,
			NULL
		);
	}
	else
	{
		window.hWnd = CreateWindowEx(
			NULL,
			MAKEINTATOM(NameClassId),
			"project_test",
			WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU,
			window.startPosX,
			window.startPosY,
			window.rc.right - window.rc.left,
			window.rc.bottom - window.rc.top,
			NULL,
			NULL,
			window.hIns,
			NULL
		);
	}

	//показ окна
	ShowWindow(window.hWnd, SW_SHOW);
}

//начало обрезки изображения
HRGN BEGIN_CLIP(HDC hdc, int x, int y, int w, int h)
{
	HRGN _clip_rgn = CreateRectRgn((x), (y), (x)+(w), (y)+(h));
	SelectClipRgn((hdc), _clip_rgn);

	return _clip_rgn;
}
//конец обрезки изображения
void END_CLIP(HDC hdc, HRGN _clip_rgn)
{
	SelectClipRgn((hdc), NULL);
	DeleteObject(_clip_rgn);
}

//отрисовка изображений .bmp
void ShowBitmap(HDC hDC, int x, int y, int x1, int y1, HBITMAP hBitmap, bool alpha = false)
{
	HBITMAP hbm, hOldbm;
	HDC hMemDC;
	BITMAP bm;

	hMemDC = CreateCompatibleDC(hDC); // Создаем контекст памяти, совместимый с контекстом отображения
	hOldbm = (HBITMAP)SelectObject(hMemDC, hBitmap);// Выбираем изображение bitmap в контекст памяти

	if (hOldbm) // Если не было ошибок, продолжаем работу
	{
		GetObject(hBitmap, sizeof(BITMAP), (LPSTR)&bm); // Определяем размеры изображения

		if (alpha)
		{
			TransparentBlt(window.contx, x, y, x1, y1, hMemDC, 0, 0, bm.bmWidth, bm.bmHeight, RGB(255, 255, 255));//все пиксели белого цвета будут интепретированы как прозрачные
		}
		else
		{
			StretchBlt(hDC, x, y, x1, y1, hMemDC, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY); // Рисуем изображение bitmap
		}

		SelectObject(hMemDC, hOldbm);// Восстанавливаем контекст памяти
	}

	DeleteDC(hMemDC); // Удаляем контекст памяти
}

//загрузка данных из файла .bmp
HBITMAP GetHBITMAP(const LPCSTR& NameImage)
{
	return (HBITMAP)LoadImageA(NULL, NameImage, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
}

//рисование заливкой
void FillTile(HDC hdc, int px, int py, int size, COLORREF color)
{
	RECT r = { px, py, px + size, py + size };
	HBRUSH br = CreateSolidBrush(color);
	FillRect(hdc, &r, br);
	DeleteObject(br);
}

//ковертирует число в текст для WriteText
LPCSTR ConvertNumInText(float num)
{
	static char txt[32];
	_snprintf_s(txt, sizeof(txt), _TRUNCATE, "%.2f", num);
	return txt;
}

//печатает текст
void WriteText(int x, int y, LPCSTR Text, COLORREF color = RGB(255, 255, 255))
{
	//поиграем шрифтами и цветами
	SetTextColor(window.contx, color);
	SetBkColor(window.contx, RGB(0, 0, 0));
	SetBkMode(window.contx, TRANSPARENT);
	HFONT hFont = CreateFontW(
		70, 0, 0, 0, FW_BOLD, 0, 0, 0,
		RUSSIAN_CHARSET,
		OUT_DEFAULT_PRECIS,
		CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE,
		L"CALIBRI"
	);

	auto hTmp = (HFONT)SelectObject(window.contx, hFont);

	TextOutA(window.contx, x, y, Text, strlen(Text));

	SelectObject(window.contx, hTmp);
	DeleteObject(hFont);
}

int power;
int r = 200;
bool enemy = true;
bool bomb = false;
int LR = 1;
int UD = 0;

//обновление изображений

void UpdateImage()
{
	BitBlt(window.dev_cont, 0, 0, window.width, window.height, window.contx, 0, 0, SRCCOPY);
	//отрисовка заднего фона
	ShowBitmap(window.contx, 0, 0, window.width, window.height, GetHBITMAP("forest.bmp"));
	ShowBitmap(window.contx, player.x, player.y, 100,200, GetHBITMAP("player.bmp"));
	ShowBitmap(window.contx, cup.x, cup.y, 50, 50, GetHBITMAP("cup.bmp"));
	if (enemy == true)
	{
		ShowBitmap(window.contx, bandit.x, bandit.y, 100, 200, GetHBITMAP("bandit.bmp"));
	}
	WriteText(100, 60, "колизия");
	
}


//загрузка модулей приложения
void InitApp()
{
	//создание и иниализация контекста устройсва и девайс устройства
	window.dev_cont = GetDC(window.hWnd);
	window.contx = CreateCompatibleDC(window.dev_cont);
	SelectObject(window.contx, CreateCompatibleBitmap(window.dev_cont, window.width, window.height));

}
void cool()
{
	if (ddddd(
		player.x, player.y,
		100, 200,
		cup.x, cup.y,
		50, 50
	))
	{
		int right = player.x + 100 - cup.x ;
		int left = cup.x +50 - player.x;
		int up = cup.y + 50 - player.y  ;
		int dawn = player.y + 200-  cup.y ;

		
	    /* if (left > right)
			 WriteText(100, 160, ConvertNumInText(right), RGB(255, 0, 0));
		 else 
			 WriteText(100, 160, ConvertNumInText(left), RGB(255, 0, 0));

		 if (up > dawn)
		 WriteText(100, 160, ConvertNumInText(dawn), RGB(255, 0, 0));
		 else
			 WriteText(100, 160, ConvertNumInText(up), RGB(255, 0, 0));*/
		int a = min(left, right);
		int b = min(up , dawn);

		if (a > b)
		{
			if (up > dawn)
			{
				player.y = cup.y - 200;
				cup.y += 1;
			}
			else
			{
					player.y = cup.y + 50;
					cup.y -= 1;
			}
		}
		else
		{
			if (left > right)
			{
				player.x = cup.x - 100;
				cup.x += 1;
			}
			else
			{
				player.x = cup.x + 50;
				cup.x -= 1;
			}
		}
	}
}
void ban() 
{
	if (player.x < bandit.x + 50 + r &&
		player.x + 100 > bandit.x + 50 - r &&
		player.y < bandit.y + 100 + r &&
		player.y + 200 > bandit.y + 100 - r)
	{
		if (bandit.x > player.x)
		{
			bandit.x -= 1;
		}
		else
		{
			bandit.x += 1;
		}
		if (bandit.y > player.y)
		{
			bandit.y -= 1;
		}
		else
		{
			bandit.y += 1;
		}
	}
}
void boom()
{


	if (GetAsyncKeyState('E'))
	{
		shot.x = player.x + 102;
		shot.y = player.y + 100;
		bomb = true;
	}
	if (bomb == false)
	{


	}
	else 
	{
		ShowBitmap(window.contx, shot.x, shot.y, 20, 5, GetHBITMAP("shot.bmp"));
		if (LR == 1)
		{
			shot.x += 10;
		}
		else if (LR == -1)
		{
			shot.x -= 10;
		}
		if (UD == 1)
		{
			shot.y += 10;
		}
		else if (UD == -1)
		{
			shot.y -= 10;
		}

	}
	


}
void cool1 ()
{
	if (ddddd(
		shot.x, shot.y,
		20, 5,
		cup.x, cup.y,
		50, 50
	))
	{
		bomb = false;
		power = 50;
		
	}
	if (power != 0)
	{
		cup.x += 10;
		power -= 10;
	}

}
void kill() 
{
	if (ddddd(
		shot.x, shot.y,
		20, 5,
		bandit.x, bandit.y,
		100, 200
	))
	{
		bomb = false;
		enemy = false;
	}
}

//обновление приложения
void UpdateApp()
{
	cool();
	cool1();
	boom();
	ban();
	kill();
}


//обработка команд устройств ввода
void UpdateKeyCode()
{
	if (GetAsyncKeyState('A'))
	{
		player.x -= 2;
		LR = -1;
		UD = 0;
	}
	if (GetAsyncKeyState('W'))
	{
		player.y -= 2;
		LR = 0;
		UD = -1;
	}
	if (GetAsyncKeyState('S'))
	{
		player.y += 2;
		UD = 1;
		LR = 0;
	}
	if (GetAsyncKeyState('D'))
	{
		player.x += 2;
		UD = 0;
		LR = 1;
	}

	
	
	//выход из приложения на ESC
	if (GetAsyncKeyState(VK_ESCAPE))
	{

		window.msg.message = WM_QUIT;
	}
}

//вход в программу
int CALLBACK WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR lpCmdLine,
	int nShowCmd)
{
	window.hIns = hInstance;
	InitWindow();
	InitApp();

	//основной цикл обновления приложения
	while (window.gbool)
	{
		//обработка соощений для окна
		while (PeekMessage(&window.msg, NULL, 0, 0, PM_REMOVE))
		{
			UpdateKeyCode();

			//отбработка сообщений
			if (window.msg.message == WM_QUIT)
			{
				window.gbool = false;
				break;
			}
			TranslateMessage(&window.msg);
			DispatchMessage(&window.msg);
		}

		UpdateImage();
		UpdateApp();

		//задержка обновления
		Sleep(16);
	}
	return 0;
}