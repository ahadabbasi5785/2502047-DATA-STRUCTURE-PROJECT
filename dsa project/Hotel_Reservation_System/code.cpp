#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <iomanip>
#include <sstream>
using namespace std;

/*
  HOTEL RESERVATION SYSTEM
  Dev-C++ compatible: C++98

  Existing project structure and required data structures are retained:
  - Linked lists: rooms, customers, reservations, bills
  - Queue (FIFO): waiting list
  - Stack (LIFO): cancelled reservations
  - Binary Search Tree: room-number searching
  - Bubble Sort: room sorting
  - Text files: permanent storage and history

  Date format: YYYY-MM-DD
*/

struct Room {
    int number, floor;
    long price;
    string type, status; // status is Available or Maintenance
};

struct Customer {
    int id;
    string name, fatherName, email, cnic, phone, address;
    bool active;
};

struct Reservation {
    int id, customerId, roomNumber, guests, nights;
    long pricePerNight;
    string roomType, checkIn, checkOut, status;
};

struct Bill {
    int id, reservationId, customerId, roomNumber, nights;
    long pricePerNight, roomCharges, extras, discount, total;
    string roomType, customerName, paymentStatus;
};

struct WaitItem {
    int customerId, guests;
    string type, checkIn, checkOut;
};

struct RoomNode { Room data; RoomNode *next; };
struct CustomerNode { Customer data; CustomerNode *next; };
struct ReservationNode { Reservation data; ReservationNode *next; };
struct BillNode { Bill data; BillNode *next; };
struct WaitNode { WaitItem data; WaitNode *next; };
struct CancelNode { Reservation data; CancelNode *next; };
struct TreeNode { int number; TreeNode *left, *right; };

// Separate-chaining hash table nodes for fast ID-based lookup.
struct CustomerHashNode { int key; CustomerNode *value; CustomerHashNode *next; };
struct ReservationHashNode { int key; ReservationNode *value; ReservationHashNode *next; };

class HotelSystem {
private:
    RoomNode *rooms;
    CustomerNode *customers;
    ReservationNode *reservations;
    BillNode *bills;
    WaitNode *qFront, *qRear;
    CancelNode *cancelTop;
    int nextCustomerId, nextBookingId, nextBillId;
    int lastSortMode; // 1 = low-to-high, 2 = high-to-low

    // Hash indexes: ID -> linked-list record (101 buckets, chaining).
    static const int HASH_SIZE = 101;
    CustomerHashNode *customerHash[HASH_SIZE];
    ReservationHashNode *reservationHash[HASH_SIZE];

    string clean(string s) {
        for (unsigned int i = 0; i < s.length(); ++i) {
            if (s[i] == '|') s[i] = '/';
        }
        return s;
    }

    vector<string> split(const string &line) {
        vector<string> fields;
        string part;
        stringstream ss(line);
        while (getline(ss, part, '|')) fields.push_back(part);
        return fields;
    }

    void pauseScreen() {
        cout << "\nPress ENTER to continue...";
        cin.get();
    }

    int readInt(string prompt) {
        string line;
        while (true) {
            cout << prompt;
            getline(cin, line);
            stringstream ss(line);
            int x;
            if (ss >> x) {
                ss >> ws;
                if (ss.eof()) return x;
            }
            cout << "Invalid number. Please enter digits only.\n";
        }
    }

    long readLong(string prompt) {
        string line;
        while (true) {
            cout << prompt;
            getline(cin, line);
            stringstream ss(line);
            long x;
            if (ss >> x) {
                ss >> ws;
                if (ss.eof()) return x;
            }
            cout << "Invalid amount. Please enter a number.\n";
        }
    }

    string readText(string prompt) {
        string s;
        while (true) {
            cout << prompt;
            getline(cin, s);
            s = clean(s);
            if (s.find_first_not_of(" \t\r\n") != string::npos) return s;
            cout << "This field cannot be empty. Try again.\n";
        }
    }

    bool allDigits(string s) {
        if (s.empty()) return false;
        for (unsigned int i = 0; i < s.length(); ++i)
            if (s[i] < '0' || s[i] > '9') return false;
        return true;
    }

    bool validEmail(string email) {
        return email.find('@') != string::npos &&
               email.length() >= 5 &&
               email.substr(email.length() - 4) == ".com";
    }

    bool validCNIC(string cnic) {
        return cnic.length() == 13 && allDigits(cnic);
    }

    bool validPhone(string phone) {
        return phone.length() == 11 && allDigits(phone);
    }

    string readEmail(string prompt) {
        while (true) {
            string s = readText(prompt);
            if (validEmail(s)) return s;
            cout << "Invalid email. It must contain @ and end with .com.\n";
        }
    }

    string readCNIC(string prompt) {
        while (true) {
            string s = readText(prompt);
            if (validCNIC(s)) return s;
            cout << "Invalid CNIC. Enter exactly 13 digits without dashes.\n";
        }
    }

    string readPhone(string prompt) {
        while (true) {
            string s = readText(prompt);
            if (validPhone(s)) return s;
            cout << "Invalid phone number. Enter exactly 11 digits.\n";
        }
    }

    long dateSerial(string d) {
        int y = atoi(d.substr(0, 4).c_str());
        int m = atoi(d.substr(5, 2).c_str());
        int day = atoi(d.substr(8, 2).c_str());
        if (m <= 2) { y--; m += 12; }
        long era = y / 400;
        long yoe = y - era * 400;
        long doy = (153 * (m - 3) + 2) / 5 + day - 1;
        long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe;
    }

