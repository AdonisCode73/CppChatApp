#pragma once

#include "asio.hpp"

#include <string_view>
#include <memory>
#include <utility>
#include <array>
#include <string>

class Server;

using tcp = asio::ip::tcp;
static constexpr int bufferSize = 1024;

class Session : public std::enable_shared_from_this<Session> {

public:
	explicit Session(tcp::socket&& s, asio::steady_timer&& t, std::weak_ptr<Server> srv, uint16_t id)
		: m_sock(std::move(s)), m_timer(std::move(t)), m_buff(), m_alias("UNKNOWN"), m_owner(srv), m_id(id) {
	}

	asio::steady_timer m_timer;

	void doRead();

	inline const std::string_view getAlias() const { return m_alias; }

	inline const uint16_t getID() const { return m_id; }

	inline tcp::socket& getSocket() { return m_sock; }

private:
	enum class State {
		gettingAlias,
		chatting
	};

	tcp::socket m_sock;

	std::array<char, bufferSize> m_buff;
	std::string m_alias;

	std::weak_ptr<Server> m_owner;

	State m_state = State::gettingAlias;

	uint16_t m_id;

	void onRead(std::size_t messageLength);
};