#include <iostream>
#include "ConfigManager.hpp"
#include "Observer.hpp"
#include "PaymentProcessor.hpp"
#include "Order.hpp"
#include "OrderDecorator.hpp"
#include "ValidationChain.hpp"
#include "OrderService.hpp"

void happyPath(OrderService& svc) {
    std::cout << "\n========== Happy Path ==========\n";

    ValidationRequest vReq {
        "ORD-001", "CUST-42", 2499.0,
        "12, MG Road, Bengaluru, Karnataka",
        2, 10, 5000.0
    };

    auto order = svc.placeOrder(
        "ORD-001", "CUST-42",
        "12, MG Road, Bengaluru, Karnataka",
        {
            { "PROD-A", "Wireless Headphones", 1, 1999.0 },
            { "PROD-B", "Phone Case",          2,  250.0 }
        },
        PaymentMode::UPI,
        vReq
    );

    if (order) {
        svc.shipOrder(order);
        svc.deliverOrder(order);

        // invalid transition — should be blocked
        svc.cancelOrder(order);
    }
}

void decoratorDemo() {
    std::cout << "\n========== Decorator Demo ==========\n";

    std::shared_ptr<IOrderComponent> order =
        std::make_shared<BaseOrder>(1500.0, "  Laptop Stand : INR 1500");

    order = std::make_shared<GiftWrapDecorator>(order);
    order = std::make_shared<ExpressDeliveryDecorator>(order);
    order = std::make_shared<InsuranceDecorator>(order);

    std::cout << order->getDetails() << "\n";
    std::cout << "  GRAND TOTAL : INR " << order->getTotal() << "\n";
}

void validationFailure(OrderService& svc) {
    std::cout << "\n========== Validation Failure ==========\n";

    ValidationRequest vReq {
        "ORD-002", "CUST-99", 999.0,
        "45, Park Street, Kolkata",
        50, 3, 10000.0   // stock 3 < requested 50
    };

    auto order = svc.placeOrder(
        "ORD-002", "CUST-99",
        "45, Park Street, Kolkata",
        { { "PROD-C", "USB Hub", 50, 19.98 } },
        PaymentMode::WALLET,
        vReq
    );

    if (!order) std::cout << "Order rejected as expected\n";
}

void paymentStrategyDemo() {
    std::cout << "\n========== Payment Strategy Demo ==========\n";

    PaymentRequest req { "ORD-003", 3499.0, "INR", "CUST-77" };

    for (auto mode : { PaymentMode::CREDIT_CARD, PaymentMode::UPI,
                       PaymentMode::NET_BANKING,  PaymentMode::WALLET }) {
        auto p = PaymentFactory::create(mode);
        auto r = p->process(req);
        std::cout << "  [" << p->modeName() << "] TxnId: " << r.transactionId << "\n";
    }
}

void singletonDemo() {
    std::cout << "\n========== Singleton Demo ==========\n";

    auto* c1 = ConfigManager::getInstance();
    auto* c2 = ConfigManager::getInstance();

    std::cout << "Same instance? " << (c1 == c2 ? "Yes" : "No") << "\n";
    c1->set("new_feature", "enabled");
    std::cout << "Read from c2: new_feature = " << c2->get("new_feature") << "\n";
    c1->printAll();
}

int main() {
    std::cout << "=== Order Processing Engine ===\n";

    OrderService svc;

    happyPath(svc);
    decoratorDemo();
    validationFailure(svc);
    paymentStrategyDemo();
    singletonDemo();

    return 0;
}
