#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <filesystem>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

using namespace std;
namespace fs = std::filesystem;

struct Transaction {
    int id{};
    string user, type, category, description, date;
    double amount{};
};

vector<Transaction> transactions;
string currentUser = "Default User";
double monthlyBudget = 0;
int nextID = 1;

const string DATA_FOLDER = "data";
const string TRANSACTION_FILE = "data/transactions.txt";
const string BUDGET_FILE = "data/budget.txt";
const string USER_FILE = "data/users.txt";

string jsonEscape(const string& s) {
    string out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    const char* hex = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[(c >> 4) & 0xF];
                    out += hex[c & 0xF];
                } else out += static_cast<char>(c);
        }
    }
    return out;
}

string urlDecode(const string& value) {
    string result;
    auto hexDigit = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };

    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '+') result += ' ';
        else if (value[i] == '%' && i + 2 < value.size()) {
            int hi = hexDigit(value[i + 1]), lo = hexDigit(value[i + 2]);
            if (hi >= 0 && lo >= 0) {
                result += static_cast<char>(hi * 16 + lo);
                i += 2;
            } else result += value[i];
        } else result += value[i];
    }
    return result;
}

string getValue(const string& body, const string& key) {
    size_t start = 0;
    while (start <= body.size()) {
        size_t end = body.find('&', start);
        string item = body.substr(start, end == string::npos ? string::npos : end - start);
        size_t equal = item.find('=');
        if (equal != string::npos && urlDecode(item.substr(0, equal)) == key)
            return urlDecode(item.substr(equal + 1));
        if (end == string::npos) break;
        start = end + 1;
    }
    return "";
}

void saveData() {
    fs::create_directories(DATA_FOLDER);
    ofstream file(TRANSACTION_FILE);
    for (const auto& t : transactions) {
        file << t.id << "|" << t.user << "|" << t.type << "|"
             << t.category << "|" << t.description << "|"
             << setprecision(15) << t.amount << "|" << t.date << "\n";
    }
    ofstream(DATA_FOLDER + "/budget.txt") << setprecision(15) << monthlyBudget;
    ofstream(DATA_FOLDER + "/users.txt") << currentUser;
}

void loadData() {
    fs::create_directories(DATA_FOLDER);
    ifstream file(TRANSACTION_FILE);
    string line;
    while (getline(file, line)) {
        stringstream ss(line);
        Transaction t;
        string id, amount;
        getline(ss, id, '|');
        getline(ss, t.user, '|');
        getline(ss, t.type, '|');
        getline(ss, t.category, '|');
        getline(ss, t.description, '|');
        getline(ss, amount, '|');
        getline(ss, t.date);
        try {
            t.id = stoi(id);
            t.amount = stod(amount);
            transactions.push_back(t);
            nextID = max(nextID, t.id + 1);
        } catch (...) {}
    }
    ifstream budgetFile(BUDGET_FILE);
    if (budgetFile) budgetFile >> monthlyBudget;
    ifstream userFile(USER_FILE);
    if (userFile) getline(userFile, currentUser);
}

void createUser(const string& name) {
    if (!name.empty()) currentUser = name;
    saveData();
}

void selectUser(const string& name) {
    if (!name.empty()) currentUser = name;
    saveData();
}

void addIncome(const string& category, const string& description, double amount, const string& date) {
    transactions.push_back({nextID++, currentUser, "Income", category, description, date, amount});
    saveData();
}

void addExpense(const string& category, const string& description, double amount, const string& date) {
    transactions.push_back({nextID++, currentUser, "Expense", category, description, date, amount});
    saveData();
}

void setBudget(double amount) {
    monthlyBudget = amount;
    saveData();
}

double calculateBalance() {
    double balance = 0;
    for (const auto& t : transactions) {
        if (t.user != currentUser) continue;
        balance += (t.type == "Income" ? t.amount : -t.amount);
    }
    return balance;
}

