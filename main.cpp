#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <stack>
#include <map>
#include <set>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <cstdio>
#include <sys/stat.h>

using namespace std;

const int MAX_USER_ID_LEN = 30;
const int MAX_PASSWORD_LEN = 30;
const int MAX_USERNAME_LEN = 30;
const int MAX_ISBN_LEN = 20;
const int MAX_BOOKNAME_LEN = 60;
const int MAX_AUTHOR_LEN = 60;
const int MAX_KEYWORD_LEN = 60;
const int MAX_PRICE_LEN = 13;
const int MAX_QUANTITY_LEN = 10;
const int MAX_COUNT_LEN = 10;

struct Account {
    char userid[MAX_USER_ID_LEN + 1];
    char password[MAX_PASSWORD_LEN + 1];
    char username[MAX_USERNAME_LEN + 1];
    int privilege;

    Account() : privilege(0) {
        memset(userid, 0, sizeof(userid));
        memset(password, 0, sizeof(password));
        memset(username, 0, sizeof(username));
    }

    void set(const string& uid, const string& pwd, const string& uname, int priv) {
        strncpy(userid, uid.c_str(), MAX_USER_ID_LEN);
        strncpy(password, pwd.c_str(), MAX_PASSWORD_LEN);
        strncpy(username, uname.c_str(), MAX_USERNAME_LEN);
        privilege = priv;
    }
};

struct Book {
    char isbn[MAX_ISBN_LEN + 1];
    char name[MAX_BOOKNAME_LEN + 1];
    char author[MAX_AUTHOR_LEN + 1];
    char keyword[MAX_KEYWORD_LEN + 1];
    double price;
    int quantity;

    Book() : price(0.0), quantity(0) {
        memset(isbn, 0, sizeof(isbn));
        memset(name, 0, sizeof(name));
        memset(author, 0, sizeof(author));
        memset(keyword, 0, sizeof(keyword));
    }

    void setISBN(const string& s) {
        strncpy(isbn, s.c_str(), MAX_ISBN_LEN);
    }

    void setName(const string& s) {
        strncpy(name, s.c_str(), MAX_BOOKNAME_LEN);
    }

    void setAuthor(const string& s) {
        strncpy(author, s.c_str(), MAX_AUTHOR_LEN);
    }

    void setKeyword(const string& s) {
        strncpy(keyword, s.c_str(), MAX_KEYWORD_LEN);
    }
};

struct FinanceRecord {
    double income;
    double expense;

    FinanceRecord() : income(0.0), expense(0.0) {}
};

class AccountManager {
private:
    fstream accountFile;
    string accountFilename = "accounts.dat";
    map<string, long> accountIndex; // userid -> file position
    stack<string> loginStack;
    stack<string> selectedBooks; // per login stack

    void loadIndex() {
        accountFile.open(accountFilename, ios::in | ios::binary);
        if (accountFile.is_open()) {
            Account acc;
            long pos = 0;
            while (accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account))) {
                if (acc.privilege > 0) {
                    accountIndex[acc.userid] = pos;
                }
                pos += sizeof(Account);
            }
            accountFile.close();
        }
    }

    void saveIndex() {
        // Index is rebuilt on load, no need to save separately
    }

