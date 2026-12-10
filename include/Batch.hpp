// Batch.hpp
// MedFlow - Task 10 (Week 3): one batch = one lot of one medicine at one
// pharmacy, with one batch code and one expiry date.
// Matches the "batch" table (proposal section 11.1):
// id, medicine_id, pharmacy_id, batch_code, expiry_date, qty, version.

#ifndef MEDFLOW_BATCH_HPP
#define MEDFLOW_BATCH_HPP

#include <stdexcept>
#include <string>
#include <utility>

#include "Date.hpp"

namespace medflow {

class Batch {
public:
    Batch() = default;

    Batch(int id, int medicineId, int pharmacyId, std::string batchCode,
          Date expiryDate, int qty, int version = 0)
        : id_(id),
          medicineId_(medicineId),
          pharmacyId_(pharmacyId),
          batchCode_(std::move(batchCode)),
          expiryDate_(expiryDate),
          version_(version) {
        setQty(qty);
    }

    int id() const { return id_; }
    int medicineId() const { return medicineId_; }
    int pharmacyId() const { return pharmacyId_; }
    const std::string& batchCode() const { return batchCode_; }
    const Date& expiryDate() const { return expiryDate_; }
    int qty() const { return qty_; }

    // Goes up by 1 every time the batch changes (used for conflict checks).
    int version() const { return version_; }

    // A batch can still be sold on its expiry date; it is expired from the
    // next day on.
    bool isExpired(const Date& today) const { return today > expiryDate_; }

    // Days left until the expiry date (t_b in proposal 9.3).
    // 0 on the expiry date itself, negative once expired.
    long daysUntilExpiry(const Date& today) const {
        return Date::daysBetween(today, expiryDate_);
    }

    void setId(int id) { id_ = id; }
    void setMedicineId(int id) { medicineId_ = id; }
    void setPharmacyId(int id) { pharmacyId_ = id; }
    void setBatchCode(const std::string& code) { batchCode_ = code; }
    void setExpiryDate(const Date& date) { expiryDate_ = date; }
    void setVersion(int version) { version_ = version; }

    // Stock can never go below 0 (same rule as CHECK (qty >= 0) in the database).
    void setQty(int qty) {
        if (qty < 0) {
            throw std::invalid_argument("Batch quantity cannot be negative");
        }
        qty_ = qty;
    }

private:
    int id_ = 0;  // 0 = not saved in the database yet
    int medicineId_ = 0;
    int pharmacyId_ = 0;
    std::string batchCode_;
    Date expiryDate_;
    int qty_ = 0;
    int version_ = 0;
};

}  // namespace medflow

#endif  // MEDFLOW_BATCH_HPP
