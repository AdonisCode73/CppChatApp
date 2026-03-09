#include <iostream>
#include "asio.hpp"
#include "Protocol.h"
#include <mutex>
#include <atomic>

using tcp = asio::ip::tcp;
static constexpr int PORT = 8080;

static std::array <char, 1024> buff{};
std::string alias;

std::mutex coutmutex;
std::atomic_bool promptShown { false };

void showPrompt() {
	std::lock_guard<std::mutex> lock(coutmutex);
	std::cout << alias << ": " << std::flush;
	promptShown = true;
}

void doRead(tcp::socket& sock);

void onRead(tcp::socket& sock, std::size_t messageLength) {
	{
		std::lock_guard<std::mutex> lock(coutmutex);

		if (promptShown) {
			std::cout << "\r\033[2K";
		}

		std::cout.write(buff.data(), static_cast<std::streamsize>(messageLength));
		std::cout << std::endl;

		std::cout << alias << ": " << std::flush;
		promptShown = true;
	}
	doRead(sock);
}

void doRead(tcp::socket& sock) {
	sock.async_read_some(asio::buffer(buff),
		[&sock](const asio::error_code& ec, std::size_t buffSize)
		{
			if (ec) {
				protocol::log_error(ec.value(), ec.message());
				return;
			}

			onRead(sock, buffSize);
		});
}


int main()
{
	try {
		asio::io_context io;
		auto endpoint = tcp::endpoint::basic_endpoint(asio::ip::address_v4::loopback(), PORT);

		tcp::socket sock(io);
		sock.connect(endpoint);

		asio::steady_timer timer(io, asio::chrono::seconds(2));
		asio::strand<asio::io_context::executor_type> m_strand(asio::make_strand(io));

		timer.async_wait(asio::bind_executor(m_strand, [&sock](const asio::error_code ec)
			{
				if (ec) {
					protocol::log_error(ec.value(), ec.message());
					return;
				}

				doRead(sock);
			}));

		std::string message;

		std::thread ioThread([&io]() {io.run();});

		std::getline(std::cin, message);
		if (alias.empty()) {
			alias.assign(message);
		}
		asio::write(sock, asio::buffer(message));

		while (true) {
			showPrompt();
			std::getline(std::cin, message);
			
			{
				std::lock_guard<std::mutex> lock(coutmutex);
				promptShown = false;
				std::cout << "\r\033[2k";
			}
			asio::write(sock, asio::buffer(message));
		}

		io.stop();
		if (ioThread.joinable()) {
			ioThread.join();
		}
	}
	catch (const std::exception& e) {
		std::cout << "Fatal: " << e.what() << std::endl;
	}
}