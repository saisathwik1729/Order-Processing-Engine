#pragma once
#include <memory>
#include <iostream>
#include "ConfigManager.hpp"
#include "Observer.hpp"
#include "PaymentProcessor.hpp"
#include "Order.hpp"
#include "ValidationChain.hpp"

class OrderService {
    std::shared_ptr<OrderNotifier> notifier;
    std::shared_ptr<IValidator>    validationChain;

public:
    OrderService() {
        notifier = std::make_shared<OrderNotifier>();
        notifier->subscribe(std::make_shared<EmailNotifier>());
        notifier->subscribe(std::make_shared<SMSNotifier>());
        notifier->subscribe(std::make_shared<AnalyticsTracker>());

        validationChain = buildValidationChain();
    }

    std::shared_ptr<Order> placeOrder(
        const std::string& orderId,
        const std::string& customerId,
        const std::string& address,
        const std::vector<OrderItem>& items,
        PaymentMode paymentMode,
        const ValidationRequest& valReq
    ) {
        std::cout << "\n--- Placing order: " << orderId << " ---\n";

        auto result = validationChain->validate(valReq);
        if (!result.passed) {
            std::cerr << "[FAILED] " << result.failedAt << ": " << result.reason << "\n";
            return nullptr;
        }

        OrderBuilder builder;
        builder.id(orderId).customer(customerId).shipTo(address).withNotifier(notifier);
        for (auto& item : items) builder.addItem(item);
        auto order = builder.build();

        notifier->notify({ orderId, "PLACED",
            "Order placed! Total: INR " + std::to_string(order->getTotal()), customerId });

        auto processor = PaymentFactory::create(paymentMode);
        auto currency  = ConfigManager::getInstance()->get("currency");
        auto payResult = processor->process({ orderId, order->getTotal(), currency, customerId });

        if (!payResult.success) {
            std::cerr << "[PAYMENT FAILED] " << payResult.message << "\n";
            order->cancel();
            return nullptr;
        }

        std::cout << "Payment OK | TxnId: " << payResult.transactionId << "\n";
        order->confirm();
        order->printSummary();
        return order;
    }

    void shipOrder(std::shared_ptr<Order> order)    { order->ship();    }
    void deliverOrder(std::shared_ptr<Order> order) { order->deliver(); }
    void cancelOrder(std::shared_ptr<Order> order)  { order->cancel();  }
};
