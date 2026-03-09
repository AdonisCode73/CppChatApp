#include "Server.h"
#include <iostream>
#include "Protocol.h"
#include "Session.h"

void Server::start() {
	if (!m_acceptor.is_open()) {
		m_acceptor.open(tcp::v4());
	}

	std::clog << "!Launching Server!" << std::endl;

	m_acceptor.listen(asio::socket_base::max_listen_connections);

	std::thread ioThread([this] { m_io.run(); });

	connectionHandler();

	if (ioThread.joinable()) {
		ioThread.join();
	}
}

void Server::connectionHandler() {
	while (true) {
		if (m_connections.size() < maxConnections) {
			tcp::socket sock(m_io);

			asio::error_code ec;
			m_acceptor.accept(sock, ec);

			if (ec) {
				protocol::log_error(ec.value(), ec.message());
				return;
			}

			asio::steady_timer timer(m_io, asio::chrono::seconds(2));
			auto session = std::make_shared<Session>(std::move(sock), std::move(timer), shared_from_this(), numConns);

			auto self = shared_from_this();
			session->m_timer.async_wait(asio::bind_executor(m_strand, [this, self, session](const asio::error_code ec)
				{
					if (ec) {
						protocol::log_error(ec.value(), ec.message());
						return;
					}

					m_connections.emplace(numConns, session);
					numConns++;

					run(session);
				}));
		}
		else {
			Sleep(1500);
		}
	}
}

void Server::run(std::shared_ptr<Session> session) {
	systemMessage(session->getID(), "Enter your alias: ");
	session->doRead();
}

bool Server::onAliasSet(const std::string& alias) {
	for (const auto &session : m_connections) {
		if (session.second->getAlias() == alias) {
			return false;
		}
	}

	return true;
}

void Server::broadcastMessage(const uint16_t senderID, const std::string& msg) {
	for (const auto& [id, session] : m_connections) {
		if (id != senderID) {
			asio::write(session->getSocket(), asio::buffer(msg));
		}
	}
}

void Server::systemMessage(const uint16_t recipientID, const std::string& msg) {
	if (m_connections.find(recipientID) != m_connections.end()) {
		asio::write(m_connections[recipientID]->getSocket(), asio::buffer(msg));
	}
}