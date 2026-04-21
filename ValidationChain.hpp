#pragma once
#include <string>
#include <memory>
#include <iostream>

struct ValidationRequest {
    std::string orderId;
    std::string customerId;
    double      orderAmount;
    std::string deliveryAddress;
    int         requestedQty;
    int         availableStock;
    double      customerCreditLimit;
};

struct ValidationResult {
    bool        passed = true;
    std::string failedAt;
    std::string reason;
};

class IValidator {
protected:
    std::shared_ptr<IValidator> next;

public:
    virtual ~IValidator() = default;

    void setNext(std::shared_ptr<IValidator> handler) {
        next = handler;
    }

    virtual ValidationResult validate(const ValidationRequest& req) = 0;
    virtual std::string handlerName() const = 0;

protected:
    ValidationResult passToNext(const ValidationRequest& req) {
        if (next) return next->validate(req);
        return { true, "", "" };
    }
};

class StockValidator : public IValidator {
public:
    ValidationResult validate(const ValidationRequest& req) override {
        std::cout << "[Validator] Stock check...\n";
        if (req.availableStock < req.requestedQty)
            return { false, handlerName(), "Not enough stock" };
        std::cout << "  OK\n";
        return passToNext(req);
    }
    std::string handlerName() const override { return "StockValidator"; }
};

class CreditLimitValidator : public IValidator {
public:
    ValidationResult validate(const ValidationRequest& req) override {
        std::cout << "[Validator] Credit limit check...\n";
        if (req.orderAmount > req.customerCreditLimit)
            return { false, handlerName(), "Exceeds credit limit" };
        std::cout << "  OK\n";
        return passToNext(req);
    }
    std::string handlerName() const override { return "CreditLimitValidator"; }
};

class AddressValidator : public IValidator {
public:
    ValidationResult validate(const ValidationRequest& req) override {
        std::cout << "[Validator] Address check...\n";
        if (req.deliveryAddress.empty() || req.deliveryAddress.length() < 10)
            return { false, handlerName(), "Invalid delivery address" };
        std::cout << "  OK\n";
        return passToNext(req);
    }
    std::string handlerName() const override { return "AddressValidator"; }
};

class MinimumOrderValidator : public IValidator {
    double minAmount = 99.0;
public:
    ValidationResult validate(const ValidationRequest& req) override {
        std::cout << "[Validator] Minimum order check...\n";
        if (req.orderAmount < minAmount)
            return { false, handlerName(), "Below minimum order amount" };
        std::cout << "  OK\n";
        return passToNext(req);
    }
    std::string handlerName() const override { return "MinimumOrderValidator"; }
};

inline std::shared_ptr<IValidator> buildValidationChain() {
    auto stock   = std::make_shared<StockValidator>();
    auto credit  = std::make_shared<CreditLimitValidator>();
    auto address = std::make_shared<AddressValidator>();
    auto minOrd  = std::make_shared<MinimumOrderValidator>();

    stock->setNext(credit);
    credit->setNext(address);
    address->setNext(minOrd);

    return stock;
}
