#pragma once

#include "asio.hpp"

#include <unordered_map>
#include <memory>
#include <string>

class Session;

using tcp = asio::ip::tcp;
static constexpr int maxConnections = 6;

class Server : public std::enable_shared_from_this<Server> {

public:

	explicit Server(tcp::endpoint::protocol_type PROTOCOL, uint16_t PORT) :
		m_endpoint(PROTOCOL, PORT), m_acceptor(m_io, PROTOCOL), m_strand(asio::make_strand(m_io)), m_work(asio::make_work_guard(m_io))
	{
		m_acceptor.bind(m_endpoint);
	}

	void start();

	bool onAliasSet(const std::string& alias);

	void broadcastMessage(const uint16_t senderID, const std::string& msg);

private:


	void run(std::shared_ptr<Session>);

	void connectionHandler();

	void systemMessage(const uint16_t recipientID, const std::string& msg);


	asio::io_context m_io;
	asio::executor_work_guard<asio::io_context::executor_type> m_work;

	asio::strand<asio::io_context::executor_type> m_strand;

	tcp::endpoint m_endpoint;
	tcp::acceptor m_acceptor;

	uint16_t numConns = 0;

	std::unordered_map<uint16_t, std::shared_ptr<Session>> m_connections;
};