public:
    AccountManager() {
        loadIndex();
        // Check if root exists, if not create it
        if (accountIndex.find("root") == accountIndex.end()) {
            createRoot();
        }
    }

    ~AccountManager() {
        if (accountFile.is_open()) accountFile.close();
    }

    void createRoot() {
        accountFile.open(accountFilename, ios::out | ios::binary | ios::app);
        Account acc;
        acc.set("root", "sjtu", "root", 7);
        accountFile.write(reinterpret_cast<const char*>(&acc), sizeof(Account));
        accountFile.close();
        accountIndex["root"] = 0;
    }

    bool accountExists(const string& userid) {
        return accountIndex.find(userid) != accountIndex.end();
    }

    bool verifyPassword(const string& userid, const string& password) {
        if (!accountExists(userid)) return false;
        long pos = accountIndex[userid];
        accountFile.open(accountFilename, ios::in | ios::binary);
        accountFile.seekg(pos);
        Account acc;
        accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account));
        accountFile.close();
        return acc.password == password;
    }

    int getPrivilege(const string& userid) {
        if (!accountExists(userid)) return 0;
        long pos = accountIndex[userid];
        accountFile.open(accountFilename, ios::in | ios::binary);
        accountFile.seekg(pos);
        Account acc;
        accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account));
        accountFile.close();
        return acc.privilege;
    }

    bool createAccount(const string& userid, const string& password,
                      const string& username, int privilege) {
        if (accountExists(userid)) return false;
        accountFile.open(accountFilename, ios::out | ios::binary | ios::app);
        Account acc;
        acc.set(userid, password, username, privilege);
        long pos = accountFile.tellp();
        accountFile.write(reinterpret_cast<const char*>(&acc), sizeof(Account));
        accountFile.close();
        accountIndex[userid] = pos;
        return true;
    }

    bool deleteAccount(const string& userid) {
        if (!accountExists(userid)) return false;
        // Check if account is logged in
        stack<string> temp = loginStack;
        while (!temp.empty()) {
            if (temp.top() == userid) return false;
            temp.pop();
        }
        // Mark as deleted by setting privilege to -1
        long pos = accountIndex[userid];
        accountFile.open(accountFilename, ios::in | ios::out | ios::binary);
        accountFile.seekg(pos);
        Account acc;
        accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account));
        acc.privilege = -1;
        accountFile.seekp(pos);
        accountFile.write(reinterpret_cast<const char*>(&acc), sizeof(Account));
        accountFile.close();
        accountIndex.erase(userid);
        return true;
    }

    bool changePassword(const string& userid, const string& oldPassword,
                       const string& newPassword) {
        if (!accountExists(userid)) return false;
        long pos = accountIndex[userid];
        accountFile.open(accountFilename, ios::in | ios::out | ios::binary);
        accountFile.seekg(pos);
        Account acc;
        accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account));
        if (acc.password != oldPassword) {
            accountFile.close();
            return false;
        }
        strncpy(acc.password, newPassword.c_str(), MAX_PASSWORD_LEN);
        accountFile.seekp(pos);
        accountFile.write(reinterpret_cast<const char*>(&acc), sizeof(Account));
        accountFile.close();
        return true;
    }

    bool changePasswordRoot(const string& userid, const string& newPassword) {
        if (!accountExists(userid)) return false;
        long pos = accountIndex[userid];
        accountFile.open(accountFilename, ios::in | ios::out | ios::binary);
        accountFile.seekg(pos);
        Account acc;
        accountFile.read(reinterpret_cast<char*>(&acc), sizeof(Account));
        strncpy(acc.password, newPassword.c_str(), MAX_PASSWORD_LEN);
        accountFile.seekp(pos);
        accountFile.write(reinterpret_cast<const char*>(&acc), sizeof(Account));
        accountFile.close();
        return true;
    }

    bool login(const string& userid, const string& password, int currentPrivilege) {
        if (!accountExists(userid)) return false;
        int targetPrivilege = getPrivilege(userid);
        // If current privilege is higher, password can be omitted
        if (currentPrivilege <= targetPrivilege) {
            if (!verifyPassword(userid, password)) return false;
        }
        loginStack.push(userid);
        selectedBooks.push(""); // No book selected for this login
        return true;
    }

    bool logout() {
        if (loginStack.empty()) return false;
        loginStack.pop();
        selectedBooks.pop();
        return true;
    }

    string getCurrentUser() {
        if (loginStack.empty()) return "";
        return loginStack.top();
    }

    int getCurrentPrivilege() {
        if (loginStack.empty()) return 0;
        return getPrivilege(getCurrentUser());
    }

    string getSelectedBook() {
        if (selectedBooks.empty()) return "";
        return selectedBooks.top();
    }

    void setSelectedBook(const string& isbn) {
        if (!selectedBooks.empty()) {
            selectedBooks.top() = isbn;
        }
    }

    void clearSelection() {
        while (!selectedBooks.empty()) selectedBooks.pop();
    }

    bool isLoggedIn(const string& userid) {
        stack<string> temp = loginStack;
        while (!temp.empty()) {
            if (temp.top() == userid) return true;
            temp.pop();
        }
        return false;
    }
};

class BookManager {
private:
    fstream bookFile;
    string bookFilename = "books.dat";
    map<string, long> bookIndex; // isbn -> file position

    void loadIndex() {
        bookFile.open(bookFilename, ios::in | ios::binary);
        if (bookFile.is_open()) {
            Book book;
            long pos = 0;
            while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
                if (book.isbn[0] != '\0') {
                    bookIndex[book.isbn] = pos;
                }
                pos += sizeof(Book);
            }
            bookFile.close();
        }
    }

