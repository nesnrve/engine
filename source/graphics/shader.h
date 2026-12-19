#pragma once

#include <filesystem>

#include <d3d11.h>
#include <d3dcommon.h>

#include <wil/com.h>

namespace shader {
	[[nodiscard]] wil::com_ptr<ID3DBlob> load(
		const std::filesystem::path& filename
	);

	[[nodiscard]] wil::com_ptr<ID3D11VertexShader> create_vertex(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<ID3DBlob>& bytecode
	);

	[[nodiscard]] wil::com_ptr<ID3D11PixelShader> create_pixel(
		const wil::com_ptr<ID3D11Device>& device,
		const wil::com_ptr<ID3DBlob>& bytecode
	);
}
