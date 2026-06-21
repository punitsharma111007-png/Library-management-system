/*
    Library Management System
    ---------------------------------
    A console-based Library Management System in C++ using OOP.

    Features:
      - Add / view books
      - Add / view members
      - Issue a book to a member
      - Return a book
      - Search books by title or author
      - Data persistence: books, members, and issue records are saved
        to text files (books.txt, members.txt, issued.txt) and reloaded
        automatically when the program starts.

    Compile:
        g++ -std=c++17 -O2 -o library_management_system library_management_system.cpp
    Run:
        ./library_management_system
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>

using namespace std;

// ------------------------- File names for persistence -------------------------
const string BOOKS_FILE   = "books.txt";
const string MEMBERS_FILE = "members.txt";
const string ISSUED_FILE  = "issued.txt";

// ------------------------- Utility helpers -------------------------

// Converts a string to lowercase (used for case-insensitive search)
string toLower(const string &s) {
    string result = s;
    transform(result.begin(), result.end(), result.begin(),
              [](unsigned char c) { return tolower(c); });
    return result;
}

// Reads a full line of input safely, clearing the input buffer first
string readLine(const string &prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    return line;
}

// Reads an integer safely, re-prompting on invalid input
int readInt(const string &prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }
        cout << "Invalid input. Please enter a number.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// ------------------------- Book class -------------------------
class Book {
public:
    int id;
    string title;
    string author;
    int totalCopies;
    int availableCopies;

    Book() : id(0), totalCopies(0), availableCopies(0) {}

    Book(int id, const string &title, const string &author, int totalCopies, int availableCopies)
        : id(id), title(title), author(author),
          totalCopies(totalCopies), availableCopies(availableCopies) {}

    // Serialize to a single line for file storage (pipe-delimited)
    string serialize() const {
        ostringstream oss;
        oss << id << "|" << title << "|" << author << "|"
            << totalCopies << "|" << availableCopies;
        return oss.str();
    }

    // Build a Book object from a stored line
    static Book deserialize(const string &line) {
        stringstream ss(line);
        string idStr, title, author, totalStr, availStr;
        getline(ss, idStr, '|');
        getline(ss, title, '|');
        getline(ss, author, '|');
        getline(ss, totalStr, '|');
        getline(ss, availStr, '|');
        return Book(stoi(idStr), title, author, stoi(totalStr), stoi(availStr));
    }

    void print() const {
        cout << "ID: " << id
             << " | Title: " << title
             << " | Author: " << author
             << " | Total Copies: " << totalCopies
             << " | Available: " << availableCopies
             << "\n";
    }
};

// ------------------------- Member class -------------------------
class Member {
public:
    int id;
    string name;
    string contact;

    Member() : id(0) {}

    Member(int id, const string &name, const string &contact)
        : id(id), name(name), contact(contact) {}

    string serialize() const {
        ostringstream oss;
        oss << id << "|" << name << "|" << contact;
        return oss.str();
    }

    static Member deserialize(const string &line) {
        stringstream ss(line);
        string idStr, name, contact;
        getline(ss, idStr, '|');
        getline(ss, name, '|');
        getline(ss, contact, '|');
        return Member(stoi(idStr), name, contact);
    }

    void print() const {
        cout << "ID: " << id
             << " | Name: " << name
             << " | Contact: " << contact
             << "\n";
    }
};

// ------------------------- IssueRecord struct -------------------------
// Represents one currently-issued (not yet returned) book.
struct IssueRecord {
    int bookId;
    int memberId;

    string serialize() const {
        ostringstream oss;
        oss << bookId << "|" << memberId;
        return oss.str();
    }

    static IssueRecord deserialize(const string &line) {
        stringstream ss(line);
        string b, m;
        getline(ss, b, '|');
        getline(ss, m, '|');
        IssueRecord rec;
        rec.bookId = stoi(b);
        rec.memberId = stoi(m);
        return rec;
    }
};

// ------------------------- Library class -------------------------
// Manages all books, members, and issue records, plus file persistence.
class Library {
private:
    vector<Book> books;
    vector<Member> members;
    vector<IssueRecord> issuedRecords;

    int nextBookId;
    int nextMemberId;

public:
    Library() : nextBookId(1), nextMemberId(1) {
        loadAll();
    }

    // ---------------- Persistence ----------------
    void loadAll() {
        loadBooks();
        loadMembers();
        loadIssued();
    }

    void loadBooks() {
        ifstream file(BOOKS_FILE);
        if (!file) return;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            Book b = Book::deserialize(line);
            books.push_back(b);
            nextBookId = max(nextBookId, b.id + 1);
        }
    }

    void loadMembers() {
        ifstream file(MEMBERS_FILE);
        if (!file) return;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            Member m = Member::deserialize(line);
            members.push_back(m);
            nextMemberId = max(nextMemberId, m.id + 1);
        }
    }

    void loadIssued() {
        ifstream file(ISSUED_FILE);
        if (!file) return;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            issuedRecords.push_back(IssueRecord::deserialize(line));
        }
    }

    void saveBooks() const {
        ofstream file(BOOKS_FILE);
        for (const auto &b : books) file << b.serialize() << "\n";
    }

    void saveMembers() const {
        ofstream file(MEMBERS_FILE);
        for (const auto &m : members) file << m.serialize() << "\n";
    }

    void saveIssued() const {
        ofstream file(ISSUED_FILE);
        for (const auto &r : issuedRecords) file << r.serialize() << "\n";
    }

    void saveAll() const {
        saveBooks();
        saveMembers();
        saveIssued();
    }

    // ---------------- Book helpers ----------------
    Book* findBookById(int id) {
        for (auto &b : books) if (b.id == id) return &b;
        return nullptr;
    }

    Member* findMemberById(int id) {
        for (auto &m : members) if (m.id == id) return &m;
        return nullptr;
    }

    // ---------------- Core features ----------------

    void addBook() {
        cout << "\n--- Add New Book ---\n";
        string title = readLine("Enter title: ");
        string author = readLine("Enter author: ");
        int copies = readInt("Enter number of copies: ");
        if (copies < 1) copies = 1;

        Book b(nextBookId++, title, author, copies, copies);
        books.push_back(b);
        saveBooks();
        cout << "Book added successfully with ID " << b.id << ".\n";
    }

    void viewBooks() const {
        cout << "\n--- All Books ---\n";
        if (books.empty()) {
            cout << "No books in the library yet.\n";
            return;
        }
        for (const auto &b : books) b.print();
    }

    void addMember() {
        cout << "\n--- Add New Member ---\n";
        string name = readLine("Enter member name: ");
        string contact = readLine("Enter contact (phone/email): ");

        Member m(nextMemberId++, name, contact);
        members.push_back(m);
        saveMembers();
        cout << "Member added successfully with ID " << m.id << ".\n";
    }

    void viewMembers() const {
        cout << "\n--- All Members ---\n";
        if (members.empty()) {
            cout << "No members registered yet.\n";
            return;
        }
        for (const auto &m : members) m.print();
    }

    void issueBook() {
        cout << "\n--- Issue Book ---\n";
        if (books.empty() || members.empty()) {
            cout << "You need at least one book and one member before issuing.\n";
            return;
        }
        int bookId = readInt("Enter Book ID: ");
        int memberId = readInt("Enter Member ID: ");

        Book *b = findBookById(bookId);
        Member *m = findMemberById(memberId);

        if (!b) { cout << "Book not found.\n"; return; }
        if (!m) { cout << "Member not found.\n"; return; }
        if (b->availableCopies <= 0) {
            cout << "No available copies of \"" << b->title << "\" right now.\n";
            return;
        }

        b->availableCopies--;
        issuedRecords.push_back({bookId, memberId});
        saveBooks();
        saveIssued();

        cout << "Book \"" << b->title << "\" issued to " << m->name << ".\n";
    }

    void returnBook() {
        cout << "\n--- Return Book ---\n";
        int bookId = readInt("Enter Book ID: ");
        int memberId = readInt("Enter Member ID: ");

        auto it = find_if(issuedRecords.begin(), issuedRecords.end(),
                           [&](const IssueRecord &r) {
                               return r.bookId == bookId && r.memberId == memberId;
                           });

        if (it == issuedRecords.end()) {
            cout << "No matching issue record found for that book and member.\n";
            return;
        }

        Book *b = findBookById(bookId);
        if (b) {
            b->availableCopies = min(b->totalCopies, b->availableCopies + 1);
            saveBooks();
        }

        issuedRecords.erase(it);
        saveIssued();

        cout << "Book returned successfully.\n";
    }

    void viewIssuedBooks() {
        cout << "\n--- Currently Issued Books ---\n";
        if (issuedRecords.empty()) {
            cout << "No books are currently issued.\n";
            return;
        }
        for (const auto &r : issuedRecords) {
            Book *b = findBookById(r.bookId);
            Member *m = findMemberById(r.memberId);
            cout << "Book: " << (b ? b->title : "Unknown")
                 << " (ID " << r.bookId << ")"
                 << " -> Member: " << (m ? m->name : "Unknown")
                 << " (ID " << r.memberId << ")\n";
        }
    }

    void searchBooks() const {
        cout << "\n--- Search Books ---\n";
        cout << "Search by: 1. Title  2. Author\n";
        int choice = readInt("Enter choice: ");
        string query = toLower(readLine("Enter search text: "));

        bool found = false;
        for (const auto &b : books) {
            bool match = false;
            if (choice == 1) match = toLower(b.title).find(query) != string::npos;
            else if (choice == 2) match = toLower(b.author).find(query) != string::npos;

            if (match) {
                b.print();
                found = true;
            }
        }
        if (!found) cout << "No matching books found.\n";
    }
};

// ------------------------- Menu -------------------------
void printMenu() {
    cout << "\n==========================================\n";
    cout << "        LIBRARY MANAGEMENT SYSTEM\n";
    cout << "==========================================\n";
    cout << "1. Add Book\n";
    cout << "2. View All Books\n";
    cout << "3. Add Member\n";
    cout << "4. View All Members\n";
    cout << "5. Issue Book\n";
    cout << "6. Return Book\n";
    cout << "7. View Issued Books\n";
    cout << "8. Search Books (by Title/Author)\n";
    cout << "9. Exit\n";
    cout << "==========================================\n";
}

int main() {
    Library library;
    bool running = true;

    cout << "Welcome to the Library Management System!\n";
    cout << "(Data is automatically loaded from and saved to local files.)\n";

    while (running) {
        printMenu();
        int choice = readInt("Enter your choice: ");

        switch (choice) {
            case 1: library.addBook(); break;
            case 2: library.viewBooks(); break;
            case 3: library.addMember(); break;
            case 4: library.viewMembers(); break;
            case 5: library.issueBook(); break;
            case 6: library.returnBook(); break;
            case 7: library.viewIssuedBooks(); break;
            case 8: library.searchBooks(); break;
            case 9:
                cout << "All data saved. Goodbye!\n";
                running = false;
                break;
            default:
                cout << "Invalid choice. Please select a number from 1 to 9.\n";
        }
    }

    library.saveAll();
    return 0;
}
