#pragma once
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <iostream>
#include "Observer.hpp"

struct OrderItem {
    std::string productId;
    std::string name;
    int    qty;
    double unitPrice;
    double subtotal() const { return qty * unitPrice; }
};

class Order;
class IOrderState;
class PlacedState;
class ConfirmedState;
class ShippedState;
class DeliveredState;
class CancelledState;

// ---- Order ----

class Order {
    friend class OrderBuilder;

    std::string orderId;
    std::string customerId;
    std::string deliveryAddress;
    std::vector<OrderItem>         items;
    double                         totalAmount = 0.0;
    std::shared_ptr<IOrderState>   state;
    std::shared_ptr<OrderNotifier> notifier;

    Order() = default;

public:
    void confirm();
    void ship();
    void deliver();
    void cancel();

    void setState(std::shared_ptr<IOrderState> s) { state = s; }
    std::string getStatus() const;

    std::string getOrderId()    const { return orderId;     }
    std::string getCustomerId() const { return customerId;  }
    double      getTotal()      const { return totalAmount; }
    std::shared_ptr<OrderNotifier> getNotifier() const { return notifier; }

    void printSummary() const {
        std::cout << "\n===== ORDER: " << orderId << " =====\n";
        std::cout << "Customer : " << customerId << "\n";
        std::cout << "Ship To  : " << deliveryAddress << "\n";
        for (auto& it : items)
            std::cout << "  " << it.name << " x" << it.qty
                      << " @ " << it.unitPrice << " = " << it.subtotal() << "\n";
        std::cout << "Total    : INR " << totalAmount << "\n";
        std::cout << "Status   : " << getStatus() << "\n";
        std::cout << "=========================\n\n";
    }
};

// ---- State interface ----

class IOrderState {
public:
    virtual ~IOrderState() = default;
    virtual void confirm(Order&) = 0;
    virtual void ship(Order&)    = 0;
    virtual void deliver(Order&) = 0;
    virtual void cancel(Order&)  = 0;
    virtual std::string name() const = 0;
};

// ---- Concrete states ----

class PlacedState : public IOrderState {
public:
    void confirm(Order& o) override;
    void ship(Order&) override    { std::cout << "[State] Confirm first!\n"; }
    void deliver(Order&) override { std::cout << "[State] Ship first!\n"; }
    void cancel(Order& o) override;
    std::string name() const override { return "PLACED"; }
};

class ConfirmedState : public IOrderState {
public:
    void confirm(Order&) override { std::cout << "[State] Already confirmed!\n"; }
    void ship(Order& o) override;
    void deliver(Order&) override { std::cout << "[State] Ship first!\n"; }
    void cancel(Order& o) override;
    std::string name() const override { return "CONFIRMED"; }
};

class ShippedState : public IOrderState {
public:
    void confirm(Order&) override { std::cout << "[State] Already past that!\n"; }
    void ship(Order&) override    { std::cout << "[State] Already shipped!\n"; }
    void deliver(Order& o) override;
    void cancel(Order&) override  { std::cout << "[State] Can't cancel, already shipped!\n"; }
    std::string name() const override { return "SHIPPED"; }
};

class DeliveredState : public IOrderState {
public:
    void confirm(Order&) override {}
    void ship(Order&) override    {}
    void deliver(Order&) override { std::cout << "[State] Already delivered!\n"; }
    void cancel(Order&) override  { std::cout << "[State] Can't cancel delivered order!\n"; }
    std::string name() const override { return "DELIVERED"; }
};

class CancelledState : public IOrderState {
public:
    void confirm(Order&) override { std::cout << "[State] Order is cancelled!\n"; }
    void ship(Order&) override    { std::cout << "[State] Order is cancelled!\n"; }
    void deliver(Order&) override { std::cout << "[State] Order is cancelled!\n"; }
    void cancel(Order&) override  { std::cout << "[State] Already cancelled!\n"; }
    std::string name() const override { return "CANCELLED"; }
};

// ---- State method bodies (need all classes defined first) ----

inline void PlacedState::confirm(Order& o) {
    o.setState(std::make_shared<ConfirmedState>());
    std::cout << "[State] Order confirmed\n";
    if (o.getNotifier())
        o.getNotifier()->notify({ o.getOrderId(), "CONFIRMED", "Your order is confirmed!", o.getCustomerId() });
}

inline void PlacedState::cancel(Order& o) {
    o.setState(std::make_shared<CancelledState>());
    std::cout << "[State] Order cancelled\n";
    if (o.getNotifier())
        o.getNotifier()->notify({ o.getOrderId(), "CANCELLED", "Your order was cancelled.", o.getCustomerId() });
}

inline void ConfirmedState::ship(Order& o) {
    o.setState(std::make_shared<ShippedState>());
    std::cout << "[State] Order shipped\n";
    if (o.getNotifier())
        o.getNotifier()->notify({ o.getOrderId(), "SHIPPED", "Your order is on the way!", o.getCustomerId() });
}

inline void ConfirmedState::cancel(Order& o) {
    o.setState(std::make_shared<CancelledState>());
    std::cout << "[State] Order cancelled after confirmation\n";
    if (o.getNotifier())
        o.getNotifier()->notify({ o.getOrderId(), "CANCELLED", "Your order was cancelled.", o.getCustomerId() });
}

inline void ShippedState::deliver(Order& o) {
    o.setState(std::make_shared<DeliveredState>());
    std::cout << "[State] Order delivered\n";
    if (o.getNotifier())
        o.getNotifier()->notify({ o.getOrderId(), "DELIVERED", "Package delivered!", o.getCustomerId() });
}

inline void Order::confirm()  { state->confirm(*this); }
inline void Order::ship()     { state->ship(*this);    }
inline void Order::deliver()  { state->deliver(*this); }
inline void Order::cancel()   { state->cancel(*this);  }
inline std::string Order::getStatus() const { return state->name(); }

// ---- Builder ----

class OrderBuilder {
    std::shared_ptr<Order> order;

public:
    OrderBuilder() {
        order = std::shared_ptr<Order>(new Order());
        order->state = std::make_shared<PlacedState>();
    }

    OrderBuilder& id(const std::string& oid)        { order->orderId = oid;           return *this; }
    OrderBuilder& customer(const std::string& cid)   { order->customerId = cid;        return *this; }
    OrderBuilder& shipTo(const std::string& addr)    { order->deliveryAddress = addr;  return *this; }
    OrderBuilder& withNotifier(std::shared_ptr<OrderNotifier> n) { order->notifier = n; return *this; }

    OrderBuilder& addItem(const OrderItem& item) {
        order->items.push_back(item);
        order->totalAmount += item.subtotal();
        return *this;
    }

    std::shared_ptr<Order> build() {
        if (order->orderId.empty())    throw std::runtime_error("orderId is required");
        if (order->customerId.empty()) throw std::runtime_error("customerId is required");
        if (order->items.empty())      throw std::runtime_error("order has no items");
        return order;
    }
};