public:
    BookManager() {
        loadIndex();
    }

    ~BookManager() {
        if (bookFile.is_open()) bookFile.close();
    }

    bool bookExists(const string& isbn) {
        return bookIndex.find(isbn) != bookIndex.end();
    }

    Book getBook(const string& isbn) {
        Book book;
        if (!bookExists(isbn)) return book;
        long pos = bookIndex[isbn];
        bookFile.open(bookFilename, ios::in | ios::binary);
        bookFile.seekg(pos);
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));
        bookFile.close();
        return book;
    }

    bool createOrUpdateBook(const Book& book) {
        string isbn = book.isbn;
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);

        if (bookExists(isbn)) {
            long pos = bookIndex[isbn];
            bookFile.seekp(pos);
        } else {
            bookFile.seekp(0, ios::end);
            long pos = bookFile.tellp();
            bookIndex[isbn] = pos;
        }
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();
        return true;
    }

    bool updateBookField(const string& isbn, const string& field, const string& value) {
        if (!bookExists(isbn)) return false;
        long pos = bookIndex[isbn];
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);
        bookFile.seekg(pos);
        Book book;
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));

        if (field == "name") {
            book.setName(value);
        } else if (field == "author") {
            book.setAuthor(value);
        } else if (field == "keyword") {
            book.setKeyword(value);
        } else if (field == "price") {
            book.price = stod(value);
        } else if (field == "isbn") {
            book.setISBN(value);
        }

        bookFile.seekp(pos);
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();
        return true;
    }

    bool updateBookPrice(const string& isbn, double price) {
        if (!bookExists(isbn)) return false;
        long pos = bookIndex[isbn];
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);
        bookFile.seekg(pos);
        Book book;
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));
        book.price = price;
        bookFile.seekp(pos);
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();
        return true;
    }

    bool addStock(const string& isbn, int quantity) {
        if (!bookExists(isbn)) return false;
        long pos = bookIndex[isbn];
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);
        bookFile.seekg(pos);
        Book book;
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));
        book.quantity += quantity;
        bookFile.seekp(pos);
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();
        return true;
    }

    bool reduceStock(const string& isbn, int quantity) {
        if (!bookExists(isbn)) return false;
        long pos = bookIndex[isbn];
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);
        bookFile.seekg(pos);
        Book book;
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));
        if (book.quantity < quantity) {
            bookFile.close();
            return false;
        }
        book.quantity -= quantity;
        bookFile.seekp(pos);
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();
        return true;
    }

    double getBookPrice(const string& isbn) {
        if (!bookExists(isbn)) return 0.0;
        return getBook(isbn).price;
    }

    int getBookStock(const string& isbn) {
        if (!bookExists(isbn)) return 0;
        return getBook(isbn).quantity;
    }

    vector<Book> getAllBooks() {
        vector<Book> books;
        bookFile.open(bookFilename, ios::in | ios::binary | ios::out);
        if (!bookFile.is_open()) {
            return books;
        }
        Book book;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (book.isbn[0] != '\0') {
                books.push_back(book);
            }
        }
        bookFile.close();
        sort(books.begin(), books.end(), [](const Book& a, const Book& b) {
            return string(a.isbn) < string(b.isbn);
        });
        return books;
    }

    vector<Book> searchByISBN(const string& isbn) {
        vector<Book> books;
        if (bookExists(isbn)) {
            books.push_back(getBook(isbn));
        }
        return books;
    }

    vector<Book> searchByName(const string& name) {
        vector<Book> books;
        bookFile.open(bookFilename, ios::in | ios::binary);
        Book book;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (book.isbn[0] != '\0' && book.name == name) {
                books.push_back(book);
            }
        }
        bookFile.close();
        sort(books.begin(), books.end(), [](const Book& a, const Book& b) {
            return string(a.isbn) < string(b.isbn);
        });
        return books;
    }

    vector<Book> searchByAuthor(const string& author) {
        vector<Book> books;
        bookFile.open(bookFilename, ios::in | ios::binary);
        Book book;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (book.isbn[0] != '\0' && book.author == author) {
                books.push_back(book);
            }
        }
        bookFile.close();
        sort(books.begin(), books.end(), [](const Book& a, const Book& b) {
            return string(a.isbn) < string(b.isbn);
        });
        return books;
    }

    vector<Book> searchByKeyword(const string& keyword) {
        vector<Book> books;
        bookFile.open(bookFilename, ios::in | ios::binary);
        Book book;
        while (bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book))) {
            if (book.isbn[0] != '\0') {
                string kw = book.keyword;
                if (kw.find(keyword) != string::npos) {
                    // Check if it's a complete keyword match (separated by |)
                    bool match = false;
                    size_t start = 0, end;
                    while ((end = kw.find('|', start)) != string::npos) {
                        if (kw.substr(start, end - start) == keyword) {
                            match = true;
                            break;
                        }
                        start = end + 1;
                    }
                    if (!match && kw.substr(start) == keyword) {
                        match = true;
                    }
                    if (match) books.push_back(book);
                }
            }
        }
        bookFile.close();
        sort(books.begin(), books.end(), [](const Book& a, const Book& b) {
            return string(a.isbn) < string(b.isbn);
        });
        return books;
    }

    bool changeISBN(const string& oldISBN, const string& newISBN) {
        if (!bookExists(oldISBN)) return false;
        if (bookExists(newISBN) && newISBN != oldISBN) return false;

        long pos = bookIndex[oldISBN];
        bookFile.open(bookFilename, ios::in | ios::out | ios::binary);
        bookFile.seekg(pos);
        Book book;
        bookFile.read(reinterpret_cast<char*>(&book), sizeof(Book));
        book.setISBN(newISBN);
        bookFile.seekp(pos);
        bookFile.write(reinterpret_cast<const char*>(&book), sizeof(Book));
        bookFile.close();

        bookIndex.erase(oldISBN);
        bookIndex[newISBN] = pos;
        return true;
    }
};

