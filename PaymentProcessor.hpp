#pragma once
#include <string>
#include <memory>
#include <stdexcept>
#include <iostream>

struct PaymentRequest {
    std::string orderId;
    double      amount;
    std::string currency;
    std::string customerId;
};

struct PaymentResponse {
    bool        success;
    std::string transactionId;
    std::string message;
};

class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;
    virtual PaymentResponse process(const PaymentRequest& req) = 0;
    virtual std::string     modeName() const = 0;
};

class CreditCardPayment : public IPaymentStrategy {
public:
    PaymentResponse process(const PaymentRequest& req) override {
        std::cout << "[CreditCard] Charging " << req.currency << " "
                  << req.amount << " for " << req.customerId << "\n";
        return { true, "CC_" + req.orderId, "Credit card charged" };
    }
    std::string modeName() const override { return "CREDIT_CARD"; }
};

class UPIPayment : public IPaymentStrategy {
public:
    PaymentResponse process(const PaymentRequest& req) override {
        std::cout << "[UPI] Collect request of " << req.currency << " "
                  << req.amount << " sent to " << req.customerId << "@upi\n";
        return { true, "UPI_" + req.orderId, "UPI payment done" };
    }
    std::string modeName() const override { return "UPI"; }
};

class NetBankingPayment : public IPaymentStrategy {
public:
    PaymentResponse process(const PaymentRequest& req) override {
        std::cout << "[NetBanking] Bank portal redirect for " << req.customerId
                  << " | " << req.currency << " " << req.amount << "\n";
        return { true, "NB_" + req.orderId, "Net banking authorized" };
    }
    std::string modeName() const override { return "NET_BANKING"; }
};

class WalletPayment : public IPaymentStrategy {
public:
    PaymentResponse process(const PaymentRequest& req) override {
        std::cout << "[Wallet] Debiting wallet of " << req.customerId
                  << " by " << req.currency << " " << req.amount << "\n";
        return { true, "WLT_" + req.orderId, "Wallet payment done" };
    }
    std::string modeName() const override { return "WALLET"; }
};

enum class PaymentMode { CREDIT_CARD, UPI, NET_BANKING, WALLET };

class PaymentFactory {
public:
    static std::unique_ptr<IPaymentStrategy> create(PaymentMode mode) {
        switch (mode) {
            case PaymentMode::CREDIT_CARD:  return std::make_unique<CreditCardPayment>();
            case PaymentMode::UPI:          return std::make_unique<UPIPayment>();
            case PaymentMode::NET_BANKING:  return std::make_unique<NetBankingPayment>();
            case PaymentMode::WALLET:       return std::make_unique<WalletPayment>();
            default:
                throw std::invalid_argument("Unknown payment mode");
        }
    }
};
