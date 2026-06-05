#ifndef CALENDAR_ENTRY_H
#define CALENDAR_ENTRY_H

#include <string>

// Registro diario de disponibilidad/precio de un listing (calendar.csv)
struct CalendarEntry {
    long long listing_id;
    std::string date;      // "YYYY-MM-DD"
    bool available;        // 't' = true, 'f' = false
    double price;          // puede ser 0 si no disponible (BA no tiene precio)
    double adjusted_price;
    int minimum_nights;
    int maximum_nights;

    CalendarEntry()
        : listing_id(0), available(false), price(0.0),
          adjusted_price(0.0), minimum_nights(0), maximum_nights(0) {}
};

#endif
