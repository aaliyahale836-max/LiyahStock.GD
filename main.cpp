#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <queue>
#include <fstream>
#include <ctime>
#include <map>
#include <cstdlib>

using namespace std;

struct Product {
    int id;
    string name;
    int cents, qty;
    int cost = 0, expiry = 0, sold = 0;
};

struct Node {
    Product p;
    Node* next;
};

struct Sale {
    int id, qty;
    long long revenue, profit;
    Sale* next;
};

// Validate integer input
int number(string prompt, int lo, int hi) {
    string s;
    int x;
    char c;

    while (true) {
        cout << prompt;

        if (!getline(cin, s))
            exit(0);

        istringstream in(s);

        if (in >> x && !(in >> c) && x >= lo && x <= hi)
            return x;

        cout << "Invalid input.\n";
    }
}

// Read a nonblank product name
string nameInput() {
    string s;

    do {
        cout << "Name: ";

        if (!getline(cin, s))
            exit(0);

    } while (s.find_first_not_of(" \t") == string::npos);

    return s;
}

class Shop {
    Node* head = nullptr;
    Sale* top = nullptr;

    queue<int> requests;

    long long revenue = 0;
    long long profit = 0;

public:

    // Release allocated memory
    ~Shop() {
        while (head) {
            auto p = head;
            head = head->next;
            delete p;
        }

        while (top) {
            auto p = top;
            top = top->next;
            delete p;
        }
    }

    // Linear search by product ID
    Node* find(int id) {
        for (Node* p = head; p; p = p->next) {
            if (p->p.id == id)
                return p;
        }

        return nullptr;
    }

    // Add a product to the linked list
    bool add(Product p) {
        if (find(p.id))
            return false;

        head = new Node{p, head};

        return true;
    }

    // Remove a product from the linked list
    bool remove(int id) {
        for (Sale* s = top; s; s = s->next) {
            if (s->id == id)
                return false;
        }

        Node** p = &head;

        while (*p && (*p)->p.id != id)
            p = &(*p)->next;

        if (!*p)
            return false;

        Node* old = *p;
        *p = old->next;

        delete old;

        return true;
    }

    // Update product information
    bool update(int id, string name, int cents, int qty) {
        Node* p = find(id);

        if (!p)
            return false;

        for (Sale* s = top; s; s = s->next) {
            if (s->id == id && qty != p->p.qty)
                return false;
        }

        p->p.name = name;
        p->p.cents = cents;
        p->p.qty = qty;

        return true;
    }

    // Record a sale using a stack
    bool sell(int id, int qty) {
        Node* p = find(id);

        if (!p || qty <= 0 || qty > p->p.qty)
            return false;

        long long r = 1LL * qty * p->p.cents;

        long long g =
            1LL * qty * (p->p.cents - p->p.cost);

        top = new Sale{id, qty, r, g, top};

        revenue += r;
        profit += g;

        p->p.sold += qty;
        p->p.qty -= qty;

        return true;
    }

    // Undo the most recent sale using LIFO
    bool undo() {
        if (!top)
            return false;

        Node* p = find(top->id);

        p->p.qty += top->qty;
        p->p.sold -= top->qty;

        revenue -= top->revenue;
        profit -= top->profit;

        Sale* old = top;
        top = top->next;

        delete old;

        return true;
    }

    // Add low-stock products to the restocking queue
    bool request(int id) {
        auto p = find(id);

        if (!p || p->p.qty >= 5)
            return false;

        auto q = requests;

        while (!q.empty()) {
            if (q.front() == id)
                return false;

            q.pop();
        }

        requests.push(id);

        return true;
    }

    // Process restocking requests using FIFO
    void restock() {
        while (!requests.empty()) {
            int id = requests.front();

            requests.pop();

            auto p = find(id);

            if (!p)
                continue;

            int amount = max(0, 20 - p->p.qty);

            p->p.qty += amount;

            cout << "Restocked " << p->p.name
                 << ": " << amount << " units.\n";

            return;
        }

        cout << "No pending requests.\n";
    }