void generateReport() {
    double income = 0, expenses = 0;
    for (const auto& t : transactions) {
        if (t.user != currentUser) continue;
        if (t.type == "Income") income += t.amount;
        else expenses += t.amount;
    }
    cout << "\n===== EXPENSE REPORT =====\n"
         << "User: " << currentUser << "\n"
         << "Total Income: " << income << "\n"
         << "Total Expenses: " << expenses << "\n"
         << "Balance: " << calculateBalance() << "\n"
         << "Monthly Budget: " << monthlyBudget << "\n";
}

string transactionJSON(const Transaction& t) {
    return "{\"id\":" + to_string(t.id) +
        ",\"type\":\"" + jsonEscape(t.type) +
        "\",\"category\":\"" + jsonEscape(t.category) +
        "\",\"description\":\"" + jsonEscape(t.description) +
        "\",\"amount\":" + to_string(t.amount) +
        ",\"date\":\"" + jsonEscape(t.date) + "\"}";
}

string getTransactionsJSON(const string& keyword = "") {
    string result = "[";
    for (const auto& t : transactions) {
        if (t.user != currentUser) continue;
        if (!keyword.empty() &&
            t.description.find(keyword) == string::npos &&
            t.category.find(keyword) == string::npos) continue;
        if (result != "[") result += ",";
        result += transactionJSON(t);
    }
    return result + "]";
}

void deleteTransaction(int id) {
    transactions.erase(remove_if(transactions.begin(), transactions.end(),
        [id](const Transaction& t) { return t.id == id && t.user == currentUser; }),
        transactions.end());
    saveData();
}

string readFile(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file) return "";
    stringstream content;
    content << file.rdbuf();
    return content.str();
}

string handleRequest(const string& method, const string& path, const string& body) {
    if (method == "OPTIONS") return "";

    if (method == "GET" && path == "/api/transactions")
        return getTransactionsJSON();

    if (method == "GET" && path.rfind("/api/search", 0) == 0) {
        size_t q = path.find("q=");
        string keyword = q == string::npos ? "" : urlDecode(path.substr(q + 2));
        return getTransactionsJSON(keyword);
    }

    if (method == "GET" && path == "/api/summary") {
        double income = 0, expenses = 0;
        for (const auto& t : transactions) {
            if (t.user != currentUser) continue;
            if (t.type == "Income") income += t.amount;
            else expenses += t.amount;
        }
        return "{\"income\":" + to_string(income) +
            ",\"expenses\":" + to_string(expenses) +
            ",\"totalIncome\":" + to_string(income) +
            ",\"totalExpenses\":" + to_string(expenses) +
            ",\"balance\":" + to_string(calculateBalance()) +
            ",\"budget\":" + to_string(monthlyBudget) + "}";
    }

    if (method == "POST" && path == "/api/transaction") {
        string type = getValue(body, "type");
        string category = getValue(body, "category");
        string description = getValue(body, "description");
        string date = getValue(body, "date");
        double amount = 0;
        try { amount = stod(getValue(body, "amount")); } catch (...) {}
        if (amount <= 0 || (type != "Income" && type != "Expense"))
            return "{\"success\":false,\"error\":\"Invalid transaction\"}";
        if (type == "Income") addIncome(category, description, amount, date);
        else addExpense(category, description, amount, date);
        return "{\"success\":true}";
    }

    if (method == "POST" && path == "/api/budget") {
        try {
            string value = getValue(body, "budget");
            if (value.empty()) value = getValue(body, "amount");
            double amount = stod(value);
            if (amount < 0) return "{\"success\":false}";
            setBudget(amount);
            return "{\"success\":true}";
        } catch (...) { return "{\"success\":false}"; }
    }

    if (method == "POST" && path == "/api/user") {
        string name = getValue(body, "username");
        if (name.empty()) name = getValue(body, "name");
        if (name.empty()) return "{\"success\":false}";
        createUser(name);
        return "{\"success\":true}";
    }

    if (method == "DELETE" && path.rfind("/api/transaction/", 0) == 0) {
        try {
            int id = stoi(path.substr(path.find_last_of('/') + 1));
            deleteTransaction(id);
            return "{\"success\":true}";
        } catch (...) { return "{\"success\":false}"; }
    }

    if (method == "GET" && path == "/") return readFile("index.html");
    if (method == "GET" && path == "/style.css") return readFile("style.css");
    if (method == "GET" && path == "/script.js") return readFile("script.js");
    return "Not Found";
}

