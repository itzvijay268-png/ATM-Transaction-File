#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <sstream>
#include <ctime>
#include <stdexcept>
#include <cstdlib>
using namespace std;

const double SAVINGS_MIN_BALANCE = 1000.0;
const double CURRENT_MIN_BALANCE = 500.0;
const double SAVINGS_DAILY_LIMIT = 25000.0;
const double CURRENT_DAILY_LIMIT = 50000.0;

string getDate()
{
    time_t now = time(0);
    tm *localTime = localtime(&now);
    char date[20];
    strftime(date, sizeof(date), "%Y-%m-%d", localTime);
    return date;
}

class CurrentAcc;

class SavingsAcc
{
private:
    int accountNo;
    string name;
    double balance;
    double transferredToday;
    string lastTransferDate;

public:
    SavingsAcc(int no = 0, string n = "", double b = 0)
    {
        accountNo = no;
        name = n;
        balance = b;
        transferredToday = 0;
        lastTransferDate = getDate();
    }

    int getAccountNo() const
    {
        return accountNo;
    }

    void display() const
    {
        cout << left << setw(12) << accountNo
             << setw(20) << name
             << "Rs. " << fixed << setprecision(2) << balance << endl;
    }

    friend void transfer(SavingsAcc &, CurrentAcc &, double, bool);
};

class CurrentAcc
{
private:
    int accountNo;
    string name;
    double balance;
    double transferredToday;
    string lastTransferDate;

public:
    CurrentAcc(int no = 0, string n = "", double b = 0)
    {
        accountNo = no;
        name = n;
        balance = b;
        transferredToday = 0;
        lastTransferDate = getDate();
    }

    int getAccountNo() const
    {
        return accountNo;
    }

    void display() const
    {
        cout << left << setw(12) << accountNo
             << setw(20) << name
             << "Rs. " << fixed << setprecision(2) << balance << endl;
    }

    friend void transfer(SavingsAcc &, CurrentAcc &, double, bool);
};

void saveTransaction(int from, int to, double amount, const string &status)
{
    ofstream file("ledger.txt", ios::app);

    if (!file)
        throw runtime_error("Unable to open ledger file.");

    file << getDate() << "|"
         << from << "|"
         << to << "|"
         << fixed << setprecision(2) << amount << "|"
         << status << endl;

    file.close();
}

void transfer(SavingsAcc &savings, CurrentAcc &current, double amount, bool savingsToCurrent)
{
    int from, to;
    string status;

    if (savingsToCurrent)
    {
        from = savings.accountNo;
        to = current.accountNo;
    }
    else
    {
        from = current.accountNo;
        to = savings.accountNo;
    }

    try
    {
        if (amount <= 0)
            throw invalid_argument("Amount must be greater than zero.");

        string today = getDate();

        if (savings.lastTransferDate != today)
        {
            savings.transferredToday = 0;
            savings.lastTransferDate = today;
        }

        if (current.lastTransferDate != today)
        {
            current.transferredToday = 0;
            current.lastTransferDate = today;
        }

        // Validate the transfer before changing either account balance.
        if (savingsToCurrent)
        {
            if (savings.balance - amount < SAVINGS_MIN_BALANCE)
                throw runtime_error("Savings account minimum balance must be maintained.");
            if (savings.transferredToday + amount > SAVINGS_DAILY_LIMIT)
                throw runtime_error("Savings account daily transfer limit exceeded.");
        }
        else
        {
            if (current.balance - amount < CURRENT_MIN_BALANCE)
                throw runtime_error("Current account minimum balance must be maintained.");
            if (current.transferredToday + amount > CURRENT_DAILY_LIMIT)
                throw runtime_error("Current account daily transfer limit exceeded.");
        }

        // Record success before changing balances. If the ledger is unavailable,
        // the transfer is not applied.
        saveTransaction(from, to, amount, "SUCCESS");

        if (savingsToCurrent)
        {
            savings.balance -= amount;
            current.balance += amount;
            savings.transferredToday += amount;
        }
        else
        {
            current.balance -= amount;
            savings.balance += amount;
            current.transferredToday += amount;
        }

        cout << "\nTransfer successful.\n";
    }
    catch (const exception &e)
    {
        status = "FAILED";
        try
        {
            saveTransaction(from, to, amount, status);
        }
        catch (...)
        {
            cout << "Could not save transaction in ledger.\n";
        }
        cout << "\nTransfer failed: " << e.what() << endl;
    }
}

