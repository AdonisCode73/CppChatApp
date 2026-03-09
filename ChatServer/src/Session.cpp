#include "Session.h"
#include "Server.h"

#include <iostream>
#include "Protocol.h"

void Session::doRead() {
	auto self = shared_from_this();
	m_sock.async_read_some(asio::buffer(m_buff),
		[this, self](const asio::error_code& ec, std::size_t buffSize)
		{
			if (ec) {
				protocol::log_error(ec.value(), ec.message());
				return;
			}

			onRead(buffSize);
		});
}

void Session::onRead(std::size_t messageLength) {
	switch (m_state) {

		case State::gettingAlias: {
			bool availableName = false;
			std::string tempAlias(m_buff.data(), messageLength);

			if (auto srv = m_owner.lock()) {
				availableName = srv->onAliasSet(tempAlias);
			}

			if (availableName) {
				m_alias.assign(tempAlias);
				std::cout << "A user set their alias to -> " << m_alias << std::endl;
				m_state = State::chatting;
			}
			else {
				std::cout << "Illegal name given -> " << m_alias << " user will retry" << std::endl;
			}

			doRead();
			break;
		}
								
		case State::chatting: {
			if (auto srv = m_owner.lock()) {
				std::string msg(m_alias + ": " + std::string(m_buff.data(), messageLength));
				srv->broadcastMessage(m_id, msg);
			}

			doRead();
			break;
		}

	};
}