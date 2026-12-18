#pragma once
#include "Calendar.h"
#include "Stops.h"

namespace nl::term {
struct Product {
    Stop store;
    const char* name;
    int cents, bonus;
};
inline constexpr Product menu[] = {{Stop::Dicos, "脆皮炸鸡", 1250, 300},
                                   {Stop::Dicos, "双鸡堡套餐", 2190, 600},
                                   {Stop::Coffee, "冰美式", 990, 300},
                                   {Stop::Coffee, "生椰拿铁", 1390, 500}};

// The red-star kiosk has both food and coffee. Delivery parcels always
// belong to the particular branch printed on the order.
constexpr bool serves(Stop counter, Stop product) {
    return (counter == Stop::Dicos && (product == Stop::Dicos || product == Stop::Coffee)) ||
           (counter == Stop::Coffee && product == Stop::Coffee);
}

struct Order {
    Stop seller, recipient;
    const char* parcel;
    int pay;
};
inline constexpr Order orders[] = {{Stop::Dicos, Stop::Library, "自习室的午餐", 1400},
                                   {Stop::Coffee, Stop::Mingde, "课间咖啡", 1600},
                                   {Stop::Dicos, Stop::Gate, "给门岗带饭", 900}};
inline constexpr int minutesToDeliver = 45;
inline constexpr int menuSize = int(std::size(menu)), orderCount = int(std::size(orders));
inline constexpr int libraryPay = menuSize + orderCount;

struct Receipt {
    int kind = -1, amount = 0, day = 0, minute = 0;
    const char* label() const;
};

enum class Payment {
    Paid,
    WrongStore,
    Insufficient,
    AlreadyBought,
    Invalid
};
enum class Delivery {
    Accepted,
    Collected,
    Delivered,
    TooLate,
    WrongStop,
    Busy,
    Done,
    Expired,
    Full,
    Invalid
};
enum class Shelving {
    Wrong,
    Sorted,
    Finished,
    Full,
    Closed,
    Invalid
};

struct Courier {
    int active = -1, deadline = -1, done = 0;
    bool picked = false;
    bool busy() const { return active >= 0 && active < orderCount; }
    bool finished(int i) const { return i >= 0 && i < orderCount && (done & (1 << i)); }
    Stop goal() const;
    bool expire(int minute);
    void cancel();
};

struct LibraryShift {
    int sorted = 0, errors = 0;
    bool complete() const { return sorted == 15; }
    int shelfNumber(int day, int index) const;
    int nextBook(int day) const;
    int pay() const { return 2000 - errors * 100; }
};

struct CampusCard {
    static constexpr int cap = 9999999;
    int balance = 8800;
    std::array<Receipt, 6> history{};
    std::array<int, 2> purchases{-1, -1};
    Courier courier;
    LibraryShift shift;

    int bonus(int category) const;
    Payment buy(int item, Moment now, Stop here);
    Delivery deliver(int id, Moment now, Stop here);
    Shelving sort(int book, Moment now, bool inLibrary);
    void newDay();
    bool valid(Moment now) const;

private:
    bool post(int kind, int cents, Moment now);
};
} // namespace nl::term
