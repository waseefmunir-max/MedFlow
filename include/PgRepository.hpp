// PgRepository.hpp
// MedFlow - Task 12 (Week 3): IRepository for the shared PostgreSQL server.
//
// Task 12 (this file): connect, transactions, and medicine CRUD.
// Task 13 (later):     pharmacy and batch CRUD. Until then those methods
//                      throw RepositoryError("... not implemented yet").
//
// Every SQL call uses PQexecParams with $1, $2 ... placeholders, so a value
// typed by the user is never pasted into the SQL text (no SQL injection).

#ifndef MEDFLOW_PGREPOSITORY_HPP
#define MEDFLOW_PGREPOSITORY_HPP

#include "IRepository.hpp"

#include <libpq-fe.h>

#include <string>
#include <vector>

namespace medflow {

class PgRepository : public IRepository {
public:
    // conninfo examples:
    //   "dbname=medflow"                       (this laptop, no password)
    //   "host=192.168.0.10 port=5432 dbname=medflow user=medflow password=..."
    // Throws RepositoryError if the connection fails.
    explicit PgRepository(const std::string& conninfo);
    ~PgRepository() override;

    // ---------- Transactions ----------
    void begin() override;
    void commit() override;
    void rollback() override;

    // ---------- Medicine (task 12) ----------
    int addMedicine(const Medicine& medicine) override;
    bool getMedicine(int id, Medicine& out) override;
    std::vector<Medicine> listMedicines() override;
    std::vector<Medicine> searchMedicines(const std::string& namePart) override;
    void updateMedicine(const Medicine& medicine) override;

    // ---------- Pharmacy (task 13) ----------
    bool getPharmacy(int id, Pharmacy& out) override;
    std::vector<Pharmacy> listPharmacies() override;

    // ---------- Batch (task 13) ----------
    int addBatch(const Batch& batch) override;
    bool getBatch(int id, Batch& out) override;
    bool findBatch(int pharmacyId, int medicineId,
                   const std::string& batchCode, Batch& out) override;
    std::vector<Batch> listBatches(int pharmacyId, int medicineId) override;
    void updateBatch(const Batch& batch) override;

private:
    PGconn* conn_ = nullptr;
};

}  // namespace medflow

#endif  // MEDFLOW_PGREPOSITORY_HPP
