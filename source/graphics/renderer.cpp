#include "renderer.h"

#include <wil/result.h>

#include <array>
#include <tuple>
#include <utility>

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
}

Renderer::Renderer(HWND hwnd) {
	std::tie(device, context) = create_device();

	const auto factory = get_factory(device);

	swap_chain = create_swap_chain(factory, device, hwnd);
	render_target = create_render_target(device, swap_chain);
}

void Renderer::render() {
	constexpr std::array color{ 0.1f, 0.2f, 0.4f, 1.0f };
	context->ClearRenderTargetView(render_target.get(), color.data());
	THROW_IF_FAILED(swap_chain->Present(1, 0));
}
