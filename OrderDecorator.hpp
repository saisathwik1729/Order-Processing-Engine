#pragma once
#include <string>
#include <memory>
#include <iostream>

class IOrderComponent {
public:
    virtual ~IOrderComponent() = default;
    virtual double      getTotal()   const = 0;
    virtual std::string getDetails() const = 0;
};

class BaseOrder : public IOrderComponent {
    double      total;
    std::string desc;
public:
    BaseOrder(double t, const std::string& d) : total(t), desc(d) {}
    double      getTotal()   const override { return total; }
    std::string getDetails() const override { return desc;  }
};

class OrderDecorator : public IOrderComponent {
protected:
    std::shared_ptr<IOrderComponent> wrapped;
public:
    explicit OrderDecorator(std::shared_ptr<IOrderComponent> c) : wrapped(std::move(c)) {}
};

class GiftWrapDecorator : public OrderDecorator {
    static constexpr double CHARGE = 49.0;
public:
    using OrderDecorator::OrderDecorator;
    double getTotal() const override { return wrapped->getTotal() + CHARGE; }
    std::string getDetails() const override {
        return wrapped->getDetails() + "\n  + Gift Wrap        : INR 49";
    }
};

class ExpressDeliveryDecorator : public OrderDecorator {
    static constexpr double CHARGE = 99.0;
public:
    using OrderDecorator::OrderDecorator;
    double getTotal() const override { return wrapped->getTotal() + CHARGE; }
    std::string getDetails() const override {
        return wrapped->getDetails() + "\n  + Express Delivery : INR 99";
    }
};

class InsuranceDecorator : public OrderDecorator {
    double pct = 0.02;
public:
    using OrderDecorator::OrderDecorator;
    double getTotal() const override {
        return wrapped->getTotal() + wrapped->getTotal() * pct;
    }
    std::string getDetails() const override {
        double premium = wrapped->getTotal() * pct;
        return wrapped->getDetails()
            + "\n  + Insurance (2%)   : INR " + std::to_string(premium);
    }
};
