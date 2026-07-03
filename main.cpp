#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <limits>          // needed for std::numeric_limits
#include <algorithm>

/*
   MAYBEN' FOOD ORDERING SYSTEM – INVENTORY EDITION (2025‑06‑23)
   -------------------------------------------------------------
   – Login & registration for admins and users (flat‑file auth)
   – Admin panel with full inventory management:
        • Add / edit / delete menu items
        • Change price, quantity, discount, promo flag
        • View proper menu with stock level & promos
        • Low‑stock warning notice (<= 5 units)
        • Simple stock & sales reports
   – User ordering flow that decrements stock and appends to sales report
   Build:
       g++ mayben.cpp -o mayben
*/

using namespace std;

string toLowerTrimmed(const string& s) {
    string result = s;
    result.erase(0, result.find_first_not_of(" \t\r\n")); // trim left
    result.erase(result.find_last_not_of(" \t\r\n") + 1); // trim right
    transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

string bowl[3] = { "Nasi Lemak Bowl", "Chicken Mashed Bowl", "Loaded Potato Bowl" };
float bowlpri[3] = { 6.50, 6.50, 6.50 };

string loc[3] = { "Nasi Ayam Combo", "Nasi Kandar Combo", "Nasi Lemak MB Combo" };
float locpri[3] = { 15.90, 16.90, 15.90 };

string bur[5] = { "Cheesy Burger Combo", "Chicken Burger Combo", "Hotouch Burger Combo", "Tower Burger Combo", "Fish Fillet Burger Combo" };
float burpri[5] = { 13.50, 12.90, 17.90, 20.90, 14.80 };

string ulti[3] = { "Chick-A-Licious Combo", "Lucky Plate Combo", "Cheesy Chicken Combo" };
float ultipri[3] = { 22.90, 20.50, 23.50 };

string kid[4] = { "Pink Lemonade", "Ice Cola", "Mango Punch", "Mojito Cocktail" };
float kidpri[4] = { 8.00, 5.50, 9.50, 8.00 };


// ────────────────────────────────────────────────
//  Data structures
// ────────────────────────────────────────────────
struct FoodItem {
    string name;
    float  price;
    int    quantity;
    bool   promo;      // promotional flag
    float  discount;   // extra discount for promo items (0‑1)
};
struct OrderLine {
    int    id;           // index in current menu vector
    string item;
    int    qty;
    float  unitPrice;
};

// ────────────────────────────────────────────────
//  Forward declarations
// ────────────────────────────────────────────────
void registerUser();
void registerAdmin();
bool loginUser();
bool loginAdmin();
void adminPanel();
void restaurantOrderingSystem();
void manageComboItems(vector<FoodItem>& menu);
string toLowerTrimmed(const string& s);

// ────────────────────────────────────────────────
//  Helper utilities (discount, tax, smiley)
// ────────────────────────────────────────────────
float CalculateTierDiscount(float price) {
    if (price < 60)         return 0.00f;
    else if (price <= 120)  return 0.02f;
    else if (price <= 200)  return 0.04f;
    else                    return 0.06f;
}
float CalculateTax(float netprice) {
    const float taxRate = 0.06f;
    return netprice * taxRate;
}
float CalculateTotal(float netprice,float tax){return netprice + tax;}

string generateSmileyFace(){
    return R"(
         .-""""""-.
       .'          '.
      /   O      O   \
     :               :
     |                |
     :    .------.    :
      \  '        '  /
       '.          .'
         '-......-'
    )";
}