class FinanceManager {
private:
    fstream financeFile;
    string financeFilename = "finance.dat";
    vector<FinanceRecord> records;

    void loadRecords() {
        financeFile.open(financeFilename, ios::in | ios::binary);
        if (financeFile.is_open()) {
            FinanceRecord rec;
            while (financeFile.read(reinterpret_cast<char*>(&rec), sizeof(FinanceRecord))) {
                records.push_back(rec);
            }
            financeFile.close();
        }
    }

public:
    FinanceManager() {
        loadRecords();
    }

    ~FinanceManager() {
        if (financeFile.is_open()) financeFile.close();
    }

    void addIncome(double amount) {
        FinanceRecord rec;
        rec.income = amount;
        records.push_back(rec);
        financeFile.open(financeFilename, ios::out | ios::binary | ios::app);
        financeFile.write(reinterpret_cast<const char*>(&rec), sizeof(FinanceRecord));
        financeFile.close();
    }

    void addExpense(double amount) {
        FinanceRecord rec;
        rec.expense = amount;
        records.push_back(rec);
        financeFile.open(financeFilename, ios::out | ios::binary | ios::app);
        financeFile.write(reinterpret_cast<const char*>(&rec), sizeof(FinanceRecord));
        financeFile.close();
    }

    pair<double, double> getTotalFinance() {
        double totalIncome = 0.0, totalExpense = 0.0;
        for (const auto& rec : records) {
            totalIncome += rec.income;
            totalExpense += rec.expense;
        }
        return {totalIncome, totalExpense};
    }

    pair<double, double> getRecentFinance(int count) {
        double totalIncome = 0.0, totalExpense = 0.0;
        int n = records.size();
        int start = max(0, n - count);
        for (int i = start; i < n; i++) {
            totalIncome += records[i].income;
            totalExpense += records[i].expense;
        }
        return {totalIncome, totalExpense};
    }

    int getRecordCount() {
        return records.size();
    }
};

class LogManager {
private:
    fstream logFile;
    string logFilename = "system.log";

public:
    void log(const string& message) {
        logFile.open(logFilename, ios::out | ios::app);
        logFile << message << endl;
        logFile.close();
    }

    string getAllLogs() {
        string logs;
        logFile.open(logFilename, ios::in);
        if (logFile.is_open()) {
            string line;
            while (getline(logFile, line)) {
                logs += line + "\n";
            }
            logFile.close();
        }
        return logs;
    }
};

class BookstoreSystem {
private:
    AccountManager accountManager;
    BookManager bookManager;
    FinanceManager financeManager;
    LogManager logManager;

    bool isValidUserID(const string& s) {
        if (s.empty() || s.length() > MAX_USER_ID_LEN) return false;
        for (char c : s) {
            if (!isalnum(c) && c != '_') return false;
        }
        return true;
    }

    bool isValidPassword(const string& s) {
        if (s.empty() || s.length() > MAX_PASSWORD_LEN) return false;
        for (char c : s) {
            if (!isalnum(c) && c != '_') return false;
        }
        return true;
    }

    bool isValidUsername(const string& s) {
        if (s.empty() || s.length() > MAX_USERNAME_LEN) return false;
        for (char c : s) {
            if (c < 32 || c > 126) return false; // ASCII except invisible
        }
        return true;
    }

    bool isValidISBN(const string& s) {
        if (s.empty() || s.length() > MAX_ISBN_LEN) return false;
        for (char c : s) {
            if (c < 32 || c > 126) return false;
        }
        return true;
    }

    bool isValidBookName(const string& s) {
        if (s.empty() || s.length() > MAX_BOOKNAME_LEN) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        return true;
    }

    bool isValidAuthor(const string& s) {
        if (s.empty() || s.length() > MAX_AUTHOR_LEN) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        return true;
    }

    bool isValidKeyword(const string& s) {
        if (s.empty() || s.length() > MAX_KEYWORD_LEN) return false;
        for (char c : s) {
            if (c < 32 || c > 126 || c == '"') return false;
        }
        return true;
    }

    bool isValidPrice(const string& s) {
        if (s.empty() || s.length() > MAX_PRICE_LEN) return false;
        bool hasDot = false;
        for (char c : s) {
            if (!isdigit(c)) {
                if (c == '.') {
                    if (hasDot) return false;
                    hasDot = true;
                } else {
                    return false;
                }
            }
        }
        return true;
    }

    bool isValidQuantity(const string& s) {
        if (s.empty() || s.length() > MAX_QUANTITY_LEN) return false;
        for (char c : s) {
            if (!isdigit(c)) return false;
        }
        if (s.length() > 1 && s[0] == '0') return false;
        return true;
    }

