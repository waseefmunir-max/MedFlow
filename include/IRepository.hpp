// IRepository.hpp
// MedFlow - Task 11 (Week 3): the abstract repository interface.
//
// What this is:
//   A list of every database operation the services need, with no code inside.
//   PgRepository (shared PostgreSQL server) and, later, SqliteRepository
//   (local offline cache) both implement it. The services only ever use
//   IRepository, so the same service code runs online and offline
//   (proposal section 9.1).
//
// Why Medicine, Pharmacy and Batch are only declared here:
//   The interface only needs to know that these classes exist, not what is
//   inside them. So this file compiles before task 10 is finished, and any
//   change inside those classes never forces a change here.
//
// Rules for every implementation:
//   - Every method throws RepositoryError when the database call fails.
//   - Several writes that belong together go between begin() and commit().
//     If anything throws, the caller calls rollback() and nothing is saved.

#ifndef MEDFLOW_IREPOSITORY_HPP
#define MEDFLOW_IREPOSITORY_HPP

#include <stdexcept>
#include <string>
#include <vector>

namespace medflow {

class Medicine;  // task 10: domain class, table "medicine"
class Pharmacy;  // task 10: domain class, table "pharmacy"
class Batch;     // task 10: domain class, table "batch"

// Thrown by any repository method when the database call fails.
class RepositoryError : public std::runtime_error {
public:
    explicit RepositoryError(const std::string& message)
        : std::runtime_error(message) {}
};

class IRepository {
public:
    virtual ~IRepository() = default;

    IRepository(const IRepository&) = delete;
    IRepository& operator=(const IRepository&) = delete;

    // ---------- Transactions ----------
    // One receipt or one sale = one transaction: all of it is saved, or none.
    virtual void begin() = 0;
    virtual void commit() = 0;
    virtual void rollback() = 0;

    // ---------- Medicine (shared catalogue) ----------
    // Adds a medicine and returns its new id.
    // Throws if the same name + strength + form already exists (FR-1.2).
    virtual int addMedicine(const Medicine& medicine) = 0;

    // Fills `out` and returns true if the id exists, otherwise returns false.
    virtual bool getMedicine(int id, Medicine& out) = 0;

    virtual std::vector<Medicine> listMedicines() = 0;

    // Case-insensitive search by part of the name, e.g. "nap" finds "Napa".
    virtual std::vector<Medicine> searchMedicines(const std::string& namePart) = 0;

    virtual void updateMedicine(const Medicine& medicine) = 0;
    // No deleteMedicine on purpose: stock_movement rows point to medicines,
    // and every movement must stay traceable (NFR-8).

    // ---------- Pharmacy ----------
    // Read only: pharmacies are created by the SQL scripts, not from the menu.
    virtual bool getPharmacy(int id, Pharmacy& out) = 0;
    virtual std::vector<Pharmacy> listPharmacies() = 0;

    // ---------- Batch ----------
    // Adds a batch and returns its new id. Quantity must be >= 0.
    virtual int addBatch(const Batch& batch) = 0;

    virtual bool getBatch(int id, Batch& out) = 0;

    // Finds the batch with this code for one medicine at one pharmacy.
    // Used by stock receipt to add to an existing batch (FR-1.6).
    virtual bool findBatch(int pharmacyId, int medicineId,
                           const std::string& batchCode, Batch& out) = 0;

    // All batches of one medicine at one pharmacy, earliest expiry first
    // (FEFO order). Used by FEFO sales.
    virtual std::vector<Batch> listBatches(int pharmacyId, int medicineId) = 0;

    // Saves a changed batch, usually a new quantity after a receipt or sale.
    // Throws if the quantity would go below 0.
    virtual void updateBatch(const Batch& batch) = 0;

protected:
    IRepository() = default;
};

}  // namespace medflow

#endif  // MEDFLOW_IREPOSITORY_HPP