// ────────────────────────────────────────────────
//  Login & registration (flat‑file)
// ────────────────────────────────────────────────
void registerUser(){
    string username,password;
    cout<<"\n--- User Registration ---\n";
    cout<<"Enter new username: ";cin>>username;
    cout<<"Enter new password: ";cin>>password;
    ofstream f("users.txt",ios::app);
    f<<username<<' '<<password<<'\n';
    cout<<"User registered successfully!\n";
}
void registerAdmin(){
    string username,password;
    cout<<"\n--- Admin Registration ---\n";
    cout<<"Enter new admin username: ";cin>>username;
    cout<<"Enter new admin password: ";cin>>password;
    ofstream f("admins.txt",ios::app);
    f<<username<<' '<<password<<'\n';
    cout<<"Admin registered successfully!\n";
}
bool loginFlatFile(const string& fileName,const string& who){
    string username,password,u,p;
    cout<<"\n--- "<<who<<" Login ---\n";
    cout<<((who=="Admin")?"Admin Username: ":"Username: ");cin>>username;
    cout<<((who=="Admin")?"Admin Password: ":"Password: ");cin>>password;
    ifstream f(fileName);
    while(f>>u>>p){
        if(u==username && p==password){
            cout<<who<<" login successful! Welcome, "<<((who=="Admin")?"Admin ":"")<<username<<"!\n";
            return true;
        }
    }
    cout<<"Invalid "<<who<<" credentials.\n";
    return false;
}
bool loginUser(){return loginFlatFile("users.txt","User");}
bool loginAdmin(){return loginFlatFile("admins.txt","Admin");}

// ────────────────────────────────────────────────
//  MENU persistence helpers
// ────────────────────────────────────────────────
const string MENU_FILE="menu.txt";
void loadMenu(vector<FoodItem>& menu){
    menu.clear();
    ifstream fin(MENU_FILE);
    string line;
    while(getline(fin,line)){
        if(line.empty()) continue;
        stringstream ss(line);
        string token;
        vector<string> parts;
        while(getline(ss,token,'|')) parts.push_back(token);
        if(parts.size()>=5){
            FoodItem it;
            it.name     = parts[0];
            it.price    = stof(parts[1]);
            it.quantity = stoi(parts[2]);
            it.promo    = (parts[3]=="1");
            it.discount = stof(parts[4]);
            menu.push_back(it);
        }
    }
}
void saveMenu(const vector<FoodItem>& menu){
    ofstream fout(MENU_FILE);
    for(const auto& it:menu){
        fout<<it.name<<'|'<<fixed<<setprecision(2)<<it.price<<'|'<<it.quantity<<'|'<<(it.promo?"1":"0")<<'|'<<it.discount<<'\n';
    }
}
void listMenu(const vector<FoodItem>& menu,bool showIdx=true){
    cout << setfill(' ');
    cout<<left;
    if(showIdx) cout<<setw(4)<<"ID";
    cout<<setw(25)<<"Name"<<setw(10)<<"Price"<<setw(10)<<"Stock"<<setw(6)<<"Promo"<<setw(8)<<"Disc(%)"<<'\n';
    cout<<string(70,'-')<<'\n';
    for(size_t i=0;i<menu.size();++i){
        const auto& it=menu[i];
        if(showIdx) cout<<setw(4)<<i+1;
        cout<<setw(25)<<it.name<<setw(10)<<fixed<<setprecision(2)<<it.price<<setw(9)<<it.quantity<<setw(8)<<(it.promo?"Yes":"No")<<setw(9)<<fixed<<setprecision(0)<<it.discount*100<<'\n';
    }
}

void initializeComboItems(vector<FoodItem>& menu) {
    vector<pair<string, float>> allCombos = {
        {"Nasi Lemak Bowl", 6.50},
        {"Chicken Mashed Bowl", 6.50},
        {"Loaded Potato Bowl", 6.50},
        {"Nasi Ayam Combo", 15.90},
        {"Nasi Kandar Combo", 16.90},
        {"Nasi Lemak MB Combo", 15.90},
        {"Cheesy Burger Combo", 13.50},
        {"Chicken Burger Combo", 12.90},
        {"Hotouch Burger Combo", 17.90},
        {"Tower Burger Combo", 20.90},
        {"Fish Fillet Burger Combo", 14.80},
        {"Chick-A-Licious Combo", 22.90},
        {"Lucky Plate Combo", 20.50},
        {"Cheesy Chicken Combo", 23.50},
        {"Pink Lemonade", 8.00},
        {"Ice Cola", 5.50},
        {"Mango Punch", 9.50},
        {"Mojito Cocktail", 8.00}

    };

    for (const auto& combo : allCombos) {
        bool exists = false;
        for (const auto& it : menu) {
            if (it.name == combo.first) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            menu.push_back({combo.first, combo.second, 5, false, 0.0});
        }
    }
    saveMenu(menu);
}


