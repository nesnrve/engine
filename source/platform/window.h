#pragma once

#include <windows.h>

#include <wil/resource.h>

class Window {
public:
	Window(int width, int height, const wchar_t* title);
	
	Window(const Window&) = delete;
	Window& operator=(const Window&) = delete;

	Window(Window&&) = delete;
	Window& operator=(Window&&) = delete;

	void show() const noexcept;
	[[nodiscard]] HWND handle() const noexcept;
	[[nodiscard]] bool process_messages() const noexcept;

private:
	wil::unique_hwnd hwnd{};
};