void showStatement(int accountNo)
{
    ifstream file("ledger.txt");

    if (!file)
    {
        cout << "\nNo transaction record found.\n";
        return;
    }

    string line;
    bool found = false;

    cout << "\nStatement for Account No. " << accountNo << "\n";
    cout << "Date       From        To          Amount       Status\n";
    cout << "------------------------------------------------------------\n";

    while (getline(file, line))
    {
        stringstream ss(line);
        string date, from, to, amount, status;

        getline(ss, date, '|');
        getline(ss, from, '|');
        getline(ss, to, '|');
        getline(ss, amount, '|');
        getline(ss, status, '|');

        if (atoi(from.c_str()) == accountNo || atoi(to.c_str()) == accountNo)
        {
            cout << left << setw(11) << date
                 << setw(12) << from
                 << setw(12) << to
                 << setw(13) << amount
                 << status << endl;
            found = true;
        }
    }

    if (!found)
        cout << "No transactions for this account.\n";

    file.close();
}

int main()
{
    SavingsAcc savings[2] = {
        SavingsAcc(1001, "Aman", 30000),
        SavingsAcc(1002, "Rohit", 20000)
    };

    CurrentAcc current[2] = {
        CurrentAcc(2001, "Rahul", 40000),
        CurrentAcc(2002, "Karan", 35000)
    };

    int choice = 0;

    do
    {
        cout << "\n===== BANK FUND TRANSFER SYSTEM =====\n";
        cout << "1. Show all accounts\n";
        cout << "2. Transfer from Savings to Current\n";
        cout << "3. Transfer from Current to Savings\n";
        cout << "4. View account statement\n";
        cout << "5. Exit\n";
        cout << "Enter your choice: ";
        cin >> choice;

        try
        {
            if (!cin)
                throw runtime_error("Invalid input. Please enter a number.");

            if (choice == 1)
            {
                cout << "\nSAVINGS ACCOUNTS\n";
                cout << left << setw(12) << "Account No."
                     << setw(20) << "Name" << "Balance\n";
                for (int i = 0; i < 2; i++)
                    savings[i].display();

                cout << "\nCURRENT ACCOUNTS\n";
                cout << left << setw(12) << "Account No."
                     << setw(20) << "Name" << "Balance\n";
                for (int i = 0; i < 2; i++)
                    current[i].display();
            }
            else if (choice == 2 || choice == 3)
            {
                int savingsNo, currentNo;
                double amount;

                cout << "Enter Savings Account Number: ";
                cin >> savingsNo;
                if (!cin)
                    throw runtime_error("Invalid Savings account number.");

                cout << "Enter Current Account Number: ";
                cin >> currentNo;
                if (!cin)
                    throw runtime_error("Invalid Current account number.");

                cout << "Enter amount to transfer: ";
                cin >> amount;
                if (!cin)
                    throw runtime_error("Invalid transfer amount.");

                int sIndex = -1, cIndex = -1;

                for (int i = 0; i < 2; i++)
                {
                    if (savings[i].getAccountNo() == savingsNo)
                        sIndex = i;
                    if (current[i].getAccountNo() == currentNo)
                        cIndex = i;
                }

                if (sIndex == -1 || cIndex == -1)
                    throw runtime_error("Account number not found.");

                transfer(savings[sIndex], current[cIndex], amount, choice == 2);
            }
            else if (choice == 4)
            {
                int accountNo;
                cout << "Enter account number: ";
                cin >> accountNo;
                if (!cin)
                    throw runtime_error("Invalid account number.");
                showStatement(accountNo);
            }
            else if (choice == 5)
            {
                cout << "Thank you for using the banking system.\n";
            }
            else
            {
                cout << "Invalid choice. Try again.\n";
            }
        }
        catch (const exception &e)
        {
            cout << "Error: " << e.what() << endl;
            cin.clear();
            cin.ignore(10000, '\n');
        }

    } while (choice != 5);

    return 0;
}