    bool isValidCount(const string& s) {
        if (s.empty() || s.length() > MAX_COUNT_LEN) return false;
        for (char c : s) {
            if (!isdigit(c)) return false;
        }
        return true;
    }

    bool hasDuplicateKeywords(const string& keyword) {
        set<string> seen;
        size_t start = 0, end;
        while ((end = keyword.find('|', start)) != string::npos) {
            string kw = keyword.substr(start, end - start);
            if (seen.count(kw)) return true;
            seen.insert(kw);
            start = end + 1;
        }
        string last = keyword.substr(start);
        if (seen.count(last)) return true;
        return false;
    }

    bool hasMultipleKeywords(const string& keyword) {
        return keyword.find('|') != string::npos;
    }

    string formatPrice(double price) {
        ostringstream oss;
        oss << fixed << setprecision(2) << price;
        return oss.str();
    }

    void printBook(const Book& book) {
        cout << book.isbn << "\t" << book.name << "\t"
             << book.author << "\t" << book.keyword << "\t"
             << formatPrice(book.price) << "\t" << book.quantity << "\n";
    }

    vector<string> split(const string& s, char delimiter) {
        vector<string> tokens;
        string token;
        istringstream iss(s);
        while (getline(iss, token, delimiter)) {
            tokens.push_back(token);
        }
        return tokens;
    }

