#pragma once

#include <windows.h>
#include <d3d11_4.h>
#include <dxgi1_6.h>

#include <wil/com.h>

class Renderer {
public:
	explicit Renderer(HWND hwnd);

	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;

	void render();

private:
	wil::com_ptr<ID3D11Device> device{};
	wil::com_ptr<ID3D11DeviceContext> context{};
	wil::com_ptr<IDXGISwapChain1> swap_chain{};
	wil::com_ptr<ID3D11RenderTargetView> render_target{};
};
