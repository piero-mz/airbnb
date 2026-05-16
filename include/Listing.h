#ifndef LISTING_H
#define LISTING_H

#include <string>
#include <iostream>

class Listing {
public:
    long long id;
    std::string name;
    long long host_id;
    std::string host_name;
    std::string neighbourhood;
    double latitude;
    double longitude;
    std::string room_type;
    double price;
    int minimum_nights;
    int number_of_reviews;
    double review_scores_rating;
    int availability_365;
    std::string description;
    std::string amenities;

    Listing();
    Listing(long long id, const std::string& name, long long host_id,
            const std::string& neighbourhood, const std::string& room_type,
            double price, int number_of_reviews, double rating,
            int availability_365, int minimum_nights);

    void print() const;
    std::string toCSV() const;
};

#endif
