#include "window.h"

#include <windows.h>
#include <dwmapi.h>
#include <strsafe.h>

#include <wil/registry.h>
#include <wil/result_macros.h>

namespace {
	[[nodiscard]] bool is_dark_mode() noexcept {
		DWORD light_theme{};

		const auto hr = wil::reg::get_value_dword_nothrow(
			HKEY_CURRENT_USER,
			LR"(Software\Microsoft\Windows\CurrentVersion\Themes\Personalize)",
			L"AppsUseLightTheme",
			&light_theme
		);

		return SUCCEEDED(hr) && light_theme == 0;
	}

	void apply_window_theme(HWND hwnd) noexcept {
		const BOOL dark_mode = is_dark_mode();

		LOG_IF_FAILED(DwmSetWindowAttribute(
			hwnd,
			DWMWA_USE_IMMERSIVE_DARK_MODE,
			&dark_mode,
			sizeof(dark_mode)
		));
	}

	LRESULT CALLBACK window_proc(
		HWND hwnd,
		UINT message,
		WPARAM wparam,
		LPARAM lparam
	) noexcept {
		switch (message) {
		case WM_SETTINGCHANGE:
			apply_window_theme(hwnd);
			break;
		case WM_CLOSE:
			PostQuitMessage(0);
			return 0;
		}

		return DefWindowProcW(hwnd, message, wparam, lparam);
	}

	[[nodiscard]] ATOM register_window_class(HINSTANCE instance) {
		WNDCLASSEXW wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = window_proc;
		wc.hInstance = instance;
		wc.lpszClassName = L"EngineWindowClass";

		wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		THROW_LAST_ERROR_IF_NULL(wc.hCursor);

		const auto atom = RegisterClassExW(&wc);
		THROW_LAST_ERROR_IF(atom == 0);

		return atom;
	}
}

Window::Window(int width, int height, const wchar_t* title) {
	const auto instance = GetModuleHandleW(nullptr);
	THROW_LAST_ERROR_IF_NULL(instance);

	static const auto atom = register_window_class(instance);

	constexpr DWORD style = WS_OVERLAPPEDWINDOW;
	constexpr DWORD ex_style = 0;

	RECT rect{ 0, 0, width, height };
	THROW_IF_WIN32_BOOL_FALSE(AdjustWindowRectEx(
		&rect,
		style,
		FALSE,
		ex_style
	));

	hwnd.reset(CreateWindowExW(
		ex_style,
		MAKEINTATOM(atom),
		title,
		style,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		rect.right - rect.left,
		rect.bottom - rect.top,
		nullptr,
		nullptr,
		instance,
		nullptr
	));

	THROW_LAST_ERROR_IF_NULL(hwnd.get());
	apply_window_theme(hwnd.get());
}

void Window::show() const noexcept {
	ShowWindow(hwnd.get(), SW_SHOW);
	SetForegroundWindow(hwnd.get());
}

HWND Window::handle() const noexcept {
	return hwnd.get();
}

bool Window::process_messages() const noexcept {
	MSG msg{};

	while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
		if (msg.message == WM_QUIT) {
			return false;
		}

		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return true;
}
