#pragma once

#include "mesh.h"

#include <span>
#include <cstdint>

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>

#include <wil/com.h>

class Renderer {
public:
	explicit Renderer(HWND hwnd);

	Renderer(const Renderer&) = delete;
	Renderer& operator=(const Renderer&) = delete;

	Renderer(Renderer&&) = delete;
	Renderer& operator=(Renderer&&) = delete;
	
	void render(const Mesh& mesh);
	[[nodiscard]] Mesh upload(
		std::span<const Vertex> vertices,
		std::span<const std::uint32_t> indices
	) const;

private:
	wil::com_ptr<ID3D11Device> device{};
	wil::com_ptr<ID3D11DeviceContext> context{};
	wil::com_ptr<IDXGISwapChain1> swap_chain{};
	wil::com_ptr<ID3D11RenderTargetView> render_target{};
	wil::com_ptr<ID3D11VertexShader> vertex_shader{};
	wil::com_ptr<ID3D11PixelShader> pixel_shader{};
	wil::com_ptr<ID3D11InputLayout> input_layout{};
};
