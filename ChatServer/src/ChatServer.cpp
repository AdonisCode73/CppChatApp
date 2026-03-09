#include <iostream>
#include "asio.hpp"
#include "Server.h"

using tcp = asio::ip::tcp;
static constexpr int PORT = 8080;

int main()
{
	try {

		auto server = std::make_shared<Server>(tcp::v4(), PORT);

		server->start();
	}
	catch (const std::exception& e) {
		std::cout << "Fatal: " << e.what() << std::endl;
	}
}

