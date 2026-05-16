// producer.cpp
#include <boost/asio.hpp>
#include <boost/asio/consign.hpp>
#include <boost/redis/src.hpp>
#include <iostream>
#include <string>
#include <chrono>
#include <memory>

namespace asio = boost::asio;
using boost::redis::config;
using boost::redis::request;

// Coroutine that simulates system events and sends them to Redis
asio::awaitable<void> run_producer(asio::io_context& ctx) 
{
    try {
        config cfg{.addr = {.host = "127.0.0.1", .port = "6379"}};
        auto conn = std::make_shared<boost::redis::connection>(ctx.get_executor());
        
        conn->async_run(cfg, boost::redis::logger{}, asio::consign(asio::detached, conn));
        std::cout << "[Producer Process] Connected to Redis. Starting event loop...\n";

        int event_counter = 0;
        asio::steady_timer timer{ctx.get_executor()};

        while (true) {
            // Simulate waiting 2 seconds for a new system event
            timer.expires_after(std::chrono::seconds(2));
            co_await timer.async_wait(asio::use_awaitable);

            event_counter++;
            
            // Construct a complex JSON signal string
            std::string json_signal = "{\"event_id\": " + std::to_string(event_counter) + 
                                      ", \"status\": \"active\", \"metrics\": {\"load\": 1.45}}";

            // Format Redis PUBLISH command
            request req;
            req.push("PUBLISH", "system_signals", json_signal);

            // Execute completely asynchronously via co_await
            co_await conn->async_exec(req, boost::redis::ignore, asio::use_awaitable);
            std::cout << "[Producer Process] Broadcasted JSON payload #" << event_counter << "\n";
        }
    } catch (std::exception const& e) {
        std::cerr << "[Producer Process Error] " << e.what() << "\n";
    }
}

int main() 
{
    asio::io_context ctx;
    asio::co_spawn(ctx, run_producer(ctx), asio::detached);
    ctx.run();
    return 0;
}
