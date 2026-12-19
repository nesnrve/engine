#pragma once

#include <cstdint>

#include <d3d11.h>
#include <directxmath.h>

#include <wil/com.h>

struct Vertex {
	DirectX::XMFLOAT2 position{};
	DirectX::XMFLOAT3 color{};
};

struct Mesh {
	wil::com_ptr<ID3D11Buffer> vertex_buffer{};
	wil::com_ptr<ID3D11Buffer> index_buffer{};
	std::uint32_t index_count{};
};
