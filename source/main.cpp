#include "platform/window.h"
#include "graphics/renderer.h"

#include <exception>
#include <cstdio>
#include <print>

int main() {
	try {
		Window window{ 1280, 720, L"Engine" };
		Renderer renderer{ window.handle() };

		window.show();

		while (window.process_messages()) {
			renderer.render();
		}
	}
	catch (const std::exception& e) {
		std::println(stderr, "Fatal error: {}", e.what());
		return 1;
	}
}