// ────────────────────────────────────────────────
//  Sales report helper
// ────────────────────────────────────────────────
void appendSalesReport(const vector<OrderLine>& receipt,float subtotal,float discountPerc,float net,float tax,float total){
    ofstream fout("sales_report.txt",ios::app);
    time_t now=time(nullptr);
    fout<<"--- SALE --- "<<ctime(&now);
    for(const auto& l:receipt){
        fout<<l.qty<<" x "<<l.item<<" @ "<<fixed<<setprecision(2)<<l.unitPrice<<'\n';
    }
    fout<<"Subtotal:"<<subtotal<<" Disc:"<<discountPerc*100<<"% Net:"<<net<<" Tax:"<<tax<<" TOTAL:"<<total<<"\n\n";
}

void printComboMenuCategory(const string& title, string arr[], float priceArray[], int size, const vector<FoodItem>& menu) {
    cout << "\n--- " << title << " ---\n";
    cout << setfill(' ');
    cout << left << setw(3) << "#" << setw(30) << "Item Name"
         << setw(10) << "Price" << setw(10) << "Stock" << '\n';
    cout << string(55, '-') << '\n';

    for (int i = 0; i < size; ++i) {
        string name = arr[i];
        float itemPrice = priceArray[i];
        int stock = -1;

        // Search inventory for matching name
        for (const auto& item : menu) {
            if (item.name == name) {
                stock = item.quantity;
                break;
            }
        }

        cout << setw(3) << i + 1
             << setw(30) << name
             << "RM" << fixed << setprecision(2) << setw(7) << itemPrice;

        if (stock >= 0)
            cout << setw(10) << stock;
        else
            cout << setw(10) << "N/A";

        cout << '\n';
    }
}

void viewSalesReport() {
    ifstream fin("sales_report.txt");
    if (!fin) {
        cout << "No sales report found.\n";
        return;
    }
    cout << "\n===== SALES REPORT =====\n";
    string line;
    while (getline(fin, line)) {
        cout << line << '\n';
    }
    cout << "\n=========================\n";
}


void showAllComboMenus(const vector<FoodItem>& menu) {
    cout << "\n============== FIXED COMBO MENU ==============\n";

    printComboMenuCategory("Local Combo Meals", loc, locpri, 3, menu);
    printComboMenuCategory("Bowl Meals", bowl, bowlpri, 3, menu);
    printComboMenuCategory(" Burger Combos", bur, burpri, 5, menu);
    printComboMenuCategory("Ultimate Specials", ulti, ultipri, 3, menu);
    printComboMenuCategory("Beverages", kid, kidpri, 4, menu);


    // Show manually added combos not in fixed list
    vector<string> allFixed;
    for (string s : bowl) allFixed.push_back(s);
    for (string s : loc) allFixed.push_back(s);
    for (string s : bur) allFixed.push_back(s);
    for (string s : ulti) allFixed.push_back(s);
    for (string s : kid) allFixed.push_back(s);

    vector<FoodItem> custom;
    for (const auto& item : menu) {
        if (find(allFixed.begin(), allFixed.end(), item.name) == allFixed.end()) {
            custom.push_back(item);
        }
    }

    if (!custom.empty()) {
        cout << "\n--- Only Today's Special Menu ---\n";
        cout << left << setw(3) << "#" << setw(20) << "Item Name"
             << setw(20) <<          "Price" << setw(7) << "Stock" << '\n';
        cout << string(55, '-') << '\n';
        int i = 1;
        for (const auto& item : custom) {
            cout << setw(3) << i++
                 << setw(30) << item.name
                 << "RM" << fixed << setprecision(2) << setw(7) << item.price
                 << setw(10) << item.quantity << '\n';


        }
    }

    cout << "\n================================================\n";
}



