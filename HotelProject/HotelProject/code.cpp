#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <iomanip>
#include <cctype>
using namespace std;

/*
  HOTEL RESERVATION SYSTEM
  Dev-C++ compatible: C++98

  Data structures used:
  - Linked lists: rooms, customers, reservations, bills
  - Queue (FIFO): waiting list
  - Stack (LIFO): cancelled reservations
  - Binary Search Tree: room-number searching
  - Bubble Sort: room sorting
  - Hash table: fast search by ID
  - Graph + BFS: hotel floor navigation
  - Text files: permanent storage and history

  Date format: YYYY-MM-DD
*/

// ---------- Records ----------
// VIVA: OOP - CLASSES. Each class holds its data and its own print function.
class Room {
public:
    int number, floor;
    long price;
    string type, status; // status is Available or Maintenance

    void show() {
        cout << left << setw(10) << number
             << setw(23) << type
             << right << setw(12) << price
             << setw(9) << floor
             << "   " << status << "\n";
    }
};

// VIVA: OOP - INHERITANCE. Person is the base class of Customer.
// "virtual" lets the child class replace display() (POLYMORPHISM).
class Person {
public:
    string name, fatherName, email, cnic, phone, address;

    virtual void display() {
        cout << "\nFull Name: " << name;
    }
    virtual ~Person() {}
};

class Customer : public Person {
public:
    int id;
    bool active;

    virtual void display() {
        cout << "\nCustomer ID: " << id
             << "\nFull Name: " << name
             << "\nFather's Name: " << fatherName
             << "\nEmail: " << email
             << "\nCNIC: " << cnic
             << "\nPhone: " << phone
             << "\nPermanent Address: " << address
             << "\nStatus: " << (active ? "Active" : "Deactivated") << "\n";
    }
};

class Reservation {
public:
    int id, customerId, roomNumber, guests, nights;
    long pricePerNight;
    string roomType, checkIn, checkOut, status;
};

class Bill {
public:
    int id, reservationId, customerId, roomNumber, nights;
    long pricePerNight, roomCharges, extras, discount, total;
    string roomType, customerName, paymentStatus;

    void printSummary() {
        cout << "Bill ID: " << id << " | Booking ID: " << reservationId
             << " | Customer: " << customerName << " | Total: Rs." << total
             << " | Payment: " << paymentStatus << "\n";
    }

    void printReceipt() {
        cout << "\n+------------------------------------------------------------+\n";
        cout << "|                 SMARTSTAY HOTEL                            |\n";
        cout << "|                    CUSTOMER BILL                           |\n";
        cout << "+------------------------------------------------------------+\n";
        cout << left << setw(25) << "Bill ID:" << id << "\n";
        cout << left << setw(25) << "Booking ID:" << reservationId << "\n";
        cout << left << setw(25) << "Customer Name:" << customerName << "\n";
        cout << left << setw(25) << "Room Number:" << roomNumber << "\n";
        cout << left << setw(25) << "Room Type:" << roomType << "\n";
        cout << left << setw(25) << "Price Per Night:" << "Rs. " << pricePerNight << "\n";
        cout << left << setw(25) << "Number of Nights:" << nights << "\n";
        cout << "--------------------------------------------------------------\n";
        cout << left << setw(42) << "Room Charges:" << right << "Rs. " << roomCharges << "\n";
        cout << left << setw(42) << "Extra Services:" << right << "Rs. " << extras << "\n";
        cout << left << setw(42) << "Discount:" << right << "Rs. " << discount << "\n";
        cout << "--------------------------------------------------------------\n";
        cout << left << setw(42) << "FINAL TOTAL:" << right << "Rs. " << total << "\n";
        cout << left << setw(25) << "Payment Status:" << paymentStatus << "\n";
        cout << "+------------------------------------------------------------+\n";
    }
};

class WaitItem {
public:
    int customerId, guests;
    string type, checkIn, checkOut;
};

// ---------- Nodes ----------
// VIVA: LINKED LIST, QUEUE, STACK and TREE nodes
class RoomNode { public: Room data; RoomNode *next; };
class CustomerNode { public: Customer data; CustomerNode *next; };
class ReservationNode { public: Reservation data; ReservationNode *next; };
class BillNode { public: Bill data; BillNode *next; };
class WaitNode { public: WaitItem data; WaitNode *next; };
class CancelNode { public: Reservation data; CancelNode *next; };
class TreeNode { public: int number; TreeNode *left, *right; };

// Hash table nodes (separate chaining)
class CustomerHashNode { public: int key; CustomerNode *value; CustomerHashNode *next; };
class ReservationHashNode { public: int key; ReservationNode *value; ReservationHashNode *next; };

