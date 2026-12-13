#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <shellscalingapi.h>
// #include <vector>
#include <string>
// #include <cstdlib>

#pragma comment(lib, "Shcore.lib")


constexpr wchar_t WINDOW_CLASS[] = L"BlackScreenSaverClass";

// std::vector<HWND> g_windows;
POINT g_initialMouse{};
bool g_firstMouseMove = true;

////////////////////////////////////////////////////////////////////////////////
// Utility
////////////////////////////////////////////////////////////////////////////////

void ExitScreenSaver()
{
	PostQuitMessage(0);
}

////////////////////////////////////////////////////////////////////////////////
// Window Procedure
////////////////////////////////////////////////////////////////////////////////

LRESULT CALLBACK WndProc(
	HWND hwnd,
	UINT msg,
	WPARAM wParam,
	LPARAM lParam)
{
	switch (msg)
	{
	case WM_CREATE:
		return 0;

	case WM_ERASEBKGND:
		return 1;

	case WM_PAINT:
	{
		PAINTSTRUCT ps;

		HDC hdc = BeginPaint(hwnd, &ps);

		RECT rc;
		GetClientRect(hwnd, &rc);

		FillRect(
			hdc,
			&rc,
			static_cast<HBRUSH>(
				GetStockObject(BLACK_BRUSH)));

		EndPaint(hwnd, &ps);

		return 0;
	}

	case WM_MOUSEMOVE:
	{
		if (g_firstMouseMove)
		{
			g_firstMouseMove = false;
			return 0;
		}

		POINT pt{};
		GetCursorPos(&pt);

		if (abs(pt.x - g_initialMouse.x) > 2 ||
			abs(pt.y - g_initialMouse.y) > 2)
		{
			ExitScreenSaver();
		}

		return 0;
	}

	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
	case WM_XBUTTONDOWN:
	case WM_MOUSEWHEEL:

	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
	case WM_CHAR:

		ExitScreenSaver();
		return 0;

	case WM_ACTIVATEAPP:

		if (wParam == FALSE)
		{
			ExitScreenSaver();
		}

		return 0;

	case WM_CLOSE:

		ExitScreenSaver();
		return 0;
	}

	return DefWindowProc(
		hwnd,
		msg,
		wParam,
		lParam);
}

////////////////////////////////////////////////////////////////////////////////
// Monitor Enumeration
////////////////////////////////////////////////////////////////////////////////

BOOL CALLBACK MonitorEnumProc(
	HMONITOR hMonitor,
	HDC,
	LPRECT,
	LPARAM lParam)
{
	HINSTANCE hInstance =
		reinterpret_cast<HINSTANCE>(lParam);

	MONITORINFO mi{};
	mi.cbSize = sizeof(mi);

	if (!GetMonitorInfo(
		hMonitor,
		&mi))
	{
		return TRUE;
	}

	const RECT& rc = mi.rcMonitor;

	HWND hwnd = CreateWindowExW(
		WS_EX_TOPMOST |
		WS_EX_TOOLWINDOW,
		WINDOW_CLASS,
		L"",
		WS_POPUP,
		rc.left,
		rc.top,
		rc.right - rc.left,
		rc.bottom - rc.top,
		nullptr,
		nullptr,
		hInstance,
		nullptr);

	if (hwnd)
	{
		ShowWindow(hwnd, SW_SHOW);
		UpdateWindow(hwnd);

		// g_windows.push_back(hwnd);
	}

	return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
// Full Screen Mode
////////////////////////////////////////////////////////////////////////////////

int RunScreenSaver(HINSTANCE hInstance)
{
	GetCursorPos(&g_initialMouse);

	ShowCursor(FALSE);

	EnumDisplayMonitors(
		nullptr,
		nullptr,
		MonitorEnumProc,
		reinterpret_cast<LPARAM>(hInstance));

	MSG msg{};

	while (GetMessage(
		&msg,
		nullptr,
		0,
		0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	ShowCursor(TRUE);

	return static_cast<int>(msg.wParam);
}

////////////////////////////////////////////////////////////////////////////////
// Preview Mode
////////////////////////////////////////////////////////////////////////////////

int RunPreview(
	HINSTANCE hInstance,
	HWND hParent)
{
	RECT rc{};

	GetClientRect(
		hParent,
		&rc);

	HWND hwnd = CreateWindowExW(
		0,
		WINDOW_CLASS,
		L"",
		WS_CHILD | WS_VISIBLE,
		0,
		0,
		rc.right,
		rc.bottom,
		hParent,
		nullptr,
		hInstance,
		nullptr);

	if (!hwnd)
		return -1;

	MSG msg{};

	while (GetMessage(
		&msg,
		nullptr,
		0,
		0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return static_cast<int>(msg.wParam);
}

////////////////////////////////////////////////////////////////////////////////
// Configuration Mode
////////////////////////////////////////////////////////////////////////////////

void RunConfiguration(HWND owner)
{
	MessageBoxW(
		owner,
		L"Questo screen saver non dispone di impostazioni.",
		L"Black Screen Saver",
		MB_OK | MB_ICONINFORMATION);
}

////////////////////////////////////////////////////////////////////////////////
// Command Line Parsing
////////////////////////////////////////////////////////////////////////////////

int WINAPI wWinMain(
	HINSTANCE hInstance,
	HINSTANCE,
	PWSTR lpCmdLine,
	int)
{
	SetProcessDpiAwarenessContext(
		DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	WNDCLASSW wc{};

	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hbrBackground =
		static_cast<HBRUSH>(
			GetStockObject(BLACK_BRUSH));

	wc.lpszClassName = WINDOW_CLASS;

	if (!RegisterClassW(&wc))
	{
		return 1;
	}

	std::wstring args =
		lpCmdLine ? lpCmdLine : L"";

	for (auto& ch : args)
	{
		ch = towlower(ch);
	}

	//
	// /s
	//
	if (args.find(L"/s") != std::wstring::npos)
	{
		return RunScreenSaver(hInstance);
	}

	//
	// /p
	//
	if (args.find(L"/p") != std::wstring::npos)
	{
		size_t pos = args.find(L' ');

		if (pos != std::wstring::npos)
		{
			UINT_PTR value =
				_wcstoui64(
					args.substr(pos + 1).c_str(),
					nullptr,
					10);

			HWND hParent =
				reinterpret_cast<HWND>(value);

			if (hParent)
			{
				return RunPreview(
					hInstance,
					hParent);
			}
		}

		return 0;
	}

	//
	// /c
	//
	if (args.find(L"/c") != std::wstring::npos)
	{
		RunConfiguration(nullptr);
		return 0;
	}

	//
    // Fallback (Nessun parametro o parametro sconosciuto) -> avvio screensaver
    //
	return RunScreenSaver(hInstance);

}