// ────────────────────────────────────────────────
//  Admin panel
// ────────────────────────────────────────────────
void adminPanel() {
    vector<FoodItem> menu;
    loadMenu(menu);
    initializeComboItems(menu); // Ensure predefined combo items are present

    int choice;
    do {
        cout << "\n=== ADMIN PANEL ===\n"
             << "1. View Menu\n"
             << "2. Add New Item\n"
             << "3. Edit Item\n"
             << "4. Delete Item\n"
             << "5. Stock Report\n"
             << "6. View Combo Menu\n"
             << "7. Edit/Delete Combo Items\n"
             << "8. View Sales Report\n"
             << "0. Back to Main Menu\n"
             << "Choice: ";

        cin >> choice;
        cin.ignore();

        switch (choice) {
            case 1: {
                cout << "\n--- Current Menu ---\n";
                if (menu.empty()) cout << "Menu is empty.\n";
                else listMenu(menu, false);
                break;
            }
            case 2: {
                FoodItem n;
                cout << "Enter item name: ";
                getline(cin, n.name);
                cout << "Enter price (RM): ";
                cin >> n.price;
                cout << "Enter starting quantity: ";
                cin >> n.quantity;
                cout << "Is promotional item? (1/0): ";
                cin >> n.promo;
                cout << "Enter promo discount (0.10 for 10%, etc): ";
                cin >> n.discount;

                menu.push_back(n);
                saveMenu(menu);
                cout << "Item added successfully!\n";
                break;
            }
            case 3: {
                if (menu.empty()) {
                    cout << "Menu is empty.\n";
                    break;
                }

                listMenu(menu);
                int id;
                cout << "Enter ID to edit: ";
                cin >> id;

                if (id < 1 || id > (int)menu.size()) {
                    cout << "Invalid ID.\n";
                    break;
                }

                FoodItem& it = menu[id - 1];
                cout << "\nEditing: " << it.name << "\n"
                     << "1. Name\n2. Price\n3. Quantity\n4. Promo Flag\n5. Promo Discount\n"
                     << "Select field to edit: ";
                int field;
                cin >> field;
                cin.ignore();

                switch (field) {
                    case 1: cout << "New name: "; getline(cin, it.name); break;
                    case 2: cout << "New price: "; cin >> it.price; break;
                    case 3: cout << "New quantity: "; cin >> it.quantity; break;
                    case 4: cout << "Promo? (1/0): "; cin >> it.promo; break;
                    case 5: cout << "New discount (0-1): "; cin >> it.discount; break;
                    default: cout << "Invalid choice.\n"; continue;
                }

                saveMenu(menu);
                cout << "Item updated.\n";
                break;
            }
            case 4: {
                if (menu.empty()) {
                    cout << "Menu is empty.\n";
                    break;
                }

                listMenu(menu);
                int id;
                cout << "Enter ID to delete: ";
                cin >> id;

                if (id < 1 || id > (int)menu.size()) {
                    cout << "Invalid ID.\n";
                    break;
                }

                cout << "Delete " << menu[id - 1].name << "? (1 = Yes / 0 = No): ";
                int confirm;
                cin >> confirm;
                if (confirm == 1) {
                    menu.erase(menu.begin() + id - 1);
                    saveMenu(menu);
                    cout << "Item deleted.\n";
                } else {
                    cout << "Deletion cancelled.\n";
                }
                break;
            }
            case 5: {
                cout << "\n--- STOCK REPORT ---\n";
                int totalStock = 0;
                for (auto& it : menu) totalStock += it.quantity;

                listMenu(menu, false);
                cout << "\nTotal SKU: " << menu.size()
                     << "  |  Total Units: " << totalStock << "\n";

                cout << "Low stock (<= 5 units):\n";
                for (auto& it : menu) {
                    if (it.quantity <= 5)
                        cout << " ⚠ " << it.name << " (" << it.quantity << " left)\n";
                }
                break;
            }
            case 6:
                showAllComboMenus(menu);
                break;

            case 7:
                manageComboItems(menu);
                break;

            case 8:
                viewSalesReport();
                break;

            case 0:
                cout << "Returning to main menu...\n";
                break;

            default:
                cout << "Invalid option. Try again.\n";
        }

    } while (choice != 0);
}

