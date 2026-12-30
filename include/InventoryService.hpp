// InventoryService.hpp
// MedFlow - Week 4: the rules for stock coming in and going out.
//
// Task 14 (this file): receive() - stock receipt.
// Task 15 (later):     FEFO sales.
// Task 16 (later):     every receipt and sale also adds a stock_movement row.
//
// The service only knows IRepository, not PostgreSQL. So the same code will
// work online (PgRepository) and offline (SqliteRepository, Week 9).

#ifndef MEDFLOW_INVENTORYSERVICE_HPP
#define MEDFLOW_INVENTORYSERVICE_HPP

#include "Batch.hpp"
#include "Date.hpp"
#include "IRepository.hpp"

namespace medflow {

class InventoryService {
public:
    // The repository must stay alive as long as the service is used.
    explicit InventoryService(IRepository& repo) : repo_(repo) {}

    // Receives new stock (FR-1.4 to FR-1.6).
    //   `batch` needs: medicine id, pharmacy id, batch code, expiry date and
    //   the received quantity. Its own id is ignored.
    //
    //   - New batch code: a new batch is saved.
    //   - Same code and same expiry date: the quantity is added to that batch.
    //   - Same code but another expiry date: refused.
    //
    // Returns the batch as it is now in the database (id and total quantity).
    // Throws std::invalid_argument if the input is wrong, and RepositoryError
    // if the database refuses it. In both cases nothing is saved.
    Batch receive(const Batch& batch, const Date& today = Date::today());

private:
    IRepository& repo_;
};

}  // namespace medflow

#endif  // MEDFLOW_INVENTORYSERVICE_HPP
