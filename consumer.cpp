// consumer.cpp
#include <boost/asio.hpp>
#include <boost/asio/consign.hpp>
#include <boost/redis/src.hpp>
#include <iostream>
#include <memory>
#include <string>

namespace asio = boost::asio;
using boost::redis::config;
using boost::redis::request;
using boost::redis::consume_one;
using boost::redis::error;
using boost::redis::generic_response;
using boost::system::error_code;

// Coroutine that subscribes to Redis and waits for payloads
asio::awaitable<void> run_consumer(asio::io_context& ctx) 
{
    try {
        config cfg{.addr = {.host = "127.0.0.1", .port = "6379"}};
        auto conn = std::make_shared<boost::redis::connection>(ctx.get_executor());
        
        // Connect to Redis instance
        conn->async_run(cfg, boost::redis::logger{}, asio::consign(asio::detached, conn));

        // Tell Redis we want to subscribe to "system_signals"
        request req;
        req.push("SUBSCRIBE", "system_signals");
        co_await conn->async_exec(req, boost::redis::ignore, asio::use_awaitable);

        std::cout << "[Consumer/Varlink Process] Ready. Waiting for Redis signals...\n";

        // Register the response object once, then keep receiving pushes.
        generic_response resp;
        conn->set_receive_response(resp);

        while (conn->will_reconnect()) {
            for (error_code ec;;) {
                conn->receive(ec);
                if (ec == error::sync_receive_push_failed) {
                    ec = {};
                    co_await conn->async_receive(asio::redirect_error(asio::use_awaitable, ec));
                }

                if (ec) {
                    break;
                }

                // SUBSCRIBE push format: ["message", channel, payload]
                if (resp.has_value() && resp.value().size() >= 4) {
                    const std::string& received_json = resp.value().at(3).value;
                    std::cout << "[Consumer/Varlink Process] Received: " << received_json << "\n";

                    // -------------------------------------------------------------
                    // Your ... dispatch logic hooks directly here
                    // -------------------------------------------------------------
                }

                consume_one(resp);
            }
        }
    } catch (std::exception const& e) {
        std::cerr << "[Consumer Process Error] " << e.what() << "\n";
    }
}

int main() 
{
    asio::io_context ctx;
    asio::co_spawn(ctx, run_consumer(ctx), asio::detached);
    ctx.run();
    return 0;
}