void manageComboItems(vector<FoodItem>& menu) {
    int choice;
    do {
        cout << "\n=== COMBO ITEM MANAGEMENT ===\n"
             << "1. View Combo Items\n"
             << "2. Add New Combo Item\n"
             << "3. Edit Combo Item\n"
             << "4. Delete Combo Item\n"
             << "0. Return to Admin Panel\n"
             << "Choice: ";
        cin >> choice;
        cin.ignore();

        if (choice == 1) {
            showAllComboMenus(menu);
        }

        else if (choice == 2) {
            FoodItem n;
            cout << "Enter combo item name: ";
            getline(cin, n.name);
            cout << "Enter price (RM): ";
            cin >> n.price;
            cout << "Enter starting quantity: ";
            cin >> n.quantity;
            cout << "Is promotional item? (1/0): ";
            cin >> n.promo;
            cout << "Enter promo discount (0.10 for 10%, etc): ";
            cin >> n.discount;
            menu.push_back(n);
            saveMenu(menu);
            cout << "Combo item added successfully!\n";
        }

        else if (choice == 3) {
            listMenu(menu); // show all with ID
            int id;
            cout << "Enter ID of combo item to edit: ";
            cin >> id;

            if (id < 1 || id > (int)menu.size()) {
                cout << "Invalid ID.\n";
                continue;
            }

            FoodItem& it = menu[id - 1];
            cout << "Editing: " << it.name << '\n';
            int field;
            cout << "Edit Field:\n"
     << "1. Name\n"
     << "2. Price\n"
     << "3. Quantity\n"
     << "4. Promo\n"
     << "5. Discount\n"
     << "Enter choice: ";
cin >> field;
cin.ignore();

            switch (field) {
                case 1: cout << "New name: "; getline(cin, it.name); break;
                case 2: cout << "New price: "; cin >> it.price; break;
                case 3: cout << "New quantity: "; cin >> it.quantity; break;
                case 4: cout << "Promo (1/0): "; cin >> it.promo; break;
                case 5: cout << "Discount (0–1): "; cin >> it.discount; break;
                default: cout << "Invalid field.\n"; continue;
            }
            saveMenu(menu);
            cout << "Combo item updated.\n";
        }

        else if (choice == 4) {
            listMenu(menu);
            int id;
            cout << "Enter ID of combo item to delete: ";
            cin >> id;

            if (id < 1 || id > (int)menu.size()) {
                cout << "Invalid ID.\n";
                continue;
            }

            cout << "Are you sure you want to delete " << menu[id - 1].name << "? (1 = Yes / 0 = No): ";
            int confirm;
            cin >> confirm;

            if (confirm == 1) {
                menu.erase(menu.begin() + id - 1);
                saveMenu(menu);
                cout << "Combo item deleted.\n";
            } else {
                cout << "Deletion cancelled.\n";
            }
        }

        else if (choice == 0) {
            cout << "Returning to Admin Panel...\n";
            break;
        }

        else {
            cout << "Invalid choice.\n";
        }

    } while (choice != 0);

    saveMenu(menu);
}


