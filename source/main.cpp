#include <platform/window.h>

#include <exception>
#include <print>

int main() {
	try {
		Window window{ 1280, 720, L"Engine" };

		while (window.process_messages()) {

		}
	}
	catch (const std::exception& e) {
		std::println("Fatal error: {}", e.what());
		return 1;
	}
}
