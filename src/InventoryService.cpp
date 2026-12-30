// InventoryService.cpp
// MedFlow - Week 4: the rules for stock coming in and going out.
// Task 14: stock receipt.

#include "InventoryService.hpp"

#include <limits>
#include <stdexcept>
#include <string>

namespace medflow {

namespace {

// Stops wrong input before anything is sent to the database (FR-1.5).
void checkReceipt(const Batch& batch, const Date& today) {
    if (batch.batchCode().find_first_not_of(" \t") == std::string::npos) {
        throw std::invalid_argument("Batch code cannot be empty");
    }
    // A negative quantity is already refused by the Batch class itself.
    if (batch.qty() <= 0) {
        throw std::invalid_argument("Quantity must be more than 0");
    }
    if (batch.isExpired(today)) {
        throw std::invalid_argument("This batch already expired on " +
                                    batch.expiryDate().toString());
    }
}

}  // namespace

Batch InventoryService::receive(const Batch& batch, const Date& today) {
    checkReceipt(batch, today);

    // One receipt = one transaction: all of it is saved, or nothing.
    repo_.begin();
    try {
        int id = 0;
        Batch existing;
        if (repo_.findBatch(batch.pharmacyId(), batch.medicineId(), batch.batchCode(), existing)) {
            if (existing.expiryDate() != batch.expiryDate()) {
                throw std::invalid_argument("Batch " + batch.batchCode() +
                                            " already exists with expiry date " +
                                            existing.expiryDate().toString());
            }
            if (batch.qty() > std::numeric_limits<int>::max() - existing.qty()) {
                throw std::invalid_argument("Quantity is too large");
            }
            existing.setQty(existing.qty() + batch.qty());
            repo_.updateBatch(existing);
            id = existing.id();
        } else {
            id = repo_.addBatch(batch);
        }

        // Task 16 adds the RECEIVE row in stock_movement here, before commit().

        Batch saved;
        repo_.getBatch(id, saved);
        repo_.commit();
        return saved;
    } catch (...) {
        try {
            repo_.rollback();
        } catch (const RepositoryError&) {
            // The connection is gone, so PostgreSQL undoes everything itself.
        }
        throw;  // tell the caller what went wrong
    }
}

}  // namespace medflow
