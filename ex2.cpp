#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <algorithm>
 
struct Product {
    std::string article, name, category;
    double price;
    int stock;
};
 
 
struct Customer {
    std::string fullName, card;
    double balance;
};
 
 
struct Order {
    int id;
    std::string card, article;
    int qty;
};
 
 
std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> row;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, ','))
        row.push_back(cell);
    return row;
}
 
std::map<std::string, Product> loadProducts(const std::string& path) {
    std::map<std::string, Product> products;
    std::ifstream f(path);
    std::string line;
    std::getline(f, line); 
    while (std::getline(f, line)) {
        auto r = splitCSV(line);
        if (r.size() < 5) continue;
        Product p;
        p.category = r[0]; p.article = r[1]; p.name = r[2];
        p.price = std::stod(r[3]); p.stock = std::stoi(r[4]);
        products[p.article] = p;
    }
    return products;
}
 
std::map<std::string, Customer> loadCustomers(const std::string& path) {
    std::map<std::string, Customer> customers;
    std::ifstream f(path);
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line)) {
        auto r = splitCSV(line);
        if (r.size() < 3) continue;
        Customer c;
        c.fullName = r[0]; c.card = r[1]; c.balance = std::stod(r[2]);
        customers[c.card] = c;
    }
    return customers;
}
 
std::vector<Order> loadOrders(const std::string& path) {
    std::vector<Order> orders;
    std::ifstream f(path);
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line)) {
        auto r = splitCSV(line);
        if (r.size() < 4) continue;
        Order o;
        o.id = std::stoi(r[0]); o.card = r[1];
        o.article = r[2]; o.qty = std::stoi(r[3]);
        orders.push_back(o);
    }
    return orders;
}
 
 
std::vector<int> optimizeCart(const std::vector<double>& costs, double budget) {
    int n = costs.size();
    int B = (int)(budget * 100); 
 
    std::vector<int> costsCents(n);
    for (int i = 0; i < n; i++)
        costsCents[i] = (int)(costs[i] * 100);
 
    std::vector<int> dp(B + 1, 0);
    std::vector<std::vector<bool>> keep(n, std::vector<bool>(B + 1, false));
 
    for (int i = 0; i < n; i++)
        for (int j = B; j >= costsCents[i]; j--)
            if (dp[j - costsCents[i]] + costsCents[i] > dp[j]) {
                dp[j] = dp[j - costsCents[i]] + costsCents[i];
                keep[i][j] = true;
            }
 
    std::vector<int> chosen;
    int j = B;
    for (int i = n - 1; i >= 0; i--)
        if (keep[i][j]) { chosen.push_back(i); j -= costsCents[i]; }
    return chosen;
}

 
int main() {
    double S, p;
    std::cout << "Порог скидки S: "; std::cin >> S;
    std::cout << "Скидка p (%): ";   std::cin >> p;
 
    auto products  = loadProducts("products.csv");
    auto customers = loadCustomers("customers.csv");
    auto orders    = loadOrders("orders.csv");

    std::map<std::string, double> revenue;
 
    std::map<std::string, std::string> waitingList;

    std::map<std::string, int> reserved;
 

    std::map<std::string, std::vector<Order*>> byCustomer;
    for (auto& o : orders)
        byCustomer[o.card].push_back(&o);
 
    for (auto& [card, custOrders] : byCustomer) {
        auto& customer = customers[card];
 
        std::vector<Order*> valid;
        for (auto* o : custOrders) {
            auto it = products.find(o->article);
            if (it == products.end() || it->second.stock < o->qty) {
                std::cout << "[Склад] " << customer.fullName
                          << ": товар " << o->article << " недоступен, убран из заказа\n";
            } else {
                valid.push_back(o);
            }
        }
        if (valid.empty()) continue;
 
        std::vector<double> costs;
        double total = 0;
        for (auto* o : valid) {
            double cost = products[o->article].price * o->qty;
            if (cost > S) cost *= (1.0 - p / 100.0);
            costs.push_back(cost);
            total += cost;
        }
 
        std::vector<Order*> finalOrders = valid;
        std::vector<double> finalCosts  = costs;
 
        if (total > customer.balance) {
            auto chosen = optimizeCart(costs, customer.balance);
 
            if (chosen.empty()) {
                std::cout << "[Отказ] " << customer.fullName
                          << ": недостаточно средств даже на один товар\n";
                continue;
            }
 
            std::vector<Order*> optOrders;
            std::vector<double> optCosts;
            for (int idx : chosen) {
                optOrders.push_back(valid[idx]);
                optCosts.push_back(costs[idx]);
            }
 
            std::string msg = "Предложение для " + customer.fullName + ": ";
            for (auto* o : optOrders)
                msg += o->article + "(x" + std::to_string(o->qty) + ") ";
 
            std::cout << "[Ожидание] " << msg << "\n";
            waitingList[card] = msg;

            for (auto* o : optOrders) {
                reserved[o->article] += o->qty;
                products[o->article].stock -= o->qty;
            }
            continue;
        }
 
        for (int i = 0; i < (int)finalOrders.size(); i++) {
            auto* o = finalOrders[i];
            products[o->article].stock -= o->qty;
            customer.balance -= finalCosts[i];
            revenue[products[o->article].category] += finalCosts[i];
            std::cout << "[Продажа] " << customer.fullName
                      << " купил " << o->article
                      << " x" << o->qty
                      << " за " << finalCosts[i] << " руб.\n";
        }
    }
 
    std::cout << "\n=== Выручка по категориям ===\n";
    double best = 0;
    std::string bestCat;
    for (auto& [cat, rev] : revenue) {
        std::cout << cat << ": " << rev << " руб.\n";
        if (rev > best) { best = rev; bestCat = cat; }
    }
    std::cout << "Лучшая категория: " << bestCat << "\n";
 
    std::cout << "\n=== Лист ожидания ===\n";
    for (auto& [card, msg] : waitingList)
        std::cout << msg << "\n";
 
    std::cout << "\n=== Товары в резерве ===\n";
    for (auto& [art, qty] : reserved)
        std::cout << art << ": " << qty << " шт.\n";
 
    std::cout << "\n=== Повторные напоминания ===\n";
    for (auto& [card, msg] : waitingList)
        std::cout << "[Повторное] " << msg << "\n";
 
    return 0;
}