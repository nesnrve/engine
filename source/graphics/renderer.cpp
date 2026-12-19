#include "renderer.h"
#include "shader.h"
#include "mesh.h"

#include <span>
#include <array>
#include <tuple>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <stdexcept>

#include <dxgi.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <windows.h>
#include <d3dcommon.h>
#include <dxgiformat.h>

#include <wil/com.h>
#include <wil/result_macros.h>

namespace {
	[[nodiscard]] auto create_device() {
		wil::com_ptr<ID3D11Device> device;
		wil::com_ptr<ID3D11DeviceContext> context;

		constexpr auto feature_level = D3D_FEATURE_LEVEL_11_0;

		THROW_IF_FAILED(D3D11CreateDevice(
			nullptr,
			D3D_DRIVER_TYPE_HARDWARE,
			nullptr,
			D3D11_DEVICE_FLAGS,
			&feature_level,
			1,
			D3D11_SDK_VERSION,
			device.put(),
			nullptr,
			context.put()
		));

		return std::pair{ std::move(device), std::move(context) };
	}

	[[nodiscard]] wil::com_ptr<IDXGIFactory2> get_factory(
		const wil::com_ptr<ID3D11Device>& device
	) {
		const auto dxgi_device = device.query<IDXGIDevice>();

		wil::com_ptr<IDXGIAdapter> adapter;
		THROW_IF_FAILED(dxgi_device->GetAdapter(adapter.put()));

		wil::com_ptr<IDXGIFactory2> factory;
		THROW_IF_FAILED(adapter->GetParent(IID_PPV_ARGS(factory.put())));

		return factory;
	}

	[[nodiscard]] wil::com_ptr<IDXGISwapChain1> create_swap_chain(
		const wil::com_ptr<IDXGIFactory2>& factory,
		const wil::com_ptr<ID3D11Device>& device,
		HWND hwnd
	) {
		DXGI_SWAP_CHAIN_DESC1 desc{};
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.BufferCount = 2;
		desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

		wil::com_ptr<IDXGISwapChain1> swap_chain;
		THROW_IF_FAILED(factory->CreateSwapChainForHwnd(
			device.get(),
			hwnd,
			&desc,
			nullptr,
			nullptr,
			swap_chain.put()
		));

		THROW_IF_FAILED(factory->MakeWindowAssociation(
			hwnd,
			DXGI_MWA_NO_ALT_ENTER
		));

		return swap_chain;
	}

	[[nodiscard]] wil::com_ptr<ID3D11RenderTargetView> create_render_target(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<IDXGISwapChain1>& swap_chain
	) {
		wil::com_ptr<ID3D11Texture2D> back_buffer;

		THROW_IF_FAILED(swap_chain->GetBuffer(
			0,
			IID_PPV_ARGS(back_buffer.put())
		));

		wil::com_ptr<ID3D11RenderTargetView> render_target;
		THROW_IF_FAILED(device->CreateRenderTargetView(
			back_buffer.get(),
			nullptr,
			render_target.put()
		));

		return render_target;
	}

	[[nodiscard]] wil::com_ptr<ID3D11InputLayout> create_input_layout(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<ID3DBlob>& bytecode
	) {
		D3D11_INPUT_ELEMENT_DESC position{};
		position.SemanticName = "POSITION";
		position.Format = DXGI_FORMAT_R32G32_FLOAT;
		position.AlignedByteOffset = offsetof(Vertex, position);
		position.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		D3D11_INPUT_ELEMENT_DESC color{};
		color.SemanticName = "COLOR";
		color.Format = DXGI_FORMAT_R32G32B32_FLOAT;
		color.AlignedByteOffset = offsetof(Vertex, color);
		color.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

		std::array elements{ position, color };

		wil::com_ptr<ID3D11InputLayout> layout;
		THROW_IF_FAILED(device->CreateInputLayout(
			elements.data(),
			static_cast<UINT>(elements.size()),
			bytecode->GetBufferPointer(),
			bytecode->GetBufferSize(),
			layout.put()
		));

		return layout;
	}

