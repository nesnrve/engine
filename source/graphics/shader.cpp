#include "shader.h"

#include <filesystem>

#include <d3d11.h>
#include <d3dcommon.h>
#include <d3dcompiler.h>

#include <wil/com.h>
#include <wil/win32_helpers.h>
#include <wil/result_macros.h>

namespace shader {
	[[nodiscard]] wil::com_ptr<ID3DBlob> load(
		const std::filesystem::path& filename
	) {
		const auto executable = wil::GetModuleFileNameW();
		const auto directory = std::filesystem::path{ executable.get() }.parent_path();
		const auto path = directory / filename;

		wil::com_ptr<ID3DBlob> bytecode;
		THROW_IF_FAILED(D3DReadFileToBlob(path.c_str(), bytecode.put()));

		return bytecode;
	}

	[[nodiscard]] wil::com_ptr<ID3D11VertexShader> create_vertex(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<ID3DBlob>& bytecode
	) {
		wil::com_ptr<ID3D11VertexShader> shader;
		THROW_IF_FAILED(device->CreateVertexShader(
			bytecode->GetBufferPointer(),
			bytecode->GetBufferSize(),
			nullptr,
			shader.put()
		));

		return shader;
	}

	[[nodiscard]] wil::com_ptr<ID3D11PixelShader> create_pixel(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<ID3DBlob>& bytecode
	) {
		wil::com_ptr<ID3D11PixelShader> shader;
		THROW_IF_FAILED(device->CreatePixelShader(
			bytecode->GetBufferPointer(),
			bytecode->GetBufferSize(),
			nullptr,
			shader.put()
		));

		return shader;
	}
}