    bool validDate(string d) {
        if (d.length() != 10 || d[4] != '-' || d[7] != '-') return false;
        for (int i = 0; i < 10; ++i) {
            if (i != 4 && i != 7 && (d[i] < '0' || d[i] > '9')) return false;
        }
        int year = atoi(d.substr(0, 4).c_str());
        int month = atoi(d.substr(5, 2).c_str());
        int day = atoi(d.substr(8, 2).c_str());
        if (year < 1900 || month < 1 || month > 12) return false;
        int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0));
        if (leap) days[1] = 29;
        return day >= 1 && day <= days[month - 1];
    }

    bool dateRangeOK(string a, string b) {
        return validDate(a) && validDate(b) && a < b;
    }

    int nightsBetween(string a, string b) {
        return (int)(dateSerial(b) - dateSerial(a));
    }

    string roomType(int choice) {
        if (choice == 1) return "Standard";
        if (choice == 2) return "Deluxe";
        if (choice == 3) return "Executive";
        if (choice == 4) return "Suite";
        if (choice == 5) return "Presidential";
        return "";
    }

    void printRoomTypes() {
        cout << "1. Standard\n2. Deluxe\n3. Executive\n4. Suite\n5. Presidential\n";
    }

    RoomNode* findRoomNode(int number) {
        RoomNode *p = rooms;
        while (p) {
            if (p->data.number == number) return p;
            p = p->next;
        }
        return NULL;
    }

    int hashIndex(int key) {
        if (key < 0) key = -key;
        return key % HASH_SIZE;
    }

    void insertCustomerHash(CustomerNode *record) {
        if (!record) return;
        int index = hashIndex(record->data.id);
        CustomerHashNode *p = customerHash[index];
        while (p) {
            if (p->key == record->data.id) { p->value = record; return; }
            p = p->next;
        }
        CustomerHashNode *n = new CustomerHashNode;
        n->key = record->data.id; n->value = record;
        n->next = customerHash[index]; customerHash[index] = n;
    }

    void insertReservationHash(ReservationNode *record) {
        if (!record) return;
        int index = hashIndex(record->data.id);
        ReservationHashNode *p = reservationHash[index];
        while (p) {
            if (p->key == record->data.id) { p->value = record; return; }
            p = p->next;
        }
        ReservationHashNode *n = new ReservationHashNode;
        n->key = record->data.id; n->value = record;
        n->next = reservationHash[index]; reservationHash[index] = n;
    }

    CustomerNode* findCustomerAny(int id) {
        CustomerHashNode *p = customerHash[hashIndex(id)];
        while (p) {
            if (p->key == id) return p->value;
            p = p->next;
        }
        return NULL;
    }

    CustomerNode* findCustomerNode(int id) {
        CustomerNode *p = findCustomerAny(id);
        if (p && p->data.active) return p;
        return NULL;
    }

    ReservationNode* findReservationNode(int id) {
        ReservationHashNode *p = reservationHash[hashIndex(id)];
        while (p) {
            if (p->key == id) return p->value;
            p = p->next;
        }
        return NULL;
    }

    BillNode* findBillNode(int id) {
        BillNode *p = bills;
        while (p) {
            if (p->data.id == id) return p;
            p = p->next;
        }
        return NULL;
    }

    BillNode* findBillByBooking(int bookingId) {
        BillNode *p = bills;
        while (p) {
            if (p->data.reservationId == bookingId) return p;
            p = p->next;
        }
        return NULL;
    }

    string customerName(int id) {
        CustomerNode *p = findCustomerAny(id);
        if (p) return p->data.name;
        return "Customer record unavailable";
    }

    bool overlaps(int room, string inDate, string outDate, int ignoreId) {
        ReservationNode *p = reservations;
        while (p) {
            Reservation r = p->data;
            if (r.roomNumber == room && r.id != ignoreId &&
                (r.status == "Active" || r.status == "Completed") &&
                inDate < r.checkOut && outDate > r.checkIn) return true;
            p = p->next;
        }
        return false;
    }

    bool roomAvailable(Room room, string inDate, string outDate, int ignoreId) {
        if (room.status != "Available") return false;
        return !overlaps(room.number, inDate, outDate, ignoreId);
    }

    void showRoom(Room r) {
        cout << left << setw(10) << r.number
             << setw(23) << r.type
             << right << setw(12) << r.price
             << setw(9) << r.floor
             << "   " << r.status << "\n";
    }

    void roomTableHeading() {
        cout << left << setw(10) << "Room No."
             << setw(23) << "Room Type"
             << right << setw(12) << "Price"
             << setw(9) << "Floor" << "   Status\n";
        cout << string(70, '-') << "\n";
    }

    void saveRooms() {
        ofstream f("rooms.txt");
        RoomNode *p = rooms;
        while (p) {
            Room r = p->data;
            f << r.number << "|" << r.type << "|" << r.price << "|"
              << r.floor << "|" << r.status << "\n";
            p = p->next;
        }
        f.close();
    }

    void saveCustomers() {
        ofstream f("customers.txt");
        CustomerNode *p = customers;
        while (p) {
            Customer c = p->data;
            f << c.id << "|" << c.name << "|" << c.fatherName << "|"
              << c.email << "|" << c.cnic << "|" << c.phone << "|"
              << c.address << "|" << (c.active ? 1 : 0) << "\n";
            p = p->next;
        }
        f.close();
    }

    void saveReservations() {
        ofstream f("reservations.txt");
        ReservationNode *p = reservations;
        while (p) {
            Reservation r = p->data;
            f << r.id << "|" << r.customerId << "|" << r.roomNumber << "|"
              << r.roomType << "|" << r.pricePerNight << "|" << r.checkIn << "|"
              << r.checkOut << "|" << r.guests << "|" << r.nights << "|"
              << r.status << "\n";
            p = p->next;
        }
        f.close();
    }

    void saveBills() {
        ofstream f("bills.txt");
        BillNode *p = bills;
        while (p) {
            Bill b = p->data;
            f << b.id << "|" << b.reservationId << "|" << b.customerId << "|"
              << b.roomNumber << "|" << b.roomType << "|" << b.pricePerNight << "|"
              << b.nights << "|" << b.roomCharges << "|" << b.extras << "|"
              << b.discount << "|" << b.total << "|" << b.customerName << "|"
              << b.paymentStatus << "\n";
            p = p->next;
        }
        f.close();
    }

    void saveWaiting() {
        ofstream f("waitinglist.txt");
        WaitNode *p = qFront;
        while (p) {
            WaitItem w = p->data;
            f << w.customerId << "|" << w.guests << "|" << w.type << "|"
              << w.checkIn << "|" << w.checkOut << "\n";
            p = p->next;
        }
        f.close();
    }

    void appendCancelled(Reservation r) {
        ofstream f("cancelled.txt", ios::app);
        f << r.id << "|" << r.customerId << "|" << r.roomNumber << "|"
          << r.roomType << "|" << r.pricePerNight << "|" << r.checkIn << "|"
          << r.checkOut << "|" << r.guests << "|" << r.nights << "|"
          << r.status << "\n";
        f.close();
    }

    void pushCancelled(Reservation r) {
        CancelNode *n = new CancelNode;
        n->data = r;
        n->next = cancelTop;
        cancelTop = n;
    }

    void enqueue(WaitItem w) {
        WaitNode *n = new WaitNode;
        n->data = w;
        n->next = NULL;
        if (!qRear) qFront = qRear = n;
        else { qRear->next = n; qRear = n; }
        saveWaiting();
    }

    bool dequeue(WaitItem &w) {
        if (!qFront) return false;
        WaitNode *p = qFront;
        w = p->data;
        qFront = qFront->next;
        if (!qFront) qRear = NULL;
        delete p;
        saveWaiting();
        return true;
    }

    void loadRooms() {
        // Fixed hotel inventory: exactly two rooms in each of five categories.
        // Room numbers: 101-102 Standard, 201-202 Deluxe,
        // 301-302 Executive, 401-402 Suite, 501-502 Presidential.
        const int roomNumbers[10] = {
            101, 102, 201, 202, 301, 302, 401, 402, 501, 502
        };
        const int floors[10] = {1, 1, 2, 2, 3, 3, 4, 4, 5, 5};
        const char *types[10] = {
            "Standard", "Standard", "Deluxe", "Deluxe",
            "Executive", "Executive", "Suite", "Suite",
            "Presidential", "Presidential"
        };
        const long prices[10] = {
            15000, 15000, 25000, 25000, 35000, 35000,
            75000, 75000, 125000, 125000
        };

        for (int i = 0; i < 10; ++i) {
            Room r;
            r.number = roomNumbers[i];
            r.type = types[i];
            r.price = prices[i];
            r.floor = floors[i];
            r.status = "Available";
            RoomNode *n = new RoomNode;
            n->data = r;
            n->next = rooms;
            rooms = n;
        }

        // Read only maintenance status from an older rooms.txt file.
        // Old room types/prices/numbers are deliberately ignored so the
        // fixed inventory and new prices cannot be overwritten.
        ifstream f("rooms.txt");
        string line;
        while (getline(f, line)) {
            vector<string> v = split(line);
            if (v.size() < 5) continue;
            int number = atoi(v[0].c_str());
            RoomNode *p = findRoomNode(number);
            if (p && v[4] == "Maintenance")
                p->data.status = "Maintenance";
        }
        f.close();
        saveRooms();
    }

    void loadCustomers() {
        ifstream f("customers.txt");
        string line;
        while (getline(f, line)) {
            vector<string> v = split(line);
            if (v.size() < 6) continue;
            Customer c;
            c.id = atoi(v[0].c_str());
            c.name = v[1];
            if (v.size() >= 8) {
                c.fatherName = v[2]; c.email = v[3]; c.cnic = v[4];
                c.phone = v[5]; c.address = v[6]; c.active = (v[7] == "1");
            } else {
                // Compatibility with the earlier project file format.
                c.fatherName = "Not provided"; c.phone = v[2];
                c.email = v[3]; c.cnic = "Not provided";
                c.address = v[4]; c.active = (v[5] == "1");
            }
            if (c.id > 0 && !findCustomerAny(c.id)) {
                CustomerNode *n = new CustomerNode;
                n->data = c; n->next = customers; customers = n;
                insertCustomerHash(n);
                if (c.id >= nextCustomerId) nextCustomerId = c.id + 1;
            }
        }
        f.close();
    }

    void loadReservations() {
        ifstream f("reservations.txt");
        string line;
        while (getline(f, line)) {
            vector<string> v = split(line);
            if (v.size() < 8) continue;
            Reservation r;
            r.id = atoi(v[0].c_str());
            r.customerId = atoi(v[1].c_str());
            r.roomNumber = atoi(v[2].c_str());
            if (v.size() >= 10) {
                r.roomType = v[3]; r.pricePerNight = atol(v[4].c_str());
                r.checkIn = v[5]; r.checkOut = v[6];
                r.guests = atoi(v[7].c_str()); r.nights = atoi(v[8].c_str());
                r.status = v[9];
            } else {
                r.checkIn = v[3]; r.checkOut = v[4];
                r.guests = atoi(v[5].c_str()); r.nights = atoi(v[6].c_str());
                r.status = v[7];
                RoomNode *room = findRoomNode(r.roomNumber);
                r.roomType = room ? room->data.type : "Unknown";
                r.pricePerNight = room ? room->data.price : 0;
            }
            if (r.id > 0 && !findReservationNode(r.id)) {
                ReservationNode *n = new ReservationNode;
                n->data = r; n->next = reservations; reservations = n;
                insertReservationHash(n);
            }
            if (r.id >= nextBookingId) nextBookingId = r.id + 1;
        }
        f.close();
    }

    void loadBills() {
        ifstream f("bills.txt");
        string line;
        while (getline(f, line)) {
            vector<string> v = split(line);
            if (v.size() < 11) continue;
            Bill b;
            b.id = atoi(v[0].c_str());
            b.reservationId = atoi(v[1].c_str());
            b.customerId = atoi(v[2].c_str());
            b.roomNumber = atoi(v[3].c_str());
            if (v.size() >= 13) {
                b.roomType = v[4]; b.pricePerNight = atol(v[5].c_str());
                b.nights = atoi(v[6].c_str()); b.roomCharges = atol(v[7].c_str());
                b.extras = atol(v[8].c_str()); b.discount = atol(v[9].c_str());
                b.total = atol(v[10].c_str()); b.customerName = v[11];
                b.paymentStatus = v[12];
            } else {
                // Compatibility with older bills.txt records.
                b.nights = atoi(v[4].c_str()); b.roomCharges = atol(v[5].c_str());
                b.extras = atol(v[6].c_str()); b.discount = atol(v[7].c_str());
                b.total = atol(v[8].c_str()); b.customerName = v[9];
                b.paymentStatus = v[10];
                b.pricePerNight = b.nights > 0 ? b.roomCharges / b.nights : 0;
                RoomNode *room = findRoomNode(b.roomNumber);
                b.roomType = room ? room->data.type : "Unknown";
            }
            if (b.id > 0 && !findBillNode(b.id)) {
                BillNode *n = new BillNode;
                n->data = b; n->next = bills; bills = n;
            }
            if (b.id >= nextBillId) nextBillId = b.id + 1;
        }
        f.close();
    }

    void loadWaiting() {
        ifstream f("waitinglist.txt");
        string line;
        while (getline(f, line)) {
            vector<string> v = split(line);
            if (v.size() < 5) continue;
            WaitItem w;
            w.customerId = atoi(v[0].c_str()); w.guests = atoi(v[1].c_str());
            w.type = v[2];
            if (w.type == "Presidential") w.type = "Presidential Suite";
            w.checkIn = v[3]; w.checkOut = v[4];
            // Direct insertion avoids rewriting waitinglist.txt while reading it.
            WaitNode *n = new WaitNode;
            n->data = w; n->next = NULL;
            if (!qRear) qFront = qRear = n;
            else { qRear->next = n; qRear = n; }
        }
        f.close();
    }

    Reservation parseCancelledLine(string line, bool &ok) {
        vector<string> v = split(line);
        Reservation r; ok = false;
        if (v.size() < 8) return r;
        r.id = atoi(v[0].c_str()); r.customerId = atoi(v[1].c_str());
        r.roomNumber = atoi(v[2].c_str());
        if (v.size() >= 10) {
            r.roomType = v[3]; r.pricePerNight = atol(v[4].c_str());
            r.checkIn = v[5]; r.checkOut = v[6]; r.guests = atoi(v[7].c_str());
            r.nights = atoi(v[8].c_str()); r.status = v[9];
        } else {
            r.checkIn = v[3]; r.checkOut = v[4]; r.guests = atoi(v[5].c_str());
            r.nights = atoi(v[6].c_str()); r.status = v[7];
            RoomNode *room = findRoomNode(r.roomNumber);
            r.roomType = room ? room->data.type : "Unknown";
            r.pricePerNight = room ? room->data.price : 0;
        }
        ok = (r.id > 0);
        return r;
    }

    void loadCancelledStack() {
        ifstream f("cancelled.txt");
        string line;
        while (getline(f, line)) {
            bool ok;
            Reservation r = parseCancelledLine(line, ok);
            if (!ok) continue;
            pushCancelled(r);
            if (r.id >= nextBookingId) nextBookingId = r.id + 1;
            // If a cancelled booking is missing from reservations.txt, restore it
            // to the main history list without creating a duplicate.
            if (!findReservationNode(r.id)) {
                r.status = "Cancelled";
                ReservationNode *n = new ReservationNode;
                n->data = r; n->next = reservations; reservations = n;
                insertReservationHash(n);
            }
        }
        f.close();
    }

    void buildTreeInsert(TreeNode *&root, int number) {
        if (!root) {
            root = new TreeNode; root->number = number;
            root->left = root->right = NULL;
        } else if (number < root->number) buildTreeInsert(root->left, number);
        else if (number > root->number) buildTreeInsert(root->right, number);
    }

    TreeNode* buildTree() {
        TreeNode *root = NULL;
        RoomNode *p = rooms;
        while (p) { buildTreeInsert(root, p->data.number); p = p->next; }
        return root;
    }

    Room* treeSearch(TreeNode *root, int number) {
        if (!root) return NULL;
        if (root->number == number) {
            RoomNode *p = findRoomNode(number);
            return p ? &(p->data) : NULL;
        }
        if (number < root->number) return treeSearch(root->left, number);
        return treeSearch(root->right, number);
    }

    void deleteTree(TreeNode *root) {
        if (!root) return;
        deleteTree(root->left);
        deleteTree(root->right);
        delete root;
    }

    void tryAllocateWaiting() {
        if (!qFront) {
            cout << "Waiting list is empty.\n";
            return;
        }
        WaitItem w = qFront->data;
        if (!findCustomerNode(w.customerId)) {
            cout << "The first waiting customer is inactive or missing. Remove that entry first.\n";
            return;
        }
        RoomNode *p = rooms;
        while (p) {
            if (p->data.type == w.type && roomAvailable(p->data, w.checkIn, w.checkOut, -1)) {
                Reservation r;
                r.id = nextBookingId++; r.customerId = w.customerId;
                r.roomNumber = p->data.number; r.roomType = p->data.type;
                r.pricePerNight = p->data.price; r.checkIn = w.checkIn;
                r.checkOut = w.checkOut; r.guests = w.guests;
                r.nights = nightsBetween(w.checkIn, w.checkOut); r.status = "Active";
                ReservationNode *n = new ReservationNode;
                n->data = r; n->next = reservations; reservations = n;
                insertReservationHash(n);
                saveReservations();
                WaitItem removed; dequeue(removed);
                cout << "Room " << r.roomNumber << " allocated to "
                     << customerName(r.customerId) << ". Booking ID: " << r.id << "\n";
                return;
            }
            p = p->next;
        }
        cout << "No matching room is available for the first waiting customer yet.\n";
    }

    void printReservationRow(Reservation r) {
        cout << left << setw(12) << r.id
             << setw(21) << customerName(r.customerId)
             << setw(9) << r.roomNumber
             << setw(21) << r.roomType
             << setw(13) << r.checkIn
             << setw(13) << r.checkOut
             << r.status << "\n";
    }

    void reservationTableHeading() {
        cout << left << setw(12) << "Booking ID"
             << setw(21) << "Customer"
             << setw(9) << "Room"
             << setw(21) << "Room Type"
             << setw(13) << "Check-in"
             << setw(13) << "Check-out"
             << "Status\n";
        cout << string(105, '-') << "\n";
    }

    void displayReservationsByStatus(string status) {
        ReservationNode *p = reservations;
        bool any = false;
        reservationTableHeading();
        while (p) {
            if (status == "All" || p->data.status == status) {
                printReservationRow(p->data); any = true;
            }
            p = p->next;
        }
        if (!any) cout << "No matching reservations found.\n";
    }

    void roomInventorySummary() {
        int total = 0, categoryCount[5] = {0,0,0,0,0}, availableCount[5] = {0,0,0,0,0};
        // Names shown on screen. The stored room type for the last category is "Presidential".
        string categories[5] = {"Standard", "Deluxe", "Executive", "Suite", "Presidential Suite"};
        string storedTypes[5] = {"Standard", "Deluxe", "Executive", "Suite", "Presidential"};
        long minPrice[5] = {0,0,0,0,0}, maxPrice[5] = {0,0,0,0,0};
        RoomNode *p = rooms;
        while (p) {
            total++;
            for (int i = 0; i < 5; ++i) {
                if (p->data.type == storedTypes[i]) {
                    categoryCount[i]++;
                    if (p->data.status == "Available") availableCount[i]++;
                    if (minPrice[i] == 0 || p->data.price < minPrice[i]) minPrice[i] = p->data.price;
                    if (p->data.price > maxPrice[i]) maxPrice[i] = p->data.price;
                }
            }
            p = p->next;
        }
        cout << "\n========== HOTEL ROOM INVENTORY ==========\n";
        cout << "Total rooms in hotel: " << total << "\n\n";
        cout << left << setw(23) << "Room Category" << setw(8) << "Total" << setw(11) << "Available"
             << setw(18) << "Lowest Price" << "Highest Price\n";
        cout << string(78, '-') << "\n";
        for (int i = 0; i < 5; ++i) {
            cout << left << setw(23) << categories[i] << setw(8) << categoryCount[i]
                 << setw(11) << availableCount[i];
            if (categoryCount[i] == 0) cout << setw(18) << "N/A" << "N/A\n";
            else cout << "Rs." << setw(15) << minPrice[i] << "Rs." << maxPrice[i] << "\n";
        }
        cout << "(Available = rooms not under maintenance. Booked dates are checked below.)\n";
        cout << "\nRoom details and category prices:\n";
        roomTableHeading();
        p = rooms;
        while (p) { showRoom(p->data); p = p->next; }
        string date = readText("Enter date (YYYY-MM-DD) to count available/occupied rooms: ");
        if (!validDate(date)) { cout << "Invalid date. Inventory totals above are still valid.\n"; return; }
        int available = 0, occupied = 0, maintenance = 0;
        string nextDate = date;
        // A one-day availability check uses [date, date + 1 day).
        long serial = dateSerial(date) + 1;
        // Convert serial back by trying the next calendar date with a small helper.
        int y = atoi(date.substr(0,4).c_str());
        int m = atoi(date.substr(5,2).c_str());
        int d = atoi(date.substr(8,2).c_str()) + 1;
        int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (y%400==0 || (y%4==0 && y%100!=0)); if (leap) mdays[1] = 29;
        if (d > mdays[m-1]) { d = 1; m++; if (m > 12) { m = 1; y++; } }
        ostringstream ds; ds << setw(4) << setfill('0') << y << "-" << setw(2) << m << "-" << setw(2) << d;
        nextDate = ds.str();
        (void)serial;
        p = rooms;
        while (p) {
            if (p->data.status == "Maintenance") maintenance++;
            else if (overlaps(p->data.number, date, nextDate, -1)) occupied++;
            else available++;
            p = p->next;
        }
        cout << "\nAvailability on " << date << ":\nAvailable: " << available
             << "\nOccupied/booked: " << occupied << "\nMaintenance: " << maintenance << "\n";
    }

    void roomManagement() {
        int ch;
        do {
            cout << "\n--- ROOM MANAGEMENT ---\n"
                 << "1. Display All 10 Rooms\n"
                 << "2. Search Room by Number\n"
                 << "3. Change Room Availability / Maintenance Status\n"
                 << "4. View Inventory Summary\n"
                 << "0. Back\n";
            ch = readInt("Choice: ");

            if (ch == 1) {
                roomTableHeading();
                RoomNode *p = rooms;
                while (p) {
                    showRoom(p->data);
                    p = p->next;
                }
            } else if (ch == 2) {
                int no = readInt("Enter room number: ");
                TreeNode *root = buildTree();
                Room *r = treeSearch(root, no);
                if (r) {
                    cout << "Room found:\n";
                    roomTableHeading();
                    showRoom(*r);
                } else {
                    cout << "Room " << no << " does not exist.\n";
                }
                deleteTree(root);
            } else if (ch == 3) {
                int no = readInt("Enter room number: ");
                RoomNode *p = findRoomNode(no);
                if (!p) {
                    cout << "Room does not exist. Valid room numbers are 101-102, "
                         << "201-202, 301-302, 401-402 and 501-502.\n";
                } else {
                    cout << "1. Available\n2. Maintenance (Unavailable)\n";
                    int st = readInt("Select new status: ");
                    if (st == 1 || st == 2) {
                        p->data.status = (st == 1 ? "Available" : "Maintenance");
                        saveRooms();
                        cout << "Room status updated successfully.\n";
                        if (st == 1 && qFront) tryAllocateWaiting();
                    } else {
                        cout << "Invalid status. No changes made.\n";
                    }
                }
            } else if (ch == 4) {
                roomInventorySummary();
            } else if (ch != 0) {
                cout << "Invalid option.\n";
            }
        } while (ch != 0);
    }

    void registerCustomer() {
        Customer c;
        c.id = nextCustomerId;
        cout << "New Customer ID (automatically generated): " << c.id << "\n";
        c.name = readText("Full Name: ");
        c.fatherName = readText("Father's Name: ");
        c.email = readEmail("Email Address: ");
        c.cnic = readCNIC("CNIC (13 digits, no dashes): ");
        CustomerNode *p = customers;
        while (p) {
            if (p->data.cnic == c.cnic) { cout << "This CNIC is already registered.\n"; return; }
            p = p->next;
        }
        c.phone = readPhone("Phone Number (11 digits): ");
        c.address = readText("Permanent Address: ");
        c.active = true;
        CustomerNode *n = new CustomerNode; n->data = c; n->next = customers; customers = n;
        insertCustomerHash(n);
        nextCustomerId++;
        saveCustomers();
        cout << "Customer registered successfully. Customer ID: " << c.id << "\n";
    }

    void displayCustomer(Customer c) {
        cout << "\nCustomer ID: " << c.id
             << "\nFull Name: " << c.name
             << "\nFather's Name: " << c.fatherName
             << "\nEmail: " << c.email
             << "\nCNIC: " << c.cnic
             << "\nPhone: " << c.phone
             << "\nPermanent Address: " << c.address
             << "\nStatus: " << (c.active ? "Active" : "Deactivated") << "\n";
    }

    void customerManagement() {
        int ch;
        do {
            cout << "\n--- CUSTOMER MANAGEMENT ---\n"
                 << "1. Register Customer\n2. Update Customer\n3. Remove/Deactivate Customer\n"
                 << "4. Search Customer by ID\n5. Display All Customers\n"
                 << "6. View Customer Booking History\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) registerCustomer();
            else if (ch == 2) {
                int id = readInt("Customer ID: "); CustomerNode *p = findCustomerNode(id);
                if (!p) cout << "Active customer not found.\n";
                else {
                    p->data.name = readText("New Full Name: ");
                    p->data.fatherName = readText("New Father's Name: ");
                    p->data.email = readEmail("New Email: ");
                    string cnic = readCNIC("New CNIC (13 digits): ");
                    bool duplicate = false; CustomerNode *q = customers;
                    while (q) { if (q != p && q->data.cnic == cnic) duplicate = true; q = q->next; }
                    if (duplicate) cout << "That CNIC belongs to another customer. CNIC was not changed.\n";
                    else p->data.cnic = cnic;
                    p->data.phone = readPhone("New Phone (11 digits): ");
                    p->data.address = readText("New Permanent Address: ");
                    saveCustomers(); cout << "Customer information updated.\n";
                }
            } else if (ch == 3) {
                int id = readInt("Customer ID to deactivate: "); CustomerNode *p = findCustomerNode(id);
                if (!p) cout << "Active customer not found.\n";
                else {
                    p->data.active = false; saveCustomers();
                    cout << "Customer deactivated. Previous reservations and bills are preserved.\n";
                }
            } else if (ch == 4) {
                int id = readInt("Customer ID: "); CustomerNode *p = findCustomerAny(id);
                if (p) displayCustomer(p->data); else cout << "Customer not found.\n";
            } else if (ch == 5) {
                CustomerNode *p = customers; bool any = false;
                cout << "\n========== CUSTOMER RECORDS ==========\n";
                while (p) { displayCustomer(p->data); any = true; p = p->next; }
                if (!any) cout << "No customer records found.\n";
            } else if (ch == 6) {
                int id = readInt("Customer ID: ");
                if (!findCustomerAny(id)) { cout << "Customer not found.\n"; continue; }
                cout << "\nBooking history for " << customerName(id) << ":\n";
                reservationTableHeading(); ReservationNode *p = reservations; bool any = false;
                while (p) { if (p->data.customerId == id) { printReservationRow(p->data); any = true; } p = p->next; }
                if (!any) cout << "No booking history.\n";
                BillNode *b = bills;
                cout << "\nRelated bills:\n";
                while (b) { if (b->data.customerId == id) printBillSummary(b->data); b = b->next; }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void bookRoom() {
        Reservation r;
        r.customerId = readInt("Customer ID: ");
        if (!findCustomerNode(r.customerId)) { cout << "Active customer not found. Register the customer first.\n"; return; }
        r.roomNumber = readInt("Room number: ");
        RoomNode *room = findRoomNode(r.roomNumber);
        if (!room) { cout << "Room " << r.roomNumber << " does not exist.\n"; return; }
        r.checkIn = readText("Check-in date (YYYY-MM-DD): ");
        r.checkOut = readText("Check-out date (YYYY-MM-DD): ");
        if (!dateRangeOK(r.checkIn, r.checkOut)) { cout << "Invalid dates. Check-out must be after check-in.\n"; return; }
        r.guests = readInt("Number of guests: ");
        if (r.guests < 1) { cout << "Guest count must be at least 1.\n"; return; }
        if (!roomAvailable(room->data, r.checkIn, r.checkOut, -1)) {
            cout << "Room is unavailable for those dates (already booked or under maintenance).\n";
            int add = readInt("Add this customer to the waiting list? (1 Yes, 0 No): ");
            if (add == 1) {
                WaitItem w; w.customerId = r.customerId; w.guests = r.guests;
                w.type = room->data.type; w.checkIn = r.checkIn; w.checkOut = r.checkOut;
                enqueue(w); cout << "Customer added to waiting list.\n";
            }
            return;
        }
        r.id = nextBookingId++;
        r.roomType = room->data.type; r.pricePerNight = room->data.price;
        r.nights = nightsBetween(r.checkIn, r.checkOut); r.status = "Active";
        ReservationNode *n = new ReservationNode; n->data = r; n->next = reservations; reservations = n;
        insertReservationHash(n);
        saveReservations();
        cout << "\nBOOKING SUCCESSFUL\nBooking ID: " << r.id
             << "\nCustomer: " << customerName(r.customerId)
             << "\nRoom: " << r.roomNumber << " (" << r.roomType << ")"
             << "\nNights: " << r.nights << "\nPrice per night: Rs." << r.pricePerNight
             << "\nEstimated room charges: Rs." << r.pricePerNight * r.nights << "\n";
    }

    void viewBooking(int id) {
        ReservationNode *p = findReservationNode(id);
        if (!p) { cout << "Booking ID not found.\n"; return; }
        Reservation r = p->data;
        cout << "\n========== BOOKING DETAILS ==========\n"
             << "Booking ID: " << r.id
             << "\nCustomer ID: " << r.customerId
             << "\nCustomer Name: " << customerName(r.customerId)
             << "\nRoom Number: " << r.roomNumber
             << "\nRoom Type: " << r.roomType
             << "\nCheck-in: " << r.checkIn
             << "\nCheck-out: " << r.checkOut
             << "\nGuests: " << r.guests
             << "\nNights: " << r.nights
             << "\nPrice per night at booking: Rs." << r.pricePerNight
             << "\nBooking Status: " << r.status << "\n";
    }

    void modifyReservation() {
        int id = readInt("Booking ID to modify: ");
        ReservationNode *p = findReservationNode(id);
        if (!p || p->data.status != "Active") { cout << "Active booking not found.\n"; return; }
        Reservation updated = p->data;
        cout << "Current room number: " << updated.roomNumber << "\n";
        int newRoom = readInt("New room number (enter 0 to keep current room): ");
        if (newRoom != 0) updated.roomNumber = newRoom;
        RoomNode *room = findRoomNode(updated.roomNumber);
        if (!room) { cout << "Selected room does not exist. No changes made.\n"; return; }
        string a = readText("New check-in date (YYYY-MM-DD): ");
        string b = readText("New check-out date (YYYY-MM-DD): ");
        if (!dateRangeOK(a, b)) { cout << "Invalid date range. No changes made.\n"; return; }
        int guests = readInt("New number of guests: ");
        if (guests < 1) { cout << "Guest count must be at least 1. No changes made.\n"; return; }
        if (!roomAvailable(room->data, a, b, id)) { cout << "Selected room is not available for those dates. No changes made.\n"; return; }
        updated.roomNumber = room->data.number; updated.roomType = room->data.type;
        updated.pricePerNight = room->data.price; updated.checkIn = a; updated.checkOut = b;
        updated.guests = guests; updated.nights = nightsBetween(a, b);
        p->data = updated; saveReservations();
        cout << "Reservation updated successfully. New nights: " << updated.nights << "\n";
    }

    void reservationMenu() {
        int ch;
        do {
            cout << "\n--- ROOM RESERVATION ---\n"
                 << "1. Book a Room\n2. View Booking Details\n3. Modify Reservation\n"
                 << "4. Search Reservation by Booking ID\n5. Display All Reservations\n"
                 << "6. Check Out / Complete Booking\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) bookRoom();
            else if (ch == 2 || ch == 4) viewBooking(readInt("Booking ID: "));
            else if (ch == 3) modifyReservation();
            else if (ch == 5) displayReservationsByStatus("All");
            else if (ch == 6) {
                int id = readInt("Booking ID to check out: "); ReservationNode *p = findReservationNode(id);
                if (!p || p->data.status != "Active") cout << "Active booking not found.\n";
                else { p->data.status = "Completed"; saveReservations(); cout << "Booking marked Completed.\n"; tryAllocateWaiting(); }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void availabilityMenu() {
        int ch;
        do {
            cout << "\n--- ROOM AVAILABILITY ---\n"
                 << "1. Available Rooms for Dates\n2. Occupied/Booked Rooms for Dates\n"
                 << "3. Maintenance Rooms\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 3) {
                RoomNode *p = rooms; bool any = false; roomTableHeading();
                while (p) { if (p->data.status == "Maintenance") { showRoom(p->data); any = true; } p = p->next; }
                if (!any) cout << "No rooms are under maintenance.\n";
            } else if (ch >= 1 && ch <= 2) {
                string a = readText("Check-in date (YYYY-MM-DD): ");
                string b = readText("Check-out date (YYYY-MM-DD): ");
                if (!dateRangeOK(a, b)) { cout << "Invalid date range.\n"; continue; }
                RoomNode *p = rooms; bool any = false; roomTableHeading();
                while (p) {
                    bool busy = !roomAvailable(p->data, a, b, -1);
                    if ((ch == 1 && !busy) ||
                        (ch == 2 && busy && p->data.status != "Maintenance")) {
                        showRoom(p->data); any = true;
                    }
                    p = p->next;
                }
                if (!any) cout << "No matching rooms found.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void removeWaitingCustomer(int customerId) {
        WaitNode *p = qFront, *prev = NULL; bool removed = false;
        while (p) {
            if (p->data.customerId == customerId) {
                WaitNode *del = p;
                if (prev) prev->next = p->next; else qFront = p->next;
                if (qRear == p) qRear = prev;
                p = p->next; delete del; removed = true;
                break;
            } else { prev = p; p = p->next; }
        }
        if (removed) { saveWaiting(); cout << "Customer removed from waiting list.\n"; }
        else cout << "Customer was not found in the waiting list.\n";
    }

    void clearWaitingList() {
        if (!qFront) { cout << "Waiting list is already empty.\n"; return; }
        int confirm = readInt("Are you sure you want to clear the ENTIRE waiting list? (1 Yes, 0 No): ");
        if (confirm != 1) { cout << "Clear operation cancelled.\n"; return; }
        WaitItem w;
        while (dequeue(w)) { }
        cout << "Waiting list cleared.\n";
    }

    void waitingMenu() {
        int ch;
        do {
            cout << "\n--- WAITING LIST (FIFO QUEUE) ---\n"
                 << "1. Add Customer to Waiting List\n2. Display Waiting List\n"
                 << "3. Remove a Specific Customer\n4. Clear Entire Waiting List\n"
                 << "5. Allocate Room to First Customer\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                WaitItem w; w.customerId = readInt("Customer ID: ");
                if (!findCustomerNode(w.customerId)) { cout << "Active customer not found.\n"; continue; }
                printRoomTypes(); w.type = roomType(readInt("Preferred room type: "));
                if (w.type == "") { cout << "Invalid room type.\n"; continue; }
                w.guests = readInt("Number of guests: ");
                w.checkIn = readText("Check-in date (YYYY-MM-DD): ");
                w.checkOut = readText("Check-out date (YYYY-MM-DD): ");
                if (w.guests < 1 || !dateRangeOK(w.checkIn, w.checkOut)) { cout << "Invalid waiting-list details.\n"; continue; }
                enqueue(w); cout << "Customer added to the end of the waiting list.\n";
            } else if (ch == 2) {
                WaitNode *p = qFront; int i = 1;
                cout << "\nWAITING LIST ORDER (FIRST IN, FIRST OUT)\n";
                while (p) {
                    cout << i++ << ". Customer ID: " << p->data.customerId
                         << " | Name: " << customerName(p->data.customerId)
                         << " | Type: " << p->data.type
                         << " | " << p->data.checkIn << " to " << p->data.checkOut << "\n";
                    p = p->next;
                }
                if (i == 1) cout << "Waiting list is empty.\n";
            } else if (ch == 3) removeWaitingCustomer(readInt("Customer ID to remove: "));
            else if (ch == 4) clearWaitingList();
            else if (ch == 5) tryAllocateWaiting();
            else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void cancelMenu() {
        int ch;
        do {
            cout << "\n--- CANCEL RESERVATION (STACK) ---\n"
                 << "1. Cancel Reservation by Booking ID\n2. Display Permanent Cancellation History\n"
                 << "3. View Most Recently Cancelled Booking (Stack Top)\n"
                 << "4. Display Cancellation Stack\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                int id = readInt("Booking ID to cancel: "); ReservationNode *p = findReservationNode(id);
                if (!p || p->data.status != "Active") cout << "Active booking not found.\n";
                else {
                    p->data.status = "Cancelled"; saveReservations();
                    appendCancelled(p->data); pushCancelled(p->data);
                    cout << "Reservation cancelled. History saved permanently.\n";
                    tryAllocateWaiting();
                }
            } else if (ch == 2) {
                ifstream f("cancelled.txt"); string line; bool any = false;
                cout << "\nPERMANENT CANCELLATION HISTORY\n";
                while (getline(f, line)) { cout << line << "\n"; any = true; }
                f.close(); if (!any) cout << "No cancellation records found.\n";
            } else if (ch == 3) {
                if (cancelTop) cout << "Most recent cancellation: Booking " << cancelTop->data.id
                                   << ", Room " << cancelTop->data.roomNumber
                                   << ", Customer " << cancelTop->data.customerId << "\n";
                else cout << "Cancellation stack is empty.\n";
            } else if (ch == 4) {
                CancelNode *p = cancelTop; int i = 1;
                while (p) { cout << i++ << ". Booking " << p->data.id << " | Room " << p->data.roomNumber
                                 << " | Customer " << p->data.customerId << "\n"; p = p->next; }
                if (i == 1) cout << "Cancellation stack is empty.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // Checks one room against the price range and (optionally) the date range.
    // A price of 0 means "no limit". useDates == false means "ignore dates".
    bool roomMatches(Room r, long low, long high, bool useDates, string a, string b) {
        if (low > 0 && r.price < low) return false;
        if (high > 0 && r.price > high) return false;
        if (useDates && !roomAvailable(r, a, b, -1)) return false;
        return true;
    }

    void searchRooms() {
        int ch;
        do {
            cout << "\n--- SEARCH ROOM ---\n"
                 << "1. Search Room (by Room Number / Price Range / Available Dates)\n"
                 << "2. Search by Room Type\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                cout << "Fill the filters you want. Enter 0 to skip a filter.\n";
                int no = readInt("Room number (0 to skip): ");
                long low = readLong("Minimum price (0 to skip): ");
                long high = readLong("Maximum price (0 to skip): ");
                if (low < 0 || high < 0 || (high > 0 && high < low)) { cout << "Invalid price range.\n"; continue; }
                string a = "", b = "";
                bool useDates = false;
                if (readInt("Check available dates? (1 = Yes, 0 = No): ") == 1) {
                    a = readText("Check-in date (YYYY-MM-DD): ");
                    b = readText("Check-out date (YYYY-MM-DD): ");
                    if (!dateRangeOK(a, b)) { cout << "Invalid date range.\n"; continue; }
                    useDates = true;
                }
                bool any = false;
                if (no != 0) {
                    // Room number given: find it quickly with the BST, then apply the other filters.
                    TreeNode *root = buildTree();
                    Room *r = treeSearch(root, no);
                    if (!r) cout << "Room " << no << " does not exist.\n";
                    else if (roomMatches(*r, low, high, useDates, a, b)) { roomTableHeading(); showRoom(*r); any = true; }
                    else cout << "Room " << no << " exists but does not match the other filters.\n";
                    deleteTree(root);
                } else {
                    RoomNode *p = rooms; roomTableHeading();
                    while (p) { if (roomMatches(p->data, low, high, useDates, a, b)) { showRoom(p->data); any = true; } p = p->next; }
                    if (!any) cout << "No rooms match your search.\n";
                }
            } else if (ch == 2) {
                printRoomTypes(); string t = roomType(readInt("Room type: "));
                if (t == "") { cout << "Invalid room type.\n"; continue; }
                RoomNode *p = rooms; bool any = false; roomTableHeading();
                while (p) { if (p->data.type == t) { showRoom(p->data); any = true; } p = p->next; }
                if (!any) cout << "No rooms in this category.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void sortRooms() {
        int ch;
        do {
            cout << "\n--- SORT ROOMS BY PRICE ---\n1. Price: Low to High\n"
                 << "2. Price: High to Low\n3. Display Sorted Room Records\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) lastSortMode = 1;
            else if (ch == 2) lastSortMode = 2;
            else if (ch == 3) { /* display using the most recently selected order */ }
            else if (ch != 0) { cout << "Invalid option.\n"; continue; }

            if (ch >= 1 && ch <= 3) {
                int count = 0; RoomNode *p = rooms;
                while (p) { count++; p = p->next; }
                if (count == 0) { cout << "No rooms to sort.\n"; continue; }
                Room *arr = new Room[count]; p = rooms;
                for (int i = 0; i < count; ++i) { arr[i] = p->data; p = p->next; }
                // Bubble sort by price. The linked-list inventory is not changed.
                for (int i = 0; i < count - 1; ++i) {
                    for (int j = 0; j < count - i - 1; ++j) {
                        bool swapIt = false;
                        if (lastSortMode == 1 && arr[j].price > arr[j+1].price) swapIt = true;
                        if (lastSortMode == 2 && arr[j].price < arr[j+1].price) swapIt = true;
                        if (swapIt) { Room temp = arr[j]; arr[j] = arr[j+1]; arr[j+1] = temp; }
                    }
                }
                cout << "\nSORTED ROOM RECORDS (" << (lastSortMode == 1 ? "LOW TO HIGH" : "HIGH TO LOW") << ")\n";
                roomTableHeading();
                for (int i = 0; i < count; ++i) showRoom(arr[i]);
                delete [] arr;
            }
        } while (ch != 0);
    }

    void printBillSummary(Bill b) {
        cout << "Bill ID: " << b.id << " | Booking ID: " << b.reservationId
             << " | Customer: " << b.customerName << " | Total: Rs." << b.total
             << " | Payment: " << b.paymentStatus << "\n";
    }

    void printReceipt(Bill b) {
        cout << "\n+------------------------------------------------------------+\n";
        cout << "|                 SMARTSTAY HOTEL                            |\n";
        cout << "|                    CUSTOMER BILL                           |\n";
        cout << "+------------------------------------------------------------+\n";
        cout << left << setw(25) << "Bill ID:" << b.id << "\n";
        cout << left << setw(25) << "Booking ID:" << b.reservationId << "\n";
        cout << left << setw(25) << "Customer Name:" << b.customerName << "\n";
        cout << left << setw(25) << "Room Number:" << b.roomNumber << "\n";
        cout << left << setw(25) << "Room Type:" << b.roomType << "\n";
        cout << left << setw(25) << "Price Per Night:" << "Rs. " << b.pricePerNight << "\n";
        cout << left << setw(25) << "Number of Nights:" << b.nights << "\n";
        cout << "--------------------------------------------------------------\n";
        cout << left << setw(42) << "Room Charges:" << right << "Rs. " << b.roomCharges << "\n";
        cout << left << setw(42) << "Extra Services:" << right << "Rs. " << b.extras << "\n";
        cout << left << setw(42) << "Discount:" << right << "Rs. " << b.discount << "\n";
        cout << "--------------------------------------------------------------\n";
        cout << left << setw(42) << "FINAL TOTAL:" << right << "Rs. " << b.total << "\n";
        cout << left << setw(25) << "Payment Status:" << b.paymentStatus << "\n";
        cout << "+------------------------------------------------------------+\n";
    }

    void generateBill() {
        int bookingId = readInt("Booking ID: ");
        ReservationNode *r = findReservationNode(bookingId);
        if (!r || r->data.status == "Cancelled") { cout << "Valid non-cancelled booking not found.\n"; return; }
        if (findBillByBooking(bookingId)) { cout << "A bill already exists for this booking. Search/view the existing bill instead.\n"; return; }
        Bill b;
        b.id = nextBillId++; b.reservationId = bookingId;
        b.customerId = r->data.customerId; b.roomNumber = r->data.roomNumber;
        b.roomType = r->data.roomType; b.pricePerNight = r->data.pricePerNight;
        b.nights = r->data.nights; b.roomCharges = b.pricePerNight * b.nights;
        b.extras = readLong("Total extra services charges (Rs.): ");
        b.discount = readLong("Discount amount (Rs.): ");
        if (b.extras < 0 || b.discount < 0 || b.discount > b.roomCharges + b.extras) {
            cout << "Invalid extra charges or discount. Bill was not generated.\n";
            --nextBillId; return;
        }
        b.total = b.roomCharges + b.extras - b.discount;
        b.customerName = customerName(b.customerId); b.paymentStatus = "Unpaid";
        BillNode *n = new BillNode; n->data = b; n->next = bills; bills = n;
        saveBills(); printReceipt(b);
    }

    void billingMenu() {
        int ch;
        do {
            cout << "\n--- CUSTOMER BILLING ---\n1. Generate Bill\n2. View All Previous Bills\n"
                 << "3. Search Bill (by Booking ID / Customer ID)\n"
                 << "4. Check Payment Status by Bill ID\n5. Mark Bill as Paid\n"
                 << "6. Display Payment History\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) generateBill();
            else if (ch == 2 || ch == 6) {
                BillNode *p = bills; bool any = false;
                cout << "\nBILL / PAYMENT RECORDS\n";
                while (p) {
                    if (ch == 6) {
                        if (p->data.paymentStatus == "Paid") { printBillSummary(p->data); any = true; }
                    } else {
                        printReceipt(p->data);
                        any = true;
                    }
                    p = p->next;
                }
                if (!any) cout << "No matching bill records.\n";
            } else if (ch == 3) {
                cout << "Fill one or both. Enter 0 to skip.\n";
                int bookingId = readInt("Booking ID (0 to skip): ");
                int customerId = readInt("Customer ID (0 to skip): ");
                if (bookingId == 0 && customerId == 0) { cout << "Please enter a Booking ID or a Customer ID.\n"; continue; }
                BillNode *p = bills; bool any = false;
                while (p) {
                    if ((bookingId == 0 || p->data.reservationId == bookingId) &&
                        (customerId == 0 || p->data.customerId == customerId)) {
                        printReceipt(p->data); any = true;
                    }
                    p = p->next;
                }
                if (!any) cout << "No bills found for the given ID(s).\n";
            } else if (ch == 4) {
                int id = readInt("Bill ID: "); BillNode *p = findBillNode(id);
                if (p) cout << "Bill " << id << " payment status: " << p->data.paymentStatus << "\n";
                else cout << "Bill not found.\n";
            } else if (ch == 5) {
                int id = readInt("Bill ID to mark as paid: "); BillNode *p = findBillNode(id);
                if (!p) cout << "Bill not found.\n";
                else if (p->data.paymentStatus == "Paid") cout << "This bill is already marked Paid.\n";
                else { p->data.paymentStatus = "Paid"; saveBills(); cout << "Payment status updated and saved.\n"; }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void allReservationsMenu() {
        int ch;
        do {
            cout << "\n--- DISPLAY ALL RESERVATIONS ---\n1. Active Reservations\n"
                 << "2. Completed Reservations\n3. Cancelled Reservations\n"
                 << "4. All Reservations\n5. Search by Booking ID\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) displayReservationsByStatus("Active");
            else if (ch == 2) displayReservationsByStatus("Completed");
            else if (ch == 3) displayReservationsByStatus("Cancelled");
            else if (ch == 4) displayReservationsByStatus("All");
            else if (ch == 5) viewBooking(readInt("Booking ID: "));
            else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void statistics() {
        int total = 0, available = 0, occupied = 0, maintenance = 0;
        int active = 0, completed = 0, cancelled = 0, customerCount = 0;
        long revenue = 0;
        string date = readText("Enter date for room occupancy (YYYY-MM-DD): ");
        if (!validDate(date)) { cout << "Invalid date.\n"; return; }
        int y = atoi(date.substr(0,4).c_str());
        int m = atoi(date.substr(5,2).c_str());
        int d = atoi(date.substr(8,2).c_str()) + 1;
        int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (y%400==0 || (y%4==0 && y%100!=0)); if (leap) mdays[1] = 29;
        if (d > mdays[m-1]) { d = 1; m++; if (m > 12) { m = 1; y++; } }
        ostringstream ds; ds << setw(4) << setfill('0') << y << "-" << setw(2) << m << "-" << setw(2) << d;
        string nextDate = ds.str();
        RoomNode *r = rooms;
        while (r) {
            total++;
            if (r->data.status == "Maintenance") maintenance++;
            else if (overlaps(r->data.number, date, nextDate, -1)) occupied++;
            else available++;
            r = r->next;
        }
        ReservationNode *p = reservations;
        while (p) {
            if (p->data.status == "Active") active++;
            else if (p->data.status == "Completed") completed++;
            else if (p->data.status == "Cancelled") cancelled++;
            p = p->next;
        }
        CustomerNode *c = customers;
        while (c) { if (c->data.active) customerCount++; c = c->next; }
        BillNode *b = bills;
        while (b) { if (b->data.paymentStatus == "Paid") revenue += b->data.total; b = b->next; }
        cout << "\n========== HOTEL STATISTICS ==========\n"
             << "Occupancy date: " << date
             << "\nTotal rooms: " << total
             << "\nAvailable rooms: " << available
             << "\nOccupied/booked rooms: " << occupied
             << "\nRooms under maintenance: " << maintenance
             << "\nActive customers: " << customerCount
             << "\nActive reservations: " << active
             << "\nCompleted reservations: " << completed
             << "\nCancelled reservations: " << cancelled
             << "\nTotal paid revenue: Rs." << revenue << "\n";
        if (total > 0) cout << "Occupancy rate: " << (occupied * 100.0 / total) << "%\n";
    }

    // Returns the calendar date one day after the given valid date (YYYY-MM-DD).
    string nextDateString(string date) {
        int y = atoi(date.substr(0,4).c_str());
        int m = atoi(date.substr(5,2).c_str());
        int d = atoi(date.substr(8,2).c_str()) + 1;
        int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (y%400==0 || (y%4==0 && y%100!=0)); if (leap) mdays[1] = 29;
        if (d > mdays[m-1]) { d = 1; m++; if (m > 12) { m = 1; y++; } }
        ostringstream ds;
        ds << setw(4) << setfill('0') << y << "-" << setw(2) << m << "-" << setw(2) << d;
        return ds.str();
    }

    // Writes a summary report (customers, rooms, reservations, bills) to a
    // separate text file (summary_report.txt) that opens in Notepad. Each export is appended,
    // so older reports stay in the file.
    void exportSummaryReport() {
        string date = readText("Enter date for room status (YYYY-MM-DD): ");
        if (!validDate(date)) { cout << "Invalid date. Report was not created.\n"; return; }
        string nextDate = nextDateString(date);

        int totalRooms = 0, bookedRooms = 0, availableRooms = 0, maintenanceRooms = 0;
        RoomNode *r = rooms;
        while (r) {
            totalRooms++;
            if (r->data.status == "Maintenance") maintenanceRooms++;
            else if (overlaps(r->data.number, date, nextDate, -1)) bookedRooms++;
            else availableRooms++;
            r = r->next;
        }

        int totalCustomers = 0, activeCustomers = 0;
        CustomerNode *c = customers;
        while (c) { totalCustomers++; if (c->data.active) activeCustomers++; c = c->next; }

        int totalBookings = 0, active = 0, completed = 0, cancelled = 0;
        ReservationNode *p = reservations;
        while (p) {
            totalBookings++;
            if (p->data.status == "Active") active++;
            else if (p->data.status == "Completed") completed++;
            else if (p->data.status == "Cancelled") cancelled++;
            p = p->next;
        }

        int billCount = 0, paidCount = 0, unpaidCount = 0;
        long totalBilled = 0, paidAmount = 0, unpaidAmount = 0;
        BillNode *b = bills;
        while (b) {
            billCount++; totalBilled += b->data.total;
            if (b->data.paymentStatus == "Paid") { paidCount++; paidAmount += b->data.total; }
            else { unpaidCount++; unpaidAmount += b->data.total; }
            b = b->next;
        }

        // Basic file handling: open summary_report.txt (same folder as the code)
        // in append mode so each new report is added at the end of the file.
        ofstream f("summary_report.txt", ios::app);
        if (!f) { cout << "Could not open summary_report.txt for writing.\n"; return; }

        f << "==============================================\n"
          << "        HOTEL SUMMARY REPORT\n"
          << "==============================================\n"
          << "Room status date: " << date << "\n\n"
          << "CUSTOMERS\n"
          << "  Total registered customers : " << totalCustomers << "\n"
          << "  Active customers           : " << activeCustomers << "\n"
          << "  Deactivated customers      : " << (totalCustomers - activeCustomers) << "\n\n"
          << "ROOMS (on " << date << ")\n"
          << "  Total rooms                : " << totalRooms << "\n"
          << "  Booked rooms               : " << bookedRooms << "\n"
          << "  Remaining (available) rooms: " << availableRooms << "\n"
          << "  Rooms under maintenance    : " << maintenanceRooms << "\n\n"
          << "RESERVATIONS\n"
          << "  Total bookings made        : " << totalBookings << "\n"
          << "  Active                     : " << active << "\n"
          << "  Completed                  : " << completed << "\n"
          << "  Cancelled                  : " << cancelled << "\n\n"
          << "BILLS\n"
          << "  Total bills generated      : " << billCount << "\n"
          << "  Total billed amount        : Rs." << totalBilled << "\n"
          << "  Paid bills                 : " << paidCount << " (Rs." << paidAmount << ")\n"
          << "  Unpaid bills               : " << unpaidCount << " (Rs." << unpaidAmount << ")\n"
          << "----------------------------------------------\n\n";
        f.close();
        cout << "Summary report saved in summary_report.txt (open it with Notepad).\n";
    }

    void historicalRecords() {
        int ch;
        do {
            cout << "\n--- FILE HANDLING AND HISTORICAL RECORDS ---\n"
                 << "1. Search Booking History by Customer ID\n2. Search by Booking ID\n"
                 << "3. Search Reservations by Date\n4. View Cancelled Reservation History\n"
                 << "5. View All Bills\n6. View Payment History\n7. Save All Records Now\n"
                 << "8. Export Summary Report to Text File (Notepad)\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                int id = readInt("Customer ID: ");
                if (!findCustomerAny(id)) { cout << "Customer not found.\n"; continue; }
                reservationTableHeading(); ReservationNode *p = reservations; bool any = false;
                while (p) { if (p->data.customerId == id) { printReservationRow(p->data); any = true; } p = p->next; }
                if (!any) cout << "No booking history.\n";
            } else if (ch == 2) viewBooking(readInt("Booking ID: "));
            else if (ch == 3) {
                string date = readText("Date (YYYY-MM-DD): ");
                if (!validDate(date)) { cout << "Invalid date.\n"; continue; }
                reservationTableHeading(); ReservationNode *p = reservations; bool any = false;
                while (p) { if (p->data.checkIn <= date && p->data.checkOut > date) { printReservationRow(p->data); any = true; } p = p->next; }
                if (!any) cout << "No booking covers that date.\n";
            } else if (ch == 4) {
                ifstream f("cancelled.txt"); string line; bool any = false;
                cout << "PERMANENT CANCELLATION FILE\n";
                while (getline(f, line)) { cout << line << "\n"; any = true; }
                f.close(); if (!any) cout << "No cancelled records.\n";
            } else if (ch == 5 || ch == 6) {
                BillNode *p = bills; bool any = false;
                while (p) {
                    if (ch == 5 || p->data.paymentStatus == "Paid") { printBillSummary(p->data); any = true; }
                    p = p->next;
                }
                if (!any) cout << "No matching bill/payment records.\n";
            } else if (ch == 7) {
                saveRooms(); saveCustomers(); saveReservations(); saveBills(); saveWaiting();
                cout << "All records saved successfully.\n";
            } else if (ch == 8) {
                exportSummaryReport();
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // Counts records, used buckets and the longest chain of one hash table.
    // Customer table: whichTable == 1, booking table: whichTable == 2.
    void hashStats(int whichTable, int &records, int &used, int &longest) {
        records = 0; used = 0; longest = 0;
        for (int i = 0; i < HASH_SIZE; ++i) {
            int length = 0;
            if (whichTable == 1) { CustomerHashNode *c = customerHash[i]; while (c) { length++; c = c->next; } }
            else { ReservationHashNode *r = reservationHash[i]; while (r) { length++; r = r->next; } }
            if (length > 0) used++;
            if (length > longest) longest = length;
            records += length;
        }
    }

    void printHashStats(string title, int whichTable) {
        int records, used, longest;
        hashStats(whichTable, records, used, longest);
        cout << "\n" << title << "\n"
             << "  Records stored            : " << records << "\n"
             << "  Buckets in use            : " << used << " of " << HASH_SIZE << "\n"
             << "  Empty buckets             : " << (HASH_SIZE - used) << "\n"
             << "  Collisions                : " << (records - used) << "\n"
             << "  Longest chain in a bucket : " << longest << "\n";
    }

    void hashTableMenu() {
        int ch;
        do {
            cout << "\n--- HASH TABLE INDEX ---\n"
                 << "1. Search by Customer ID / Booking ID (Hash Table)\n"
                 << "2. Display Hash Table Statistics\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                cout << "Fill one or both. Enter 0 to skip.\n";
                int customerId = readInt("Customer ID (0 to skip): ");
                int bookingId = readInt("Booking ID (0 to skip): ");
                if (customerId == 0 && bookingId == 0) { cout << "Please enter a Customer ID or a Booking ID.\n"; continue; }
                if (customerId != 0) {
                    CustomerNode *p = findCustomerAny(customerId);
                    if (p) displayCustomer(p->data);
                    else cout << "Customer ID " << customerId << " not found in hash table.\n";
                }
                if (bookingId != 0) {
                    if (findReservationNode(bookingId)) viewBooking(bookingId);
                    else cout << "Booking ID " << bookingId << " not found in hash table.\n";
                }
            } else if (ch == 2) {
                cout << "\n========== HASH TABLE STATISTICS ==========\n"
                     << "What is a hash table? A fast index for finding records by ID.\n"
                     << "Think of a cupboard with " << HASH_SIZE << " drawers (called buckets).\n"
                     << "Each ID goes into drawer number (ID % " << HASH_SIZE << "), so the\n"
                     << "program opens one drawer instead of checking every record.\n"
                     << "\nTotal buckets (drawers) in each table: " << HASH_SIZE << "\n";
                printHashStats("CUSTOMER TABLE (indexed by Customer ID)", 1);
                printHashStats("BOOKING TABLE (indexed by Booking ID)", 2);
                cout << "\nWhat is a collision?\n"
                     << "  When two different IDs go to the same bucket.\n"
                     << "  Example: IDs 5 and " << (5 + HASH_SIZE) << " both give bucket 5.\n"
                     << "How is it handled? Separate chaining:\n"
                     << "  Both records are kept one after another in a linked list inside\n"
                     << "  that bucket, so no record is lost.\n"
                     << "(Collisions = records - buckets in use. 0 means every record has its own bucket.)\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // Hotel navigation graph: vertex 0 is the lobby; vertices 1-5 are floors.
    // Lobby-to-floor edges represent the elevator; adjacent-floor edges represent stairs.
    void hotelGraphMenu() {
        int graph[6][6] = {{0}};
        for (int floor = 1; floor <= 5; ++floor) graph[0][floor] = graph[floor][0] = 1;
        for (int floor = 1; floor < 5; ++floor)
            graph[floor][floor + 1] = graph[floor + 1][floor] = 1;

        int ch;
        do {
            cout << "\n--- HOTEL FLOOR GRAPH ---\n"
                 << "1. Display Graph Connections\n"
                 << "2. Find Shortest Route (BFS)\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                cout << "\nAdjacency List (Lobby = 0, Floors = 1 to 5)\n";
                for (int i = 0; i <= 5; ++i) {
                    if (i == 0) cout << "Lobby: ";
                    else cout << "Floor " << i << ": ";
                    bool first = true;
                    for (int j = 0; j <= 5; ++j) if (graph[i][j]) {
                        if (!first) cout << ", ";
                        if (j == 0) cout << "Lobby";
                        else cout << "Floor " << j;
                        first = false;
                    }
                    cout << "\n";
                }
                cout << "Connections: Lobby-floor = elevator; adjacent floors = stairs.\n";
            } else if (ch == 2) {
                cout << "Location codes: 0 = Lobby, 1 = Floor 1, ... 5 = Floor 5\n";
                int start = readInt("Starting location (0-5): ");
                int target = readInt("Destination location (0-5): ");
                if (start < 0 || start > 5 || target < 0 || target > 5) {
                    cout << "Invalid location. Enter a number from 0 to 5.\n";
                    continue;
                }
                bool visited[6] = {false, false, false, false, false, false};
                int parent[6] = {-1, -1, -1, -1, -1, -1};
                int q[6], front = 0, rear = 0;
                q[rear++] = start; visited[start] = true;
                while (front < rear) {
                    int current = q[front++];
                    for (int next = 0; next <= 5; ++next) {
                        if (graph[current][next] && !visited[next]) {
                            visited[next] = true; parent[next] = current;
                            q[rear++] = next;
                        }
                    }
                }
                if (!visited[target]) cout << "No route found.\n";
                else {
                    int path[6], count = 0, node = target;
                    while (node != -1 && count < 6) {
                        path[count++] = node; node = parent[node];
                    }
                    cout << "Shortest route: ";
                    for (int i = count - 1; i >= 0; --i) {
                        if (path[i] == 0) cout << "Lobby";
                        else cout << "Floor " << path[i];
                        if (i > 0) cout << " -> ";
                    }
                    cout << "\nNumber of connections: " << count - 1 << "\n";
                }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    void saveAll() {
        saveRooms(); saveCustomers(); saveReservations(); saveBills(); saveWaiting();
    }

public:
    HotelSystem() {
        rooms = NULL; customers = NULL; reservations = NULL; bills = NULL;
        qFront = qRear = NULL; cancelTop = NULL;
        nextCustomerId = 1; nextBookingId = 1001; nextBillId = 1;
        lastSortMode = 1;
        for (int i = 0; i < HASH_SIZE; ++i) {
            customerHash[i] = NULL;
            reservationHash[i] = NULL;
        }
        loadRooms(); loadCustomers(); loadReservations(); loadBills();
        loadWaiting(); loadCancelledStack();
    }

    ~HotelSystem() {
        saveAll();
        while (rooms) { RoomNode *p = rooms; rooms = rooms->next; delete p; }
        while (customers) { CustomerNode *p = customers; customers = customers->next; delete p; }
        while (reservations) { ReservationNode *p = reservations; reservations = reservations->next; delete p; }
        while (bills) { BillNode *p = bills; bills = bills->next; delete p; }
        while (qFront) { WaitNode *p = qFront; qFront = qFront->next; delete p; }
        while (cancelTop) { CancelNode *p = cancelTop; cancelTop = cancelTop->next; delete p; }
        for (int i = 0; i < HASH_SIZE; ++i) {
            while (customerHash[i]) {
                CustomerHashNode *p = customerHash[i]; customerHash[i] = customerHash[i]->next; delete p;
            }
            while (reservationHash[i]) {
                ReservationHashNode *p = reservationHash[i]; reservationHash[i] = reservationHash[i]->next; delete p;
            }
        }
    }

    void run() {
        int ch;
        do {
            cout << "\n==============================================\n"
                 << "           HOTEL RESERVATION SYSTEM\n"
                 << "==============================================\n"
                 << "1. Room Management\n2. Room Reservation\n3. Customer Management\n"
                 << "4. Room Availability\n5. Waiting List\n6. Cancel Reservation\n"
                 << "7. Search Room\n8. Sort Rooms by Price\n9. Customer Billing\n"
                 << "10. Display All Reservations\n11. Hotel Statistics\n"
                 << "12. File Handling and Historical Records\n13. Exit\n"
                 << "14. Hash Table Search and Statistics\n15. Hotel Floor Graph\n";
            ch = readInt("Enter choice: ");
            switch (ch) {
                case 1: roomManagement(); break;
                case 2: reservationMenu(); break;
                case 3: customerManagement(); break;
                case 4: availabilityMenu(); break;
                case 5: waitingMenu(); break;
                case 6: cancelMenu(); break;
                case 7: searchRooms(); break;
                case 8: sortRooms(); break;
                case 9: billingMenu(); break;
                case 10: allReservationsMenu(); break;
                case 11: statistics(); break;
                case 12: historicalRecords(); break;
                case 13: saveAll(); cout << "All records saved. Goodbye!\n"; break;
                case 14: hashTableMenu(); break;
                case 15: hotelGraphMenu(); break;
                default: cout << "Invalid choice. Select 1-15.\n";
            }
            if (ch != 13) pauseScreen();
        } while (ch != 13);
    }
};

int main() {
    HotelSystem hotel;
    hotel.run();
    return 0;
}