	[[nodiscard]] D3D11_VIEWPORT create_viewport(
		const wil::com_ptr<IDXGISwapChain1>& swap_chain
	) {
		DXGI_SWAP_CHAIN_DESC1 desc{};
		THROW_IF_FAILED(swap_chain->GetDesc1(&desc));

		D3D11_VIEWPORT viewport{};
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		viewport.Width = static_cast<float>(desc.Width);
		viewport.Height = static_cast<float>(desc.Height);
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;

		return viewport;
	}

	[[nodiscard]] wil::com_ptr<ID3D11Buffer> create_buffer(
		const wil::com_ptr<ID3D11Device>& device,
		std::span<const std::byte> bytes,
		D3D11_BIND_FLAG bind_flag
	) {
		if (bytes.empty() || !std::in_range<UINT>(bytes.size())) {
			throw std::invalid_argument("Invalid buffer size");
		}

		D3D11_BUFFER_DESC desc{};
		desc.ByteWidth = static_cast<UINT>(bytes.size());
		desc.Usage = D3D11_USAGE_IMMUTABLE;
		desc.BindFlags = bind_flag;

		D3D11_SUBRESOURCE_DATA data{};
		data.pSysMem = bytes.data();

		wil::com_ptr<ID3D11Buffer> buffer;
		THROW_IF_FAILED(device->CreateBuffer(&desc, &data, buffer.put()));

		return buffer;
	}
}

Renderer::Renderer(HWND hwnd) {
	std::tie(device, context) = create_device();
	const auto factory = get_factory(device);

	swap_chain = create_swap_chain(factory, device, hwnd);
	render_target = create_render_target(device, swap_chain);

	const auto vs_bytecode = shader::load("triangle.vs.cso");
	const auto ps_bytecode = shader::load("triangle.ps.cso");

	vertex_shader = shader::create_vertex(device, vs_bytecode);
	pixel_shader = shader::create_pixel(device, ps_bytecode);

	input_layout = create_input_layout(device, vs_bytecode);

	const auto viewport = create_viewport(swap_chain);
	context->RSSetViewports(1, &viewport);
}

Mesh Renderer::upload(
	std::span<const Vertex> vertices,
	std::span<const std::uint32_t> indices
) const {
	if (indices.size() % 3 != 0) {
		throw std::invalid_argument("Invalid triangle index count");
	}

	for (const auto index : indices) {
		if (index >= vertices.size()) {
			throw std::out_of_range("Vertex index out of bounds");
		}
	}

	wil::com_ptr<ID3D11Buffer> vertex_buffer = create_buffer(
		device,
		std::as_bytes(vertices),
		D3D11_BIND_VERTEX_BUFFER
	);

	wil::com_ptr<ID3D11Buffer> index_buffer = create_buffer(
		device,
		std::as_bytes(indices),
		D3D11_BIND_INDEX_BUFFER
	);

	Mesh mesh{};
	mesh.vertex_buffer = std::move(vertex_buffer);
	mesh.index_buffer = std::move(index_buffer);
	mesh.index_count = static_cast<std::uint32_t>(indices.size());

	return mesh;
}

void Renderer::render(const Mesh& mesh) {
	constexpr std::array color{ 0.1f, 0.2f, 0.4f, 1.0f };

	context->ClearRenderTargetView(render_target.get(), color.data());

	constexpr UINT stride = sizeof(Vertex);
	constexpr UINT offset = 0;

	context->IASetInputLayout(input_layout.get());
	context->IASetVertexBuffers(0, 1, mesh.vertex_buffer.addressof(), &stride, &offset);
	context->IASetIndexBuffer(mesh.index_buffer.get(), DXGI_FORMAT_R32_UINT, 0);
	context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	context->VSSetShader(vertex_shader.get(), nullptr, 0);
	context->PSSetShader(pixel_shader.get(), nullptr, 0);
	context->OMSetRenderTargets(1, render_target.addressof(), nullptr);
	context->DrawIndexed(mesh.index_count, 0, 0);

	THROW_IF_FAILED(swap_chain->Present(1, 0));
}
