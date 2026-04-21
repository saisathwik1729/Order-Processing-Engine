#pragma once
#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <algorithm>

struct OrderEvent {
    std::string orderId;
    std::string eventType;
    std::string message;
    std::string customerId;
};

class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void onOrderEvent(const OrderEvent& event) = 0;
    virtual std::string name() const = 0;
};

class EmailNotifier : public IOrderObserver {
public:
    void onOrderEvent(const OrderEvent& event) override {
        std::cout << "[EMAIL] -> " << event.customerId
                  << " | [" << event.eventType << "] " << event.message << "\n";
    }
    std::string name() const override { return "EmailNotifier"; }
};

class SMSNotifier : public IOrderObserver {
public:
    void onOrderEvent(const OrderEvent& event) override {
        std::cout << "[SMS]   -> " << event.customerId
                  << " | " << event.message << "\n";
    }
    std::string name() const override { return "SMSNotifier"; }
};

class AnalyticsTracker : public IOrderObserver {
public:
    void onOrderEvent(const OrderEvent& event) override {
        std::cout << "[ANALYTICS] " << event.eventType
                  << " logged for order " << event.orderId << "\n";
    }
    std::string name() const override { return "AnalyticsTracker"; }
};

class OrderNotifier {
    std::vector<std::shared_ptr<IOrderObserver>> observers;

public:
    void subscribe(std::shared_ptr<IOrderObserver> obs) {
        observers.push_back(obs);
    }

    void unsubscribe(const std::string& obsName) {
        observers.erase(
            std::remove_if(observers.begin(), observers.end(),
                [&](const auto& o) { return o->name() == obsName; }),
            observers.end()
        );
    }

    void notify(const OrderEvent& event) const {
        for (auto& obs : observers)
            obs->onOrderEvent(event);
    }
};