// ────────────────────────────────────────────────
//  User ordering system
// ────────────────────────────────────────────────
void restaurantOrderingSystem(){
    vector<FoodItem> menu;
    loadMenu(menu);

    cout << "\nWould you like to view combo meals before ordering? (1-yes / 0-no): ";
    int viewCombos;
    cin >> viewCombos;
    if (viewCombos == 1) {
        showAllComboMenus(menu);  // pass current inventory
    }

    if(menu.empty()){
        cout<<"Menu not available. Please contact administrator.\n";
        return;
    }

    string smiley = generateSmileyFace();
    vector<OrderLine> receipt;

    char custName[30];
    cout << "\nPlease enter your name: ";
    cin.ignore();
    cin.getline(custName, 30);

    int more;
    do {
        cout << "\n--- MENU ---\n";
        listMenu(menu);
        cout << "Select item ID: ";
        int id;
        cin >> id;
        if(id < 1 || id > (int)menu.size()){
            cout << "Invalid ID!\n";
            continue;
        }

        FoodItem &it = menu[id - 1];
        if(it.quantity == 0){
            cout << "Sorry, " << it.name << " out of stock!\n";
            continue;
        }

        int qty;
        cout << "Quantity (max " << it.quantity << "): ";
        cin >> qty;
        if(qty < 1 || qty > it.quantity){
            cout << "Invalid quantity!\n";
            continue;
        }

        float effectivePrice = it.price * (1.0f - it.discount);
        receipt.push_back({id - 1, it.name, qty, effectivePrice});
        it.quantity -= qty;

        cout << "Order more? (1 - yes / 0 - no): ";
        cin >> more;
    } while(more != 0);

    float subtotal = 0.0f;
    for(auto& line : receipt)
        subtotal += line.unitPrice * line.qty;

    float tierDisc = CalculateTierDiscount(subtotal);
    float netPrice = subtotal * (1 - tierDisc);
    float tax = CalculateTax(netPrice);
    float total = CalculateTotal(netPrice, tax);

    cout << "\n===== ORDER SUMMARY =====\n";
    for(auto& l : receipt){
    cout << l.qty << " x " << l.item << " @ RM" << fixed << setprecision(2) << l.unitPrice << '\n';
    }
    cout << "Subtotal: RM" << subtotal << "\n";
    cout << "Discount: " << tierDisc * 100 << "%\n";
    cout << "Net Price: RM" << netPrice << "\nTax(6%): RM" << tax << "\nTOTAL: RM" << total << "\n";

    char confirm;
    cout << "\nConfirm order? (Y/N): ";
    cin >> confirm;
    if (confirm != 'Y' && confirm != 'y') {
    cout << "Order cancelled. Returning to main menu...\n";
    return;  // exit restaurantOrderingSystem without saving
}

    cout << "\n=========== MAYBEN' RECEIPT ===========\n";
    time_t now = time(0);
    tm *ltm = localtime(&now);
    cout << "Date: "
     << 1900 + ltm->tm_year << '-'
     << 1 + ltm->tm_mon << '-'
     << ltm->tm_mday << " "
     << setw(2) << setfill('0') << ltm->tm_hour << ":"
     << setw(2) << setfill('0') << ltm->tm_min << ":"
     << setw(2) << setfill('0') << ltm->tm_sec << '\n';
     cout << "=======================================\n";

    for(auto& l : receipt){
        cout << l.qty << " x " << l.item << " @ RM" << fixed << setprecision(2) << l.unitPrice << '\n';
    }
    cout << "---------------------------------------\n";
    cout << "Subtotal: RM" << subtotal << "\n";
    cout << "Discount: " << tierDisc * 100 << "%\n";
    cout << "Net Price: RM" << netPrice << "\nTax(6%): RM" << tax << "\n";
    cout << "---------------------------------------\n";
    cout << "TOTAL: RM" << total << "\n";
    cout << "---------------------------------------\n";
    cout << "\nYour order will arrive in 20 minutes. Thank you, " << custName << "!\n";

    saveMenu(menu);
    appendSalesReport(receipt, subtotal, tierDisc, netPrice, tax, total);

}
// ────────────────────────────────────────────────
//  Main driver  ⟵ NEW, 2025-06-23
// ────────────────────────────────────────────────
int main()
{
    // 🛠 Initialize menu with combo items once when system starts
    vector<FoodItem> preload;
    loadMenu(preload);
    initializeComboItems(preload);  // ✅ Ensures combos exist and are saved

    bool running = true;  // keep program alive until user chooses Exit

    while (running) {
        int choice;
        cout << "\n====== Welcome to MAYBEN FOOD EXPRESS ======\n\n\n"
                "1. Admin Login\n"
                "2. User Login\n"
                "3. Register as Admin\n"
                "4. Register as User\n"
                "0. Exit\n"
                "Choose: ";
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a number.\n";
            continue;
        }

        switch (choice) {
            case 1:
                if (loginAdmin())
                    adminPanel();
                break;

            case 2:
    if (loginUser()) {
        restaurantOrderingSystem();
    }
    break;
            case 3: registerAdmin(); break;
            case 4: registerUser(); break;
            case 0:
                cout << "Goodbye!\n";
                running = false;
                break;
            default:
                cout << "Invalid option.\n";
        }
    }
    return 0;
}