string makeResponse(const string& method, const string& path, const string& body) {
    string content = handleRequest(method, path, body);
    string type = "application/json; charset=UTF-8";
    if (path == "/") type = "text/html; charset=UTF-8";
    else if (path == "/style.css") type = "text/css; charset=UTF-8";
    else if (path == "/script.js") type = "application/javascript; charset=UTF-8";

    string status = content == "Not Found" ? "404 Not Found" : "200 OK";
    return "HTTP/1.1 " + status + "\r\n"
        "Content-Type: " + type + "\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Access-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\n"
        "Access-Control-Allow-Headers: Content-Type\r\n"
        "Connection: close\r\n"
        "Content-Length: " + to_string(content.size()) + "\r\n\r\n" + content;
}

int main() {
    loadData();

    int server = socket(AF_INET, SOCK_STREAM, 0);
    if (server < 0) {
        cerr << "Could not create server socket.\n";
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;

    const char* portEnv = getenv("PORT");
    int port = portEnv ? atoi(portEnv) : 8080;
    if (port <= 0 || port > 65535) port = 8080;
    address.sin_port = htons(port);

    if (bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        cerr << "Could not bind to port " << port << ".\n";
        close(server);
        return 1;
    }
    if (listen(server, 20) < 0) {
        cerr << "Could not listen for connections.\n";
        close(server);
        return 1;
    }

    cout << "Expense Tracker running on port " << port << "\n";

    while (true) {
        int client = accept(server, nullptr, nullptr);
        if (client < 0) continue;

        string request;
        char buffer[8192];
        size_t headerEnd = string::npos;
        size_t contentLength = 0;

        while ((headerEnd = request.find("\r\n\r\n")) == string::npos) {
            ssize_t n = recv(client, buffer, sizeof(buffer), 0);
            if (n <= 0) break;
            request.append(buffer, static_cast<size_t>(n));
        }

        if (headerEnd != string::npos) {
            string headers = request.substr(0, headerEnd);
            string firstLine = headers.substr(0, headers.find("\r\n"));
            istringstream line(firstLine);
            string method, path, version;
            line >> method >> path >> version;

            string lowerHeaders = headers;
            transform(lowerHeaders.begin(), lowerHeaders.end(), lowerHeaders.begin(),
                [](unsigned char c) { return static_cast<char>(tolower(c)); });
            size_t cl = lowerHeaders.find("content-length:");
            if (cl != string::npos) {
                cl += 15;
                while (cl < lowerHeaders.size() && lowerHeaders[cl] == ' ') ++cl;
                size_t end = lowerHeaders.find("\r\n", cl);
                try { contentLength = stoul(lowerHeaders.substr(cl, end - cl)); } catch (...) {}
            }

            size_t bodyStart = headerEnd + 4;
            while (request.size() - bodyStart < contentLength) {
                ssize_t n = recv(client, buffer, sizeof(buffer), 0);
                if (n <= 0) break;
                request.append(buffer, static_cast<size_t>(n));
            }
            string body = request.size() >= bodyStart
                ? request.substr(bodyStart, contentLength) : "";
            size_t query = path.find('?');
            string route = path.substr(0, query);

            string response = makeResponse(method, route, body);
            if (method == "GET" && route == "/api/search")
                response = makeResponse(method, path, body);

            size_t sent = 0;
            while (sent < response.size()) {
                ssize_t n = send(client, response.data() + sent, response.size() - sent, 0);
                if (n <= 0) break;
                sent += static_cast<size_t>(n);
            }
        }
        close(client);
    }

    close(server);
    return 0;
}