// VIVA: OOP - ENCAPSULATION: data is private, only run() and the constructor are public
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

    static const int HASH_SIZE = 101;
    CustomerHashNode *customerHash[HASH_SIZE];
    ReservationHashNode *reservationHash[HASH_SIZE];

    // ---------- Text helpers ----------

    // '|' separates fields in our files, so users cannot type it
    string clean(string s) {
        for (unsigned int i = 0; i < s.length(); ++i) {
            if (s[i] == '|') s[i] = '/';
        }
        return s;
    }

    // Cuts a line at every '|' and returns how many parts were found
    int split(string line, string v[]) {
        int total = 0;
        string part = "";
        for (unsigned int i = 0; i < line.length(); i++) {
            if (line[i] == '|') {
                if (total < 20) v[total++] = part;
                part = "";
            } else {
                part = part + line[i];
            }
        }
        if (part != "" && total < 20) v[total++] = part;
        return total;
    }

    // Changes text into a number. Returns false if the text is not a number
    bool toNumber(string s, long &x) {
        int i = 0, len = s.length(), sign = 1, digits = 0;
        x = 0;
        while (i < len && isspace(s[i])) i++;
        if (i < len && (s[i] == '+' || s[i] == '-')) {
            if (s[i] == '-') sign = -1;
            i++;
        }
        while (i < len && s[i] >= '0' && s[i] <= '9') {
            int d = s[i] - '0';
            if (x > (2147483647L - d) / 10) return false; // too big
            x = x * 10 + d;
            digits++;
            i++;
        }
        while (i < len && isspace(s[i])) i++;
        x = x * sign;
        return digits > 0 && i == len;
    }

    // Makes a number into text, adding zeros in front (5 becomes "05")
    string makeDigits(int number, int width) {
        string text = "";
        while (number > 0) {
            text = char('0' + number % 10) + text;
            number = number / 10;
        }
        while ((int)text.length() < width) text = "0" + text;
        return text;
    }

    // ---------- Input ----------
    void pauseScreen() {
        cout << "\nPress ENTER to continue...";
        cin.get();
    }

    int readInt(string prompt) {
        string line;
        long x;
        while (true) {
            cout << prompt;
            getline(cin, line);
            if (toNumber(line, x)) return x;
            cout << "Invalid number. Please enter digits only.\n";
        }
    }

    long readLong(string prompt) {
        string line;
        long x;
        while (true) {
            cout << prompt;
            getline(cin, line);
            if (toNumber(line, x)) return x;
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

    // ---------- Validation ----------
    bool allDigits(string s) {
        if (s.empty()) return false;
        for (unsigned int i = 0; i < s.length(); ++i)
            if (s[i] < '0' || s[i] > '9') return false;
        return true;
    }

    // VIVA: email check - no spaces, one @, a name before it, ends with .com
    bool validEmail(string email) {
        int len = email.length();
        int at = email.find('@');
        if (email.find(' ') != string::npos || at <= 0) return false;
        if (email.find('@', at + 1) != string::npos) return false;
        return len - at > 5 && email.substr(len - 4) == ".com";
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
            cout << "Invalid email. Use name@site.com with no spaces. Try again.\n";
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

    // ---------- Dates ----------

    // Changes a date into a day count, so two dates can be subtracted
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

    // Returns the date one day after the given date
    string nextDateString(string date) {
        int y = atoi(date.substr(0,4).c_str());
        int m = atoi(date.substr(5,2).c_str());
        int d = atoi(date.substr(8,2).c_str()) + 1;
        int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        bool leap = (y%400==0 || (y%4==0 && y%100!=0));
        if (leap) mdays[1] = 29;
        if (d > mdays[m-1]) {
            d = 1;
            m++;
            if (m > 12) { m = 1; y++; }
        }
        return makeDigits(y, 4) + "-" + makeDigits(m, 2) + "-" + makeDigits(d, 2);
    }

    // ---------- Room types ----------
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

    // ---------- Searching ----------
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

    // VIVA: HASH TABLE - insert (separate chaining)
    void insertCustomerHash(CustomerNode *record) {
        if (!record) return;
        int index = hashIndex(record->data.id);
        CustomerHashNode *p = customerHash[index];
        while (p) {
            if (p->key == record->data.id) { p->value = record; return; }
            p = p->next;
        }
        CustomerHashNode *n = new CustomerHashNode;
        n->key = record->data.id;
        n->value = record;
        n->next = customerHash[index];
        customerHash[index] = n;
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
        n->key = record->data.id;
        n->value = record;
        n->next = reservationHash[index];
        reservationHash[index] = n;
    }

    // VIVA: HASH TABLE - search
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

    // True if the room already has a booking on these dates
    // VIVA: check for double booking
    bool overlaps(int room, string inDate, string outDate, int ignoreId) {
        ReservationNode *p = reservations;
        while (p) {
            Reservation r = p->data;
            if (r.roomNumber == room && r.id != ignoreId &&
                r.status == "Active" && // checked-out rooms are free again
               
                inDate < r.checkOut && outDate > r.checkIn) return true;
            p = p->next;
        }
        return false;
    }

    bool roomAvailable(Room room, string inDate, string outDate, int ignoreId) {
        if (room.status != "Available") return false;
        return !overlaps(room.number, inDate, outDate, ignoreId);
    }


    void roomTableHeading() {
        cout << left << setw(10) << "Room No."
             << setw(23) << "Room Type"
             << right << setw(12) << "Price"
             << setw(9) << "Floor" << "   Status\n";
        cout << string(70, '-') << "\n";
    }

    // ---------- Saving to files ----------
    // VIVA: FILE HANDLING - saving records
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

    // ---------- Stack and Queue ----------
    // VIVA: STACK - push (LIFO)
    void pushCancelled(Reservation r) {
        CancelNode *n = new CancelNode;
        n->data = r;
        n->next = cancelTop;
        cancelTop = n;
    }

    // VIVA: QUEUE - add at rear (FIFO)
    void enqueue(WaitItem w) {
        WaitNode *n = new WaitNode;
        n->data = w;
        n->next = NULL;
        if (!qRear) qFront = qRear = n;
        else { qRear->next = n; qRear = n; }
        saveWaiting();
    }

    // VIVA: QUEUE - remove from front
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

    // ---------- Loading from files ----------
    // VIVA: FILE HANDLING - loading records
    void loadRooms() {
        // Fixed inventory: two rooms in each of five categories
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

        // Only the maintenance status is read from rooms.txt
        ifstream f("rooms.txt");
        string line;
        while (getline(f, line)) {
            string v[20];
            int total = split(line, v);
            if (total < 5) continue;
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
            string v[20];
            int total = split(line, v);
            if (total < 6) continue;
            Customer c;
            c.id = atoi(v[0].c_str());
            c.name = v[1];
            if (total >= 8) {
                c.fatherName = v[2]; c.email = v[3]; c.cnic = v[4];
                c.phone = v[5]; c.address = v[6]; c.active = (v[7] == "1");
            } else {
                // Older file format
                c.fatherName = "Not provided"; c.phone = v[2];
                c.email = v[3]; c.cnic = "Not provided";
                c.address = v[4]; c.active = (v[5] == "1");
            }
            if (c.id > 0 && !findCustomerAny(c.id)) {
                CustomerNode *n = new CustomerNode;
                n->data = c;
                n->next = customers;
                customers = n;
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
            string v[20];
            int total = split(line, v);
            if (total < 8) continue;
            Reservation r;
            r.id = atoi(v[0].c_str());
            r.customerId = atoi(v[1].c_str());
            r.roomNumber = atoi(v[2].c_str());
            if (total >= 10) {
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
                n->data = r;
                n->next = reservations;
                reservations = n;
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
            string v[20];
            int total = split(line, v);
            if (total < 11) continue;
            Bill b;
            b.id = atoi(v[0].c_str());
            b.reservationId = atoi(v[1].c_str());
            b.customerId = atoi(v[2].c_str());
            b.roomNumber = atoi(v[3].c_str());
            if (total >= 13) {
                b.roomType = v[4]; b.pricePerNight = atol(v[5].c_str());
                b.nights = atoi(v[6].c_str()); b.roomCharges = atol(v[7].c_str());
                b.extras = atol(v[8].c_str()); b.discount = atol(v[9].c_str());
                b.total = atol(v[10].c_str()); b.customerName = v[11];
                b.paymentStatus = v[12];
            } else {
                // Older file format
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
                n->data = b;
                n->next = bills;
                bills = n;
            }
            if (b.id >= nextBillId) nextBillId = b.id + 1;
        }
        f.close();
    }

    void loadWaiting() {
        ifstream f("waitinglist.txt");
        string line;
        while (getline(f, line)) {
            string v[20];
            int total = split(line, v);
            if (total < 5) continue;
            WaitItem w;
            w.customerId = atoi(v[0].c_str());
            w.guests = atoi(v[1].c_str());
            w.type = v[2];
            w.checkIn = v[3];
            w.checkOut = v[4];
            // Add at the rear without rewriting the file while reading it
            WaitNode *n = new WaitNode;
            n->data = w;
            n->next = NULL;
            if (!qRear) qFront = qRear = n;
            else { qRear->next = n; qRear = n; }
        }
        f.close();
    }

    Reservation parseCancelledLine(string line, bool &ok) {
        string v[20];
        int total = split(line, v);
        Reservation r;
        ok = false;
        if (total < 8) return r;
        r.id = atoi(v[0].c_str());
        r.customerId = atoi(v[1].c_str());
        r.roomNumber = atoi(v[2].c_str());
        if (total >= 10) {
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
            // Restore a cancelled booking missing from the main list
            if (!findReservationNode(r.id)) {
                r.status = "Cancelled";
                ReservationNode *n = new ReservationNode;
                n->data = r;
                n->next = reservations;
                reservations = n;
                insertReservationHash(n);
            }
        }
        f.close();
    }

    // ---------- Binary Search Tree ----------
    // VIVA: BINARY SEARCH TREE - insert (recursion)
    void buildTreeInsert(TreeNode *&root, int number) {
        if (!root) {
            root = new TreeNode;
            root->number = number;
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

    // VIVA: BINARY SEARCH TREE - search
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

    // Gives a free room to the first customer in the queue
    // VIVA: give a free room to the first in queue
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
                n->data = r;
                n->next = reservations;
                reservations = n;
                insertReservationHash(n);
                saveReservations();
                WaitItem removed;
                dequeue(removed);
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
                printReservationRow(p->data);
                any = true;
            }
            p = p->next;
        }
        if (!any) cout << "No matching reservations found.\n";
    }

    // ---------- Shared functions (used by more than one menu) ----------

    // VIVA: booking history of one customer (menu 3-6 and menu 12-1)
    void showBookingHistory(int id) {
        reservationTableHeading();
        ReservationNode *p = reservations;
        bool any = false;
        while (p) {
            if (p->data.customerId == id) { printReservationRow(p->data); any = true; }
            p = p->next;
        }
        if (!any) cout << "No booking history.\n";
    }

    // VIVA: reading a text file (menu 6-2 and menu 12-4)
    void showCancelledFile(string title, string emptyMessage) {
        ifstream f("cancelled.txt");
        string line;
        bool any = false;
        cout << title;
        while (getline(f, line)) { cout << line << "\n"; any = true; }
        f.close();
        if (!any) cout << emptyMessage;
    }

    // VIVA: counting rooms on a date (inventory, statistics, report)
    void countRooms(string date, int &available, int &booked, int &maintenance) {
        string nextDate = nextDateString(date);
        available = booked = maintenance = 0;
        RoomNode *p = rooms;
        while (p) {
            if (p->data.status == "Maintenance") maintenance++;
            else if (overlaps(p->data.number, date, nextDate, -1)) booked++;
            else available++;
            p = p->next;
        }
    }

    // ---------- Room Management ----------
    void roomInventorySummary() {
        int total = 0, categoryCount[5] = {0,0,0,0,0}, availableCount[5] = {0,0,0,0,0};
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
        while (p) { p->data.show(); p = p->next; }
        string date = readText("Enter date (YYYY-MM-DD) to count available/occupied rooms: ");
        if (!validDate(date)) { cout << "Invalid date. Inventory totals above are still valid.\n"; return; }
        int available = 0, occupied = 0, maintenance = 0;
        countRooms(date, available, occupied, maintenance);
        cout << "\nAvailability on " << date << ":\nAvailable: " << available
             << "\nOccupied/booked: " << occupied << "\nMaintenance: " << maintenance << "\n";
        string nextDate = nextDateString(date);
        ReservationNode *q = reservations;
        while (q) {
            if (q->data.status == "Active" && date < q->data.checkOut && nextDate > q->data.checkIn)
                cout << "Room " << q->data.roomNumber << " is booked (Booking ID " << q->data.id << ")\n";
            q = q->next;
        }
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
                    p->data.show();
                    p = p->next;
                }
            } else if (ch == 2) {
                int no = readInt("Enter room number: ");
                TreeNode *root = buildTree();
                Room *r = treeSearch(root, no);
                if (r) {
                    cout << "Room found:\n";
                    roomTableHeading();
                    r->show();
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

    // ---------- Customers ----------

    // Asks again until the CNIC is not used by another customer
    string readUniqueCNIC(string prompt, CustomerNode *self) {
        while (true) {
            string cnic = readCNIC(prompt);
            CustomerNode *p = customers;
            while (p && (p == self || p->data.cnic != cnic)) p = p->next;
            if (!p) return cnic;
            cout << "This CNIC is already registered. Try again.\n";
        }
    }

    // VIVA: register customer (linked list insert)
    void registerCustomer() {
        Customer c;
        c.id = nextCustomerId;
        cout << "New Customer ID (automatically generated): " << c.id << "\n";
        c.name = readText("Full Name: ");
        c.fatherName = readText("Father's Name: ");
        c.email = readEmail("Email Address: ");
        c.cnic = readUniqueCNIC("CNIC (13 digits, no dashes): ", NULL);
        c.phone = readPhone("Phone Number (11 digits): ");
        c.address = readText("Permanent Address: ");
        c.active = true;
        CustomerNode *n = new CustomerNode;
        n->data = c;
        n->next = customers;
        customers = n;
        insertCustomerHash(n);
        nextCustomerId++;
        saveCustomers();
        cout << "Customer registered successfully. Customer ID: " << c.id << "\n";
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
                int id = readInt("Customer ID: ");
                CustomerNode *p = findCustomerNode(id);
                if (!p) cout << "Active customer not found.\n";
                else {
                    p->data.name = readText("New Full Name: ");
                    p->data.fatherName = readText("New Father's Name: ");
                    p->data.email = readEmail("New Email: ");
                    p->data.cnic = readUniqueCNIC("New CNIC (13 digits): ", p);
                    p->data.phone = readPhone("New Phone (11 digits): ");
                    p->data.address = readText("New Permanent Address: ");
                    saveCustomers();
                    cout << "Customer information updated.\n";
                }
            } else if (ch == 3) {
                int id = readInt("Customer ID to deactivate: ");
                CustomerNode *p = findCustomerNode(id);
                if (!p) cout << "Active customer not found.\n";
                else {
                    p->data.active = false;
                    saveCustomers();
                    cout << "Customer deactivated. Previous reservations and bills are preserved.\n";
                }
            } else if (ch == 4) {
                int id = readInt("Customer ID: ");
                CustomerNode *p = findCustomerAny(id);
                if (p) p->data.display();
                else cout << "Customer not found.\n";
            } else if (ch == 5) {
                CustomerNode *p = customers;
                bool any = false;
                cout << "\n========== CUSTOMER RECORDS ==========\n";
                while (p) { p->data.display(); any = true; p = p->next; }
                if (!any) cout << "No customer records found.\n";
            } else if (ch == 6) {
                int id = readInt("Customer ID: ");
                if (!findCustomerAny(id)) { cout << "Customer not found.\n"; continue; }
                cout << "\nBooking history for " << customerName(id) << ":\n";
                showBookingHistory(id);
                BillNode *b = bills;
                cout << "\nRelated bills:\n";
                while (b) {
                    if (b->data.customerId == id) b->data.printSummary();
                    b = b->next;
                }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // ---------- Reservations ----------

    // Asks until a real room number is typed
    RoomNode* askRoom(string prompt, int current) {
        while (true) {
            int no = readInt(prompt);
            if (no == -1) return NULL;
            if (no == 0 && current != 0) no = current;
            RoomNode *room = findRoomNode(no);
            if (room) return room;
            cout << "No such room. Rooms: 101 102 201 202 301 302 401 402 501 502. Try again.\n";
        }
    }

    // Asks until both dates are correct
    void askDates(string &in, string &out) {
        while (true) {
            in = readText("Check-in date (YYYY-MM-DD): ");
            out = readText("Check-out date (YYYY-MM-DD): ");
            if (dateRangeOK(in, out)) return;
            cout << "Invalid dates. Check-out must be after check-in. Try again.\n";
        }
    }

    int askGuests() {
        while (true) {
            int guests = readInt("Number of guests: ");
            if (guests >= 1) return guests;
            cout << "Guest count must be at least 1. Try again.\n";
        }
    }

    // VIVA: book a room
    void bookRoom() {
        Reservation r;
        r.customerId = readInt("Customer ID: ");
        if (!findCustomerNode(r.customerId)) { cout << "Active customer not found. Register the customer first.\n"; return; }
        RoomNode *room = askRoom("Room number (-1 to cancel): ", 0);
        if (!room) return;
        r.roomNumber = room->data.number;
        askDates(r.checkIn, r.checkOut);
        r.guests = askGuests();
        if (!roomAvailable(room->data, r.checkIn, r.checkOut, -1)) {
            cout << "Room is unavailable for those dates (already booked or under maintenance).\n";
            int add = readInt("Add this customer to the waiting list? (1 Yes, 0 No): ");
            if (add == 1) {
                WaitItem w;
                w.customerId = r.customerId;
                w.guests = r.guests;
                w.type = room->data.type;
                w.checkIn = r.checkIn;
                w.checkOut = r.checkOut;
                enqueue(w);
                cout << "Customer added to waiting list.\n";
            }
            return;
        }
        r.id = nextBookingId++;
        r.roomType = room->data.type;
        r.pricePerNight = room->data.price;
        r.nights = nightsBetween(r.checkIn, r.checkOut);
        r.status = "Active";
        ReservationNode *n = new ReservationNode;
        n->data = r;
        n->next = reservations;
        reservations = n;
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

    // VIVA: modify reservation
    void modifyReservation() {
        int id = readInt("Booking ID to modify: ");
        ReservationNode *p = findReservationNode(id);
        if (!p || p->data.status != "Active") { cout << "Active booking not found.\n"; return; }
        Reservation updated = p->data;
        cout << "Current room number: " << updated.roomNumber << "\n";
        RoomNode *room;
        string a, b;
        int guests;
        while (true) {
            room = askRoom("New room number (0 = keep current, -1 = cancel): ", updated.roomNumber);
            if (!room) return;
            askDates(a, b);
            guests = askGuests();
            if (roomAvailable(room->data, a, b, id)) break;
            cout << "That room is booked or under maintenance. Choose again.\n";
        }
        updated.roomNumber = room->data.number;
        updated.roomType = room->data.type;
        updated.pricePerNight = room->data.price;
        updated.checkIn = a;
        updated.checkOut = b;
        updated.guests = guests;
        updated.nights = nightsBetween(a, b);
        p->data = updated;
        saveReservations();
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
                int id = readInt("Booking ID to check out: ");
                ReservationNode *p = findReservationNode(id);
                if (!p || p->data.status != "Active") cout << "Active booking not found.\n";
                else {
                    p->data.status = "Completed";
                    saveReservations();
                    cout << "Booking marked Completed.\n";
                    tryAllocateWaiting();
                }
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
                RoomNode *p = rooms;
                bool any = false;
                roomTableHeading();
                while (p) {
                    if (p->data.status == "Maintenance") { p->data.show(); any = true; }
                    p = p->next;
                }
                if (!any) cout << "No rooms are under maintenance.\n";
            } else if (ch >= 1 && ch <= 2) {
                string a = readText("Check-in date (YYYY-MM-DD): ");
                string b = readText("Check-out date (YYYY-MM-DD): ");
                if (!dateRangeOK(a, b)) { cout << "Invalid date range.\n"; continue; }
                RoomNode *p = rooms;
                bool any = false;
                roomTableHeading();
                while (p) {
                    bool busy = !roomAvailable(p->data, a, b, -1);
                    if ((ch == 1 && !busy) ||
                        (ch == 2 && busy && p->data.status != "Maintenance")) {
                        Room shown = p->data; // copy, so saved status is not changed
                        if (ch == 2) shown.status = "Booked";
                        shown.show();
                        any = true;
                    }
                    p = p->next;
                }
                if (!any) cout << "No matching rooms found.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // ---------- Waiting List ----------
    void removeWaitingCustomer(int customerId) {
        WaitNode *p = qFront, *prev = NULL;
        bool removed = false;
        while (p) {
            if (p->data.customerId == customerId) {
                WaitNode *del = p;
                if (prev) prev->next = p->next;
                else qFront = p->next;
                if (qRear == p) qRear = prev;
                p = p->next;
                delete del;
                removed = true;
                break;
            } else {
                prev = p;
                p = p->next;
            }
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
                WaitItem w;
                w.customerId = readInt("Customer ID: ");
                if (!findCustomerNode(w.customerId)) { cout << "Active customer not found.\n"; continue; }
                printRoomTypes();
                w.type = roomType(readInt("Preferred room type: "));
                if (w.type == "") { cout << "Invalid room type.\n"; continue; }
                w.guests = readInt("Number of guests: ");
                w.checkIn = readText("Check-in date (YYYY-MM-DD): ");
                w.checkOut = readText("Check-out date (YYYY-MM-DD): ");
                if (w.guests < 1 || !dateRangeOK(w.checkIn, w.checkOut)) { cout << "Invalid waiting-list details.\n"; continue; }
                enqueue(w);
                cout << "Customer added to the end of the waiting list.\n";
            } else if (ch == 2) {
                WaitNode *p = qFront;
                int i = 1;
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

    // ---------- Cancellation ----------
    // VIVA: cancel reservation
    void cancelMenu() {
        int ch;
        do {
            cout << "\n--- CANCEL RESERVATION (STACK) ---\n"
                 << "1. Cancel Reservation by Booking ID\n2. Display Permanent Cancellation History\n"
                 << "3. View Most Recently Cancelled Booking (Stack Top)\n"
                 << "4. Display Cancellation Stack\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) {
                int id = readInt("Booking ID to cancel: ");
                ReservationNode *p = findReservationNode(id);
                if (!p || p->data.status != "Active") cout << "Active booking not found.\n";
                else {
                    p->data.status = "Cancelled";
                    saveReservations();
                    appendCancelled(p->data);
                    pushCancelled(p->data);
                    cout << "Reservation cancelled. History saved permanently.\n";
                    tryAllocateWaiting();
                }
            } else if (ch == 2) {
                showCancelledFile("\nPERMANENT CANCELLATION HISTORY\n", "No cancellation records found.\n");
            } else if (ch == 3) {
                if (cancelTop) cout << "Most recent cancellation: Booking " << cancelTop->data.id
                                   << ", Room " << cancelTop->data.roomNumber
                                   << ", Customer " << cancelTop->data.customerId << "\n";
                else cout << "Cancellation stack is empty.\n";
            } else if (ch == 4) {
                CancelNode *p = cancelTop;
                int i = 1;
                while (p) {
                    cout << i++ << ". Booking " << p->data.id << " | Room " << p->data.roomNumber
                         << " | Customer " << p->data.customerId << "\n";
                    p = p->next;
                }
                if (i == 1) cout << "Cancellation stack is empty.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // ---------- Search and Sort ----------

    // A price of 0 means no limit
    bool roomMatches(Room r, long low, long high, bool useDates, string a, string b) {
        if (low > 0 && r.price < low) return false;
        if (high > 0 && r.price > high) return false;
        if (useDates && !roomAvailable(r, a, b, -1)) return false;
        return true;
    }

    // VIVA: search rooms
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
                    TreeNode *root = buildTree();
                    Room *r = treeSearch(root, no);
                    if (!r) cout << "Room " << no << " does not exist.\n";
                    else if (roomMatches(*r, low, high, useDates, a, b)) { roomTableHeading(); r->show(); any = true; }
                    else cout << "Room " << no << " exists but does not match the other filters.\n";
                    deleteTree(root);
                } else {
                    RoomNode *p = rooms;
                    roomTableHeading();
                    while (p) {
                        if (roomMatches(p->data, low, high, useDates, a, b)) { p->data.show(); any = true; }
                        p = p->next;
                    }
                    if (!any) cout << "No rooms match your search.\n";
                }
            } else if (ch == 2) {
                printRoomTypes();
                string t = roomType(readInt("Room type: "));
                if (t == "") { cout << "Invalid room type.\n"; continue; }
                RoomNode *p = rooms;
                bool any = false;
                roomTableHeading();
                while (p) {
                    if (p->data.type == t) { p->data.show(); any = true; }
                    p = p->next;
                }
                if (!any) cout << "No rooms in this category.\n";
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // VIVA: BUBBLE SORT
    void sortRooms() {
        int ch;
        do {
            cout << "\n--- SORT ROOMS BY PRICE ---\n1. Price: Low to High\n"
                 << "2. Price: High to Low\n3. Display Sorted Room Records\n0. Back\n";
            ch = readInt("Choice: ");
            if (ch == 1) lastSortMode = 1;
            else if (ch == 2) lastSortMode = 2;
            else if (ch == 3) { /* use the last selected order */ }
            else if (ch != 0) { cout << "Invalid option.\n"; continue; }

            if (ch >= 1 && ch <= 3) {
                int count = 0;
                RoomNode *p = rooms;
                while (p) { count++; p = p->next; }
                if (count == 0) { cout << "No rooms to sort.\n"; continue; }
                Room *arr = new Room[count];
                p = rooms;
                for (int i = 0; i < count; ++i) { arr[i] = p->data; p = p->next; }
                // Bubble sort by price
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
                for (int i = 0; i < count; ++i) arr[i].show();
                delete [] arr;
            }
        } while (ch != 0);
    }

    // ---------- Billing ----------


    // VIVA: bill calculation
    void generateBill() {
        int bookingId = readInt("Booking ID: ");
        ReservationNode *r = findReservationNode(bookingId);
        if (!r || r->data.status == "Cancelled") { cout << "Valid non-cancelled booking not found.\n"; return; }
        if (findBillByBooking(bookingId)) { cout << "A bill already exists for this booking. Search/view the existing bill instead.\n"; return; }
        Bill b;
        b.id = nextBillId++;
        b.reservationId = bookingId;
        b.customerId = r->data.customerId;
        b.roomNumber = r->data.roomNumber;
        b.roomType = r->data.roomType;
        b.pricePerNight = r->data.pricePerNight;
        b.nights = r->data.nights;
        b.roomCharges = b.pricePerNight * b.nights;
        b.extras = readLong("Total extra services charges (Rs.): ");
        b.discount = readLong("Discount amount (Rs.): ");
        if (b.extras < 0 || b.discount < 0 || b.discount > b.roomCharges + b.extras) {
            cout << "Invalid extra charges or discount. Bill was not generated.\n";
            --nextBillId;
            return;
        }
        b.total = b.roomCharges + b.extras - b.discount;
        b.customerName = customerName(b.customerId);
        b.paymentStatus = "Unpaid";
        BillNode *n = new BillNode;
        n->data = b;
        n->next = bills;
        bills = n;
        saveBills();
        b.printReceipt();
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
                BillNode *p = bills;
                bool any = false;
                cout << "\nBILL / PAYMENT RECORDS\n";
                while (p) {
                    if (ch == 6) {
                        if (p->data.paymentStatus == "Paid") { p->data.printSummary(); any = true; }
                    } else {
                        p->data.printReceipt();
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
                BillNode *p = bills;
                bool any = false;
                while (p) {
                    if ((bookingId == 0 || p->data.reservationId == bookingId) &&
                        (customerId == 0 || p->data.customerId == customerId)) {
                        p->data.printReceipt();
                        any = true;
                    }
                    p = p->next;
                }
                if (!any) cout << "No bills found for the given ID(s).\n";
            } else if (ch == 4) {
                int id = readInt("Bill ID: ");
                BillNode *p = findBillNode(id);
                if (p) cout << "Bill " << id << " payment status: " << p->data.paymentStatus << "\n";
                else cout << "Bill not found.\n";
            } else if (ch == 5) {
                int id = readInt("Bill ID to mark as paid: ");
                BillNode *p = findBillNode(id);
                if (!p) cout << "Bill not found.\n";
                else if (p->data.paymentStatus == "Paid") cout << "This bill is already marked Paid.\n";
                else {
                    p->data.paymentStatus = "Paid";
                    saveBills();
                    cout << "Payment status updated and saved.\n";
                }
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // ---------- Reports ----------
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
        countRooms(date, available, occupied, maintenance);
        total = available + occupied + maintenance;
        ReservationNode *p = reservations;
        while (p) {
            if (p->data.status == "Active") active++;
            else if (p->data.status == "Completed") completed++;
            else if (p->data.status == "Cancelled") cancelled++;
            p = p->next;
        }
        CustomerNode *c = customers;
        while (c) {
            if (c->data.active) customerCount++;
            c = c->next;
        }
        BillNode *b = bills;
        while (b) {
            if (b->data.paymentStatus == "Paid") revenue += b->data.total;
            b = b->next;
        }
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

    void exportSummaryReport() {
        string date = readText("Enter date for room status (YYYY-MM-DD): ");
        if (!validDate(date)) { cout << "Invalid date. Report was not created.\n"; return; }
        int bookedRooms, availableRooms, maintenanceRooms;
        countRooms(date, availableRooms, bookedRooms, maintenanceRooms);
        int totalRooms = availableRooms + bookedRooms + maintenanceRooms;

        int totalCustomers = 0, activeCustomers = 0;
        CustomerNode *c = customers;
        while (c) {
            totalCustomers++;
            if (c->data.active) activeCustomers++;
            c = c->next;
        }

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
            billCount++;
            totalBilled += b->data.total;
            if (b->data.paymentStatus == "Paid") { paidCount++; paidAmount += b->data.total; }
            else { unpaidCount++; unpaidAmount += b->data.total; }
            b = b->next;
        }

        // Append mode keeps the older reports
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
                showBookingHistory(id);
            } else if (ch == 2) viewBooking(readInt("Booking ID: "));
            else if (ch == 3) {
                string date = readText("Date (YYYY-MM-DD): ");
                if (!validDate(date)) { cout << "Invalid date.\n"; continue; }
                reservationTableHeading();
                ReservationNode *p = reservations;
                bool any = false;
                while (p) {
                    if (p->data.checkIn <= date && p->data.checkOut > date) { printReservationRow(p->data); any = true; }
                    p = p->next;
                }
                if (!any) cout << "No booking covers that date.\n";
            } else if (ch == 4) {
                showCancelledFile("PERMANENT CANCELLATION FILE\n", "No cancelled records.\n");
            } else if (ch == 5 || ch == 6) {
                BillNode *p = bills;
                bool any = false;
                while (p) {
                    if (ch == 5 || p->data.paymentStatus == "Paid") { p->data.printSummary(); any = true; }
                    p = p->next;
                }
                if (!any) cout << "No matching bill/payment records.\n";
            } else if (ch == 7) {
                saveAll();
                cout << "All records saved successfully.\n";
            } else if (ch == 8) {
                exportSummaryReport();
            } else if (ch != 0) cout << "Invalid option.\n";
        } while (ch != 0);
    }

    // ---------- Hash Table ----------

    // whichTable: 1 = customers, 2 = bookings
    void hashStats(int whichTable, int &records, int &used, int &longest) {
        records = 0; used = 0; longest = 0;
        for (int i = 0; i < HASH_SIZE; ++i) {
            int length = 0;
            if (whichTable == 1) {
                CustomerHashNode *c = customerHash[i];
                while (c) { length++; c = c->next; }
            } else {
                ReservationHashNode *r = reservationHash[i];
                while (r) { length++; r = r->next; }
            }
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
                    if (p) p->data.display();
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

    // ---------- Graph and BFS ----------
    // 0 is the lobby and 1-5 are floors
    // VIVA: GRAPH and BFS shortest route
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
                q[rear++] = start;
                visited[start] = true;
                while (front < rear) {
                    int current = q[front++];
                    for (int next = 0; next <= 5; ++next) {
                        if (graph[current][next] && !visited[next]) {
                            visited[next] = true;
                            parent[next] = current;
                            q[rear++] = next;
                        }
                    }
                }
                if (!visited[target]) cout << "No route found.\n";
                else {
                    int path[6], count = 0, node = target;
                    while (node != -1 && count < 6) {
                        path[count++] = node;
                        node = parent[node];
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
    // VIVA: OOP - CONSTRUCTOR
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

    // Save everything, then free the memory
    // VIVA: OOP - DESTRUCTOR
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
                CustomerHashNode *p = customerHash[i];
                customerHash[i] = customerHash[i]->next;
                delete p;
            }
            while (reservationHash[i]) {
                ReservationHashNode *p = reservationHash[i];
                reservationHash[i] = reservationHash[i]->next;
                delete p;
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

// VIVA: OOP - OBJECT creation
int main() {
    HotelSystem hotel;
    hotel.run();
    return 0;
}
