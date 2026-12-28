#pragma once

#include <chrono>

namespace GameShop
{
// Holds a second purchase back until the server has answered the first, so that a double click
// buys once. An answer that never comes stops holding it after kTimeout.
class PurchaseWait
{
public:
    using Clock = std::chrono::steady_clock;
    static constexpr std::chrono::seconds kTimeout{8};

    void Start(Clock::time_point now)
    {
        m_sent = now;
        m_waiting = true;
    }
    void Finish()
    {
        m_waiting = false;
    }
    [[nodiscard]] bool IsWaiting(Clock::time_point now) const
    {
        return m_waiting && now - m_sent < kTimeout;
    }

private:
    Clock::time_point m_sent{};
    bool m_waiting = false;
};
} // namespace GameShop
