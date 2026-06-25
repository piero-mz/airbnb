#include "Review.h"
#include <iostream>
using namespace std;

Review::Review()
    : listing_id(0), id(0), date(""), reviewer_id(0),
      reviewer_name(""), comments("") {}

Review::Review(long long listing_id, long long id, const std::string& date,
               const std::string& comments)
    : listing_id(listing_id), id(id), date(date), reviewer_id(0),
      reviewer_name(""), comments(comments) {}

void Review::print() const {
    std::cout << "[Listing " << listing_id << "] (" << date << "): "
              << comments.substr(0, 80)
              << (comments.length() > 80 ? "..." : "") << "\n";
}