    // Display revenue and profit
    void totals() {
        cout << fixed << setprecision(2)
             << "Session revenue EC$"
             << revenue / 100.0
             << " | Profit EC$"
             << profit / 100.0 << '\n';
    }

    // Save inventory to a text file
    void save() {
        ofstream f("inventory.txt");

        for (auto p = head; p; p = p->next) {
            auto a = p->p;

            f << a.id << ' '
              << quoted(a.name) << ' '
              << a.cents << ' '
              << a.qty << ' '
              << a.cost << ' '
              << a.expiry << ' '
              << a.sold << '\n';
        }

        cout << (f ? "Saved.\n" : "Save failed.\n");
    }

    // Load inventory from a text file
    bool load() {
        ifstream f("inventory.txt");

        if (!f)
            return false;

        Product a;

        while (f >> a.id
                 >> quoted(a.name)
                 >> a.cents
                 >> a.qty
                 >> a.cost
                 >> a.expiry
                 >> a.sold) {

            add(a);
        }

        return true;
    }

    // Copy inventory into a vector for reports
    vector<Product> report(int limit = 1000001) {
        vector<Product> a;

        for (Node* p = head; p; p = p->next) {
            if (p->p.qty < limit)
                a.push_back(p->p);
        }

        return a;
    }
};

// Compare products by price or quantity
bool lessProduct(const Product& a,
                 const Product& b,
                 bool price) {

    int x = price ? a.cents : a.qty;
    int y = price ? b.cents : b.qty;

    return x == y ? a.id < b.id : x < y;
}

// Bubble Sort Algorithm
void bubble(vector<Product>& a, bool price) {
    for (size_t end = a.size(); end > 1; --end) {

        bool changed = false;

        for (size_t j = 1; j < end; ++j) {

            if (lessProduct(a[j], a[j - 1], price)) {

                swap(a[j], a[j - 1]);

                changed = true;
            }
        }

        if (!changed)
            break;
    }
}

// Selection Sort Algorithm
void selection(vector<Product>& a, bool price) {

    for (size_t i = 0; i < a.size(); ++i) {

        size_t m = i;

        for (size_t j = i + 1; j < a.size(); ++j) {

            if (lessProduct(a[j], a[m], price))
                m = j;
        }

        if (m != i)
            swap(a[i], a[m]);
    }
}

// Display inventory and markup percentage
void show(const vector<Product>& a) {

    if (a.empty()) {
        cout << "No products.\n";
        return;
    }

    cout << "\nID | Name | EC$ | Quantity | Markup %\n";

    for (auto& p : a) {

        cout << p.id << " | "
             << p.name << " | "
             << fixed << setprecision(2)
             << p.cents / 100.0 << " | "
             << p.qty << " | "
             << (p.cost
                 ? to_string(
                     100.0 * (p.cents - p.cost) / p.cost)
                 : "N/A")
             << '\n';
    }
}

