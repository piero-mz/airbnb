#ifndef REVIEW_H
#define REVIEW_H

#include <string>

class Review {
public:
    long long listing_id;
    long long id;
    std::string date;
    long long reviewer_id;
    std::string reviewer_name;
    std::string comments;

    Review();
    Review(long long listing_id, long long id, const std::string& date,
           const std::string& comments);

    void print() const;
};

#endif
