#include "platform/window.h"
#include "graphics/renderer.h"
#include "graphics/mesh.h"

#include <exception>
#include <cstdint>
#include <cstdio>
#include <print>
#include <array>

constexpr std::array vertices{
	Vertex{ { -0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f } },
	Vertex{ { -0.5f,  0.5f }, { 1.0f, 0.0f, 0.0f } },
	Vertex{ {  0.5f,  0.5f }, { 0.0f, 1.0f, 0.0f } },
	Vertex{ {  0.5f, -0.5f }, { 0.0f, 0.0f, 1.0f } },
};

constexpr std::array<std::uint32_t, 6> indices{
	0, 1, 2,
	0, 2, 3,
};

int main() {
	try {
		Window window{ 1280, 720, L"Engine" };
		Renderer renderer{ window.handle() };

		const auto rectangle = renderer.upload(vertices, indices);

		window.show();

		while (window.process_messages()) {
			renderer.render(rectangle);
		}
	}
	catch (const std::exception& e) {
		std::println(stderr, "Fatal error: {}", e.what());
		return 1;
	}
}