// Main program
int main() {

    Shop shop;

    // Load sample products if no saved file exists
    if (!shop.load()) {

        shop.add({101, "Rice", 850, 12, 500, 0});

        shop.add({102, "Milk", 625, 3, 400, 20261208});

        shop.add({103, "Bread", 450, 5, 250, 20261209});
    }

    while (true) {

        cout << "\n====================================\n";
        cout << "          LIYAHSTOCK GD\n";
        cout << "   Inventory Management System\n";
        cout << "====================================\n";

        cout << "1. Add Product\n";
        cout << "2. View Inventory\n";
        cout << "3. Search Product\n";
        cout << "4. Update Product\n";
        cout << "5. Remove Product\n";
        cout << "6. Record Sale\n";
        cout << "7. Undo Last Sale\n";
        cout << "8. Low Stock Report\n";
        cout << "9. Sort Inventory\n";
        cout << "10. Expiry Date Report\n";
        cout << "11. Queue Restock Request\n";
        cout << "12. Process Restock Request\n";
        cout << "13. Revenue and Profit\n";
        cout << "14. Best Sellers\n";
        cout << "15. Save Inventory\n";
        cout << "0. Save and Exit\n";

        cout << "====================================\n";

        int op = number("Choice: ", 0, 15);

        // Save and exit
        if (!op) {
            shop.save();
            break;
        }

        // Save inventory
        if (op == 15) {
            shop.save();
            continue;
        }

        // Display financial information
        if (op == 13) {
            shop.totals();
            continue;
        }

        // Process restocking queue
        if (op == 12) {
            shop.restock();
            continue;
        }

        // Queue a restocking request
        if (op == 11) {

            cout << (
                shop.request(
                    number("Product ID: ", 1, 1000000))
                ? "Queued.\n"
                : "Rejected.\n"
            );

            continue;
        }

        // Display products approaching expiration
        if (op == 10) {

            int cutoff = number(
                "Expiry cutoff YYYYMMDD: ",
                19000101,
                99991231
            );

            for (auto p : shop.report()) {

                if (p.expiry && p.expiry <= cutoff) {

                    cout << p.name
                         << " expires "
                         << p.expiry << "\n";
                }
            }

            continue;
        }

        // Sort and display best-selling products
        if (op == 14) {

            auto a = shop.report();

            for (size_t i = a.size(); i > 1; --i) {

                for (size_t j = 1; j < i; ++j) {

                    if (a[j].sold > a[j - 1].sold)
                        swap(a[j], a[j - 1]);
                }
            }

            for (auto p : a) {

                cout << p.name << ": "
                     << p.sold << " sold\n";
            }

            continue;
        }

        bool ok = false;

        // View inventory
        if (op == 2) {

            show(shop.report());

            continue;
        }

        // Undo last sale
        if (op == 7) {

            ok = shop.undo();
        }

        // Low stock report and sorting
        else if (op == 8 || op == 9) {

            int limit = op == 8
                ? number("Stock below: ", 0, 1000001)
                : 1000001;

            auto a = shop.report(limit);

            bool price = op == 9 &&
                number("1 Price, 2 Quantity: ", 1, 2) == 1;

            int method = number(
                "1 Bubble, 2 Selection: ", 1, 2
            );

            if (method == 1)
                bubble(a, price);
            else
                selection(a, price);

            show(a);

            continue;
        }

        else {

            int id = number(
                "Product ID: ", 1, 1000000
            );

            // Add or update a product
            if (op == 1 || op == 4) {

                string name = nameInput();

                int cents = number(
                    "Price in cents: ", 1, 100000000
                );

                int qty = number(
                    "Quantity: ", 0, 1000000
                );

                if (op == 1) {

                    int cost = number(
                        "Cost in cents: ", 0, 100000000
                    );

                    int expiry = number(
                        "Expiry YYYYMMDD (0 if none): ",
                        0,
                        99991231
                    );

                    ok = shop.add({
                        id, name, cents, qty, cost, expiry
                    });
                }

                else {

                    ok = shop.update(
                        id, name, cents, qty
                    );
                }
            }

            // Search for a product
            else if (op == 3) {

                auto p = shop.find(id);

                if (p)
                    show({p->p});
                else
                    cout << "Not found.\n";

                continue;
            }

            // Remove a product
            else if (op == 5) {

                ok = shop.remove(id);
            }

            // Record a sale
            else if (op == 6) {

                ok = shop.sell(
                    id,
                    number("Sale quantity: ", 1, 1000000)
                );
            }
        }

        cout << (
            ok
            ? "Success.\n"
            : "Rejected: invalid ID, stock, duplicate "
              "or protected undo history.\n"
        );
    }

    return 0;
}
