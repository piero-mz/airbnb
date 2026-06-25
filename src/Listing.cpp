#include "Listing.h"
#include <sstream>
#include <iomanip>
using namespace std;

Listing::Listing()
    : id(0), name(""), host_id(0), host_name(""), neighbourhood(""),
      latitude(0.0), longitude(0.0), room_type(""), price(0.0),
      minimum_nights(1), number_of_reviews(0), review_scores_rating(0.0),
      availability_365(0), description(""), amenities("") {}

Listing::Listing(long long id, const std::string& name, long long host_id,
                 const std::string& neighbourhood, const std::string& room_type,
                 double price, int number_of_reviews, double rating,
                 int availability_365, int minimum_nights)
    : id(id), name(name), host_id(host_id), host_name(""),
      neighbourhood(neighbourhood), latitude(0.0), longitude(0.0),
      room_type(room_type), price(price), minimum_nights(minimum_nights),
      number_of_reviews(number_of_reviews), review_scores_rating(rating),
      availability_365(availability_365), description(""), amenities("") {}

void Listing::print() const {
    std::cout << "[ID: " << id << "] " << name
              << " | Barrio: " << neighbourhood
              << " | Tipo: " << room_type
              << " | Precio: $" << std::fixed << std::setprecision(2) << price
              << " | Rating: " << review_scores_rating
              << " | Reviews: " << number_of_reviews
              << " | Disp: " << availability_365 << " dias\n";
}

std::string Listing::toCSV() const {
    std::ostringstream oss;
    oss << id << "," << name << "," << host_id << "," << neighbourhood << ","
        << room_type << "," << price << "," << number_of_reviews << ","
        << review_scores_rating << "," << availability_365 << "," << minimum_nights;
    return oss.str();
}