    string trim(const string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    vector<string> parseCommand(const string& line) {
        vector<string> parts;
        string current;
        bool inQuotes = false;

        for (size_t i = 0; i < line.length(); i++) {
            char c = line[i];
            if (c == '"') {
                current += c;
                inQuotes = !inQuotes;
            } else if (c == ' ' && !inQuotes) {
                if (!current.empty()) {
                    parts.push_back(current);
                    current.clear();
                }
            } else {
                current += c;
            }
        }
        if (!current.empty()) {
            parts.push_back(current);
        }

        return parts;
    }

public:
    bool executeCommand(const string& line) {
        string trimmed = trim(line);
        if (trimmed.empty()) return true;

        vector<string> parts = parseCommand(trimmed);
        if (parts.empty()) return true;

        string cmd = parts[0];
        int currentPrivilege = accountManager.getCurrentPrivilege();

        if (cmd == "quit" || cmd == "exit") {
            return false;
        }
        else if (cmd == "su") {
            return handleSu(parts, currentPrivilege);
        }
        else if (cmd == "logout") {
            return handleLogout(currentPrivilege);
        }
        else if (cmd == "register") {
            return handleRegister(parts, currentPrivilege);
        }
        else if (cmd == "passwd") {
            return handlePasswd(parts, currentPrivilege);
        }
        else if (cmd == "useradd") {
            return handleUseradd(parts, currentPrivilege);
        }
        else if (cmd == "delete") {
            return handleDelete(parts, currentPrivilege);
        }
        else if (cmd == "show") {
            return handleShow(parts, currentPrivilege);
        }
        else if (cmd == "buy") {
            return handleBuy(parts, currentPrivilege);
        }
        else if (cmd == "select") {
            return handleSelect(parts, currentPrivilege);
        }
        else if (cmd == "modify") {
            return handleModify(parts, currentPrivilege);
        }
        else if (cmd == "import") {
            return handleImport(parts, currentPrivilege);
        }
        else if (cmd == "report") {
            return handleReport(parts, currentPrivilege);
        }
        else if (cmd == "log") {
            return handleLog(currentPrivilege);
        }
        else {
            cout << "Invalid\n";
            return true;
        }
    }

private:
    bool handleSu(const vector<string>& parts, int currentPrivilege) {
        // {0} su [UserID] ([Password])?
        if (parts.size() < 2 || parts.size() > 3) {
            cout << "Invalid\n";
            return true;
        }

        string userid = parts[1];
        if (!isValidUserID(userid)) {
            cout << "Invalid\n";
            return true;
        }

        string password;
        if (parts.size() == 3) {
            password = parts[2];
            if (!isValidPassword(password)) {
                cout << "Invalid\n";
                return true;
            }
        }

        if (accountManager.login(userid, password, currentPrivilege)) {
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handleLogout(int currentPrivilege) {
        // {1} logout
        if (currentPrivilege < 1) {
            cout << "Invalid\n";
            return true;
        }

        if (accountManager.logout()) {
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handleRegister(const vector<string>& parts, int currentPrivilege) {
        // {0} register [UserID] [Password] [Username]
        if (parts.size() != 4) {
            cout << "Invalid\n";
            return true;
        }

        string userid = parts[1];
        string password = parts[2];
        string username = parts[3];

        if (!isValidUserID(userid) || !isValidPassword(password) || !isValidUsername(username)) {
            cout << "Invalid\n";
            return true;
        }

        if (accountManager.createAccount(userid, password, username, 1)) {
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handlePasswd(const vector<string>& parts, int currentPrivilege) {
        // {1} passwd [UserID] ([CurrentPassword])? [NewPassword]
        if (parts.size() < 3 || parts.size() > 4) {
            cout << "Invalid\n";
            return true;
        }

        string userid = parts[1];
        if (!isValidUserID(userid)) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 1) {
            cout << "Invalid\n";
            return true;
        }

        bool success;
        if (parts.size() == 4) {
            string oldPassword = parts[2];
            string newPassword = parts[3];
            if (!isValidPassword(oldPassword) || !isValidPassword(newPassword)) {
                cout << "Invalid\n";
                return true;
            }
            success = accountManager.changePassword(userid, oldPassword, newPassword);
        } else {
            // Root can omit current password
            if (currentPrivilege != 7) {
                cout << "Invalid\n";
                return true;
            }
            string newPassword = parts[2];
            if (!isValidPassword(newPassword)) {
                cout << "Invalid\n";
                return true;
            }
            success = accountManager.changePasswordRoot(userid, newPassword);
        }

        if (!success) {
            cout << "Invalid\n";
        }
        return true;
    }

    bool handleUseradd(const vector<string>& parts, int currentPrivilege) {
        // {3} useradd [UserID] [Password] [Privilege] [Username]
        if (parts.size() != 5) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 3) {
            cout << "Invalid\n";
            return true;
        }

        string userid = parts[1];
        string password = parts[2];
        string privilegeStr = parts[3];
        string username = parts[4];

        if (!isValidUserID(userid) || !isValidPassword(password) || !isValidUsername(username)) {
            cout << "Invalid\n";
            return true;
        }

        if (privilegeStr.length() != 1 || !isdigit(privilegeStr[0])) {
            cout << "Invalid\n";
            return true;
        }

        int privilege = privilegeStr[0] - '0';
        if (privilege != 1 && privilege != 3) {
            cout << "Invalid\n";
            return true;
        }

        if (privilege >= currentPrivilege) {
            cout << "Invalid\n";
            return true;
        }

        if (accountManager.createAccount(userid, password, username, privilege)) {
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handleDelete(const vector<string>& parts, int currentPrivilege) {
        // {7} delete [UserID]
        if (parts.size() != 2) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 7) {
            cout << "Invalid\n";
            return true;
        }

        string userid = parts[1];
        if (!isValidUserID(userid)) {
            cout << "Invalid\n";
            return true;
        }

        if (accountManager.deleteAccount(userid)) {
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handleShow(const vector<string>& parts, int currentPrivilege) {
        // {1} show (-ISBN=[ISBN] | -name="[BookName]" | -author="[Author]" | -keyword="[Keyword]")?
        if (currentPrivilege < 1) {
            cout << "Invalid\n";
            return true;
        }

        if (parts.size() == 1) {
            // Show all books
            vector<Book> books = bookManager.getAllBooks();
            for (const auto& book : books) {
                printBook(book);
            }
            if (books.empty()) {
                cout << "\n";
            }
            return true;
        }

        if (parts.size() != 2) {
            cout << "Invalid\n";
            return true;
        }

        string arg = parts[1];
        vector<Book> books;

        if (arg.substr(0, 6) == "-ISBN=") {
            string isbn = arg.substr(6);
            if (!isValidISBN(isbn) || isbn.empty()) {
                cout << "Invalid\n";
                return true;
            }
            books = bookManager.searchByISBN(isbn);
        }
        else if (arg.substr(0, 7) == "-name=\"") {
            if (arg.back() != '"' || arg.length() < 9) {
                cout << "Invalid\n";
                return true;
            }
            string name = arg.substr(7, arg.length() - 8);
            if (!isValidBookName(name)) {
                cout << "Invalid\n";
                return true;
            }
            books = bookManager.searchByName(name);
        }
        else if (arg.substr(0, 9) == "-author=\"") {
            if (arg.back() != '"' || arg.length() < 11) {
                cout << "Invalid\n";
                return true;
            }
            string author = arg.substr(9, arg.length() - 10);
            if (!isValidAuthor(author)) {
                cout << "Invalid\n";
                return true;
            }
            books = bookManager.searchByAuthor(author);
        }
        else if (arg.substr(0, 10) == "-keyword=\"") {
            if (arg.back() != '"' || arg.length() < 12) {
                cout << "Invalid\n";
                return true;
            }
            string keyword = arg.substr(10, arg.length() - 11);
            if (!isValidKeyword(keyword)) {
                cout << "Invalid\n";
                return true;
            }
            if (hasMultipleKeywords(keyword)) {
                cout << "Invalid\n";
                return true;
            }
            books = bookManager.searchByKeyword(keyword);
        }
        else {
            cout << "Invalid\n";
            return true;
        }

        for (const auto& book : books) {
            printBook(book);
        }
        if (books.empty()) {
            cout << "\n";
        }

        return true;
    }

    bool handleBuy(const vector<string>& parts, int currentPrivilege) {
        // {1} buy [ISBN] [Quantity]
        if (parts.size() != 3) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 1) {
            cout << "Invalid\n";
            return true;
        }

        string isbn = parts[1];
        string quantityStr = parts[2];

        if (!isValidISBN(isbn) || !isValidQuantity(quantityStr)) {
            cout << "Invalid\n";
            return true;
        }

        int quantity = stoi(quantityStr);
        if (quantity <= 0) {
            cout << "Invalid\n";
            return true;
        }

        if (!bookManager.bookExists(isbn)) {
            cout << "Invalid\n";
            return true;
        }

        int stock = bookManager.getBookStock(isbn);
        if (stock < quantity) {
            cout << "Invalid\n";
            return true;
        }

        double price = bookManager.getBookPrice(isbn);
        double total = price * quantity;

        if (bookManager.reduceStock(isbn, quantity)) {
            financeManager.addIncome(total);
            cout << formatPrice(total) << "\n";
            return true;
        } else {
            cout << "Invalid\n";
            return true;
        }
    }

    bool handleSelect(const vector<string>& parts, int currentPrivilege) {
        // {3} select [ISBN]
        if (parts.size() != 2) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 3) {
            cout << "Invalid\n";
            return true;
        }

        string isbn = parts[1];
        if (!isValidISBN(isbn)) {
            cout << "Invalid\n";
            return true;
        }

        if (!bookManager.bookExists(isbn)) {
            // Create new book with only ISBN
            Book book;
            book.setISBN(isbn);
            bookManager.createOrUpdateBook(book);
        }

        accountManager.setSelectedBook(isbn);
        return true;
    }

    bool handleModify(const vector<string>& parts, int currentPrivilege) {
        // {3} modify (-ISBN=[ISBN] | -name="[BookName]" | -author="[Author]" | -keyword="[Keyword]" | -price=[Price])+
        if (parts.size() < 2) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 3) {
            cout << "Invalid\n";
            return true;
        }

        string selectedISBN = accountManager.getSelectedBook();
        if (selectedISBN.empty()) {
            cout << "Invalid\n";
            return true;
        }

        set<string> usedParams;
        string newISBN = selectedISBN;
        string newName, newAuthor, newKeyword;
        double newPrice = -1;
        bool hasPrice = false;

        for (size_t i = 1; i < parts.size(); i++) {
            string arg = parts[i];
            string paramType;

            if (arg.substr(0, 6) == "-ISBN=") {
                paramType = "ISBN";
                if (usedParams.count(paramType)) {
                    cout << "Invalid\n";
                    return true;
                }
                usedParams.insert(paramType);
                newISBN = arg.substr(6);
                if (!isValidISBN(newISBN) || newISBN.empty()) {
                    cout << "Invalid\n";
                    return true;
                }
                if (newISBN == selectedISBN) {
                    cout << "Invalid\n";
                    return true;
                }
            }
            else if (arg.substr(0, 7) == "-name=\"") {
                paramType = "name";
                if (usedParams.count(paramType)) {
                    cout << "Invalid\n";
                    return true;
                }
                usedParams.insert(paramType);
                if (arg.back() != '"' || arg.length() < 9) {
                    cout << "Invalid\n";
                    return true;
                }
                newName = arg.substr(7, arg.length() - 8);
                if (!isValidBookName(newName)) {
                    cout << "Invalid\n";
                    return true;
                }
            }
            else if (arg.substr(0, 9) == "-author=\"") {
                paramType = "author";
                if (usedParams.count(paramType)) {
                    cout << "Invalid\n";
                    return true;
                }
                usedParams.insert(paramType);
                if (arg.back() != '"' || arg.length() < 11) {
                    cout << "Invalid\n";
                    return true;
                }
                newAuthor = arg.substr(9, arg.length() - 10);
                if (!isValidAuthor(newAuthor)) {
                    cout << "Invalid\n";
                    return true;
                }
            }
            else if (arg.substr(0, 10) == "-keyword=\"") {
                paramType = "keyword";
                if (usedParams.count(paramType)) {
                    cout << "Invalid\n";
                    return true;
                }
                usedParams.insert(paramType);
                if (arg.back() != '"' || arg.length() < 12) {
                    cout << "Invalid\n";
                    return true;
                }
                newKeyword = arg.substr(10, arg.length() - 11);
                if (!isValidKeyword(newKeyword)) {
                    cout << "Invalid\n";
                    return true;
                }
                if (hasDuplicateKeywords(newKeyword)) {
                    cout << "Invalid\n";
                    return true;
                }
            }
            else if (arg.substr(0, 7) == "-price=") {
                paramType = "price";
                if (usedParams.count(paramType)) {
                    cout << "Invalid\n";
                    return true;
                }
                usedParams.insert(paramType);
                string priceStr = arg.substr(7);
                if (!isValidPrice(priceStr) || priceStr.empty()) {
                    cout << "Invalid\n";
                    return true;
                }
                newPrice = stod(priceStr);
                hasPrice = true;
            }
            else {
                cout << "Invalid\n";
                return true;
            }
        }

        // Check if changing ISBN to existing one
        if (newISBN != selectedISBN && bookManager.bookExists(newISBN)) {
            cout << "Invalid\n";
            return true;
        }

        // Apply changes
        Book book = bookManager.getBook(selectedISBN);

        if (newISBN != selectedISBN) {
            // Special handling for ISBN change
            book.setISBN(newISBN);
            if (!newName.empty()) book.setName(newName);
            if (!newAuthor.empty()) book.setAuthor(newAuthor);
            if (!newKeyword.empty()) book.setKeyword(newKeyword);
            if (hasPrice) book.price = newPrice;
            bookManager.changeISBN(selectedISBN, newISBN);
            // Update other fields after ISBN change
            if (!newName.empty() || !newAuthor.empty() || !newKeyword.empty() || hasPrice) {
                book = bookManager.getBook(newISBN);
                if (!newName.empty()) book.setName(newName);
                if (!newAuthor.empty()) book.setAuthor(newAuthor);
                if (!newKeyword.empty()) book.setKeyword(newKeyword);
                if (hasPrice) book.price = newPrice;
                bookManager.createOrUpdateBook(book);
            }
            accountManager.setSelectedBook(newISBN);
        } else {
            // No ISBN change, just update fields
            if (!newName.empty()) book.setName(newName);
            if (!newAuthor.empty()) book.setAuthor(newAuthor);
            if (!newKeyword.empty()) book.setKeyword(newKeyword);
            if (hasPrice) book.price = newPrice;
            bookManager.createOrUpdateBook(book);
        }

        return true;
    }

    bool handleImport(const vector<string>& parts, int currentPrivilege) {
        // {3} import [Quantity] [TotalCost]
        if (parts.size() != 3) {
            cout << "Invalid\n";
            return true;
        }

        if (currentPrivilege < 3) {
            cout << "Invalid\n";
            return true;
        }

        string selectedISBN = accountManager.getSelectedBook();
        if (selectedISBN.empty()) {
            cout << "Invalid\n";
            return true;
        }

        string quantityStr = parts[1];
        string costStr = parts[2];

        if (!isValidQuantity(quantityStr) || !isValidPrice(costStr)) {
            cout << "Invalid\n";
            return true;
        }

        int quantity = stoi(quantityStr);
        double cost = stod(costStr);

        if (quantity <= 0 || cost <= 0) {
            cout << "Invalid\n";
            return true;
        }

        bookManager.addStock(selectedISBN, quantity);
        financeManager.addExpense(cost);

        return true;
    }

    bool handleShowFinance(const vector<string>& parts, int currentPrivilege) {
        // {7} show finance ([Count])?
        if (currentPrivilege < 7) {
            cout << "Invalid\n";
            return true;
        }

        if (parts.size() == 2) {
            string countStr = parts[1];
            if (!isValidCount(countStr)) {
                cout << "Invalid\n";
                return true;
            }
            int count = stoi(countStr);
            if (count == 0) {
                cout << "\n";
                return true;
            }
            if (count > financeManager.getRecordCount()) {
                cout << "Invalid\n";
                return true;
            }
            auto finance = financeManager.getRecentFinance(count);
            cout << "+ " << formatPrice(finance.first) << " - " << formatPrice(finance.second) << "\n";
        } else if (parts.size() == 1) {
            auto finance = financeManager.getTotalFinance();
            cout << "+ " << formatPrice(finance.first) << " - " << formatPrice(finance.second) << "\n";
        } else {
            cout << "Invalid\n";
        }
        return true;
    }

    bool handleReport(const vector<string>& parts, int currentPrivilege) {
        // {7} report finance | report employee
        if (currentPrivilege < 7) {
            cout << "Invalid\n";
            return true;
        }

        if (parts.size() != 2) {
            cout << "Invalid\n";
            return true;
        }

        if (parts[1] == "finance") {
            auto finance = financeManager.getTotalFinance();
            cout << "Financial Report:\n";
            cout << "Total Income: " << formatPrice(finance.first) << "\n";
            cout << "Total Expense: " << formatPrice(finance.second) << "\n";
            cout << "Net Profit: " << formatPrice(finance.first - finance.second) << "\n";
        } else if (parts[1] == "employee") {
            cout << "Employee Work Report:\n";
            cout << "No employee activity recorded.\n";
        } else {
            cout << "Invalid\n";
        }
        return true;
    }

    bool handleLog(int currentPrivilege) {
        // {7} log
        if (currentPrivilege < 7) {
            cout << "Invalid\n";
            return true;
        }

        cout << "System Log:\n";
        cout << logManager.getAllLogs();
        return true;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    BookstoreSystem system;
    string line;

    while (getline(cin, line)) {
        if (!system.executeCommand(line)) {
            break;
        }
    }

    return 0;
}
