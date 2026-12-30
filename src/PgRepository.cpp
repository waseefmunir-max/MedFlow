// PgRepository.cpp
// MedFlow - Week 3: PostgreSQL repository.
// Task 12: connection, transactions, medicine CRUD.
// Task 13: pharmacy and batch CRUD.

#include "PgRepository.hpp"

#include "Batch.hpp"
#include "Medicine.hpp"
#include "Pharmacy.hpp"

#include <memory>
#include <string>
#include <vector>

namespace medflow {

namespace {

// Frees a PGresult automatically when it goes out of scope, so we never
// forget PQclear, even when an exception is thrown.
struct ResultDeleter {
    void operator()(PGresult* r) const { PQclear(r); }
};
using Result = std::unique_ptr<PGresult, ResultDeleter>;

// Runs one SQL statement with $1, $2 ... parameters and returns the result.
// It does not check for errors; run() below does that.
Result exec(PGconn* conn, const std::string& sql, const std::vector<std::string>& params) {
    std::vector<const char*> values;
    for (const std::string& p : params) {
        values.push_back(p.c_str());
    }
    return Result(PQexecParams(conn, sql.c_str(), static_cast<int>(values.size()),
                               nullptr, values.empty() ? nullptr : values.data(),
                               nullptr, nullptr, 0));
}

// PostgreSQL's 5-character error code, e.g. "23505" = UNIQUE rule broken.
std::string sqlState(const PGresult* res) {
    const char* state = res ? PQresultErrorField(res, PG_DIAG_SQLSTATE) : nullptr;
    return state ? state : "";
}

bool failed(const Result& res, ExecStatusType expected) {
    return !res || PQresultStatus(res.get()) != expected;
}

// Like exec(), but throws RepositoryError with PostgreSQL's own message
// if the statement fails.
// `expected` is PGRES_TUPLES_OK when rows come back (SELECT, RETURNING)
// and PGRES_COMMAND_OK otherwise (BEGIN, UPDATE ...).
Result run(PGconn* conn, const std::string& sql,
           const std::vector<std::string>& params, ExecStatusType expected) {
    Result res = exec(conn, sql, params);
    if (failed(res, expected)) {
        throw RepositoryError("Database error: " + std::string(PQerrorMessage(conn)));
    }
    return res;
}

// Builds a Medicine from row `row` of a result with the columns
// id, name, strength, form, unit (in that order).
Medicine medicineFromRow(PGresult* res, int row) {
    return Medicine(std::stoi(PQgetvalue(res, row, 0)),
                    PQgetvalue(res, row, 1),
                    PQgetvalue(res, row, 2),
                    PQgetvalue(res, row, 3),
                    PQgetvalue(res, row, 4));
}

std::vector<Medicine> medicinesFrom(PGresult* res) {
    std::vector<Medicine> list;
    for (int row = 0; row < PQntuples(res); ++row) {
        list.push_back(medicineFromRow(res, row));
    }
    return list;
}

// Builds a Pharmacy from row `row` of a result with the columns
// id, name, zone, lead_time_days (in that order).
Pharmacy pharmacyFromRow(PGresult* res, int row) {
    return Pharmacy(std::stoi(PQgetvalue(res, row, 0)),
                    PQgetvalue(res, row, 1),
                    PQgetvalue(res, row, 2),
                    std::stoi(PQgetvalue(res, row, 3)));
}

// The columns every batch SELECT asks for, in the order batchFromRow reads them.
// to_char makes the date always come back as YYYY-MM-DD, whatever the
// server's date style is set to.
const std::string kBatchColumns =
    "id, medicine_id, pharmacy_id, batch_code, "
    "to_char(expiry_date, 'YYYY-MM-DD'), qty, version";

Batch batchFromRow(PGresult* res, int row) {
    return Batch(std::stoi(PQgetvalue(res, row, 0)),
                 std::stoi(PQgetvalue(res, row, 1)),
                 std::stoi(PQgetvalue(res, row, 2)),
                 PQgetvalue(res, row, 3),
                 Date::parse(PQgetvalue(res, row, 4)),
                 std::stoi(PQgetvalue(res, row, 5)),
                 std::stoi(PQgetvalue(res, row, 6)));
}

std::vector<Batch> batchesFrom(PGresult* res) {
    std::vector<Batch> list;
    for (int row = 0; row < PQntuples(res); ++row) {
        list.push_back(batchFromRow(res, row));
    }
    return list;
}

// Turns the usual batch mistakes into clear messages.
[[noreturn]] void throwBatchError(const PGresult* res, PGconn* conn, const Batch& b) {
    const std::string state = sqlState(res);
    if (state == "23505") {  // UNIQUE (pharmacy_id, medicine_id, batch_code)
        throw RepositoryError("Batch " + b.batchCode() +
                              " already exists for this medicine at this pharmacy");
    }
    if (state == "23503") {  // FOREIGN KEY
        throw RepositoryError("No medicine with id " + std::to_string(b.medicineId()) +
                              " or no pharmacy with id " + std::to_string(b.pharmacyId()));
    }
    if (state == "23514") {  // CHECK (qty >= 0)
        throw RepositoryError("Batch quantity cannot be negative");
    }
    throw RepositoryError("Database error: " + std::string(PQerrorMessage(conn)));
}

}  // namespace

// ---------- Connection ----------

PgRepository::PgRepository(const std::string& conninfo)
    : conn_(PQconnectdb(conninfo.c_str())) {
    if (PQstatus(conn_) != CONNECTION_OK) {
        std::string message = PQerrorMessage(conn_);
        PQfinish(conn_);
        conn_ = nullptr;
        throw RepositoryError("Cannot connect to PostgreSQL: " + message);
    }
}

PgRepository::~PgRepository() {
    PQfinish(conn_);  // safe even if conn_ is nullptr
}

// ---------- Transactions ----------

void PgRepository::begin() { run(conn_, "BEGIN", {}, PGRES_COMMAND_OK); }
void PgRepository::commit() { run(conn_, "COMMIT", {}, PGRES_COMMAND_OK); }
void PgRepository::rollback() { run(conn_, "ROLLBACK", {}, PGRES_COMMAND_OK); }

// ---------- Medicine ----------

int PgRepository::addMedicine(const Medicine& m) {
    Result res = exec(conn_,
                      "INSERT INTO medicine (name, strength, form, unit) "
                      "VALUES ($1, $2, $3, $4) RETURNING id",
                      {m.name(), m.strength(), m.form(), m.unit()});
    if (failed(res, PGRES_TUPLES_OK)) {
        // The most common mistake gets a clear message (FR-1.2).
        if (sqlState(res.get()) == "23505") {
            throw RepositoryError("Medicine already exists: " + m.displayName());
        }
        throw RepositoryError("Database error: " + std::string(PQerrorMessage(conn_)));
    }
    return std::stoi(PQgetvalue(res.get(), 0, 0));
}

bool PgRepository::getMedicine(int id, Medicine& out) {
    Result res = run(conn_,
                     "SELECT id, name, strength, form, unit FROM medicine WHERE id = $1",
                     {std::to_string(id)}, PGRES_TUPLES_OK);
    if (PQntuples(res.get()) == 0) {
        return false;
    }
    out = medicineFromRow(res.get(), 0);
    return true;
}

std::vector<Medicine> PgRepository::listMedicines() {
    Result res = run(conn_,
                     "SELECT id, name, strength, form, unit FROM medicine "
                     "ORDER BY name, strength, form",
                     {}, PGRES_TUPLES_OK);
    return medicinesFrom(res.get());
}

std::vector<Medicine> PgRepository::searchMedicines(const std::string& namePart) {
    // strpos + lower = "contains, ignoring case". Unlike LIKE, characters
    // such as % or _ in the search text are treated as normal letters.
    Result res = run(conn_,
                     "SELECT id, name, strength, form, unit FROM medicine "
                     "WHERE strpos(lower(name), lower($1)) > 0 "
                     "ORDER BY name, strength, form",
                     {namePart}, PGRES_TUPLES_OK);
    return medicinesFrom(res.get());
}

void PgRepository::updateMedicine(const Medicine& m) {
    Result res = exec(conn_,
                      "UPDATE medicine SET name = $1, strength = $2, form = $3, unit = $4 "
                      "WHERE id = $5",
                      {m.name(), m.strength(), m.form(), m.unit(), std::to_string(m.id())});
    if (failed(res, PGRES_COMMAND_OK)) {
        if (sqlState(res.get()) == "23505") {
            throw RepositoryError("Medicine already exists: " + m.displayName());
        }
        throw RepositoryError("Database error: " + std::string(PQerrorMessage(conn_)));
    }
    if (std::string(PQcmdTuples(res.get())) == "0") {
        throw RepositoryError("No medicine with id " + std::to_string(m.id()));
    }
}

// ---------- Pharmacy (task 13) ----------
// Read only: pharmacies are created by the SQL scripts, not from the menu.

bool PgRepository::getPharmacy(int id, Pharmacy& out) {
    Result res = run(conn_,
                     "SELECT id, name, zone, lead_time_days FROM pharmacy WHERE id = $1",
                     {std::to_string(id)}, PGRES_TUPLES_OK);
    if (PQntuples(res.get()) == 0) {
        return false;
    }
    out = pharmacyFromRow(res.get(), 0);
    return true;
}

std::vector<Pharmacy> PgRepository::listPharmacies() {
    Result res = run(conn_,
                     "SELECT id, name, zone, lead_time_days FROM pharmacy ORDER BY id",
                     {}, PGRES_TUPLES_OK);
    std::vector<Pharmacy> list;
    for (int row = 0; row < PQntuples(res.get()); ++row) {
        list.push_back(pharmacyFromRow(res.get(), row));
    }
    return list;
}

// ---------- Batch (task 13) ----------

int PgRepository::addBatch(const Batch& b) {
    Result res = exec(conn_,
                      "INSERT INTO batch (medicine_id, pharmacy_id, batch_code, "
                      "expiry_date, qty, version) "
                      "VALUES ($1, $2, $3, $4, $5, $6) RETURNING id",
                      {std::to_string(b.medicineId()), std::to_string(b.pharmacyId()),
                       b.batchCode(), b.expiryDate().toString(),
                       std::to_string(b.qty()), std::to_string(b.version())});
    if (failed(res, PGRES_TUPLES_OK)) {
        throwBatchError(res.get(), conn_, b);
    }
    return std::stoi(PQgetvalue(res.get(), 0, 0));
}

bool PgRepository::getBatch(int id, Batch& out) {
    Result res = run(conn_, "SELECT " + kBatchColumns + " FROM batch WHERE id = $1",
                     {std::to_string(id)}, PGRES_TUPLES_OK);
    if (PQntuples(res.get()) == 0) {
        return false;
    }
    out = batchFromRow(res.get(), 0);
    return true;
}

bool PgRepository::findBatch(int pharmacyId, int medicineId,
                             const std::string& batchCode, Batch& out) {
    Result res = run(conn_,
                     "SELECT " + kBatchColumns + " FROM batch "
                     "WHERE pharmacy_id = $1 AND medicine_id = $2 AND batch_code = $3",
                     {std::to_string(pharmacyId), std::to_string(medicineId), batchCode},
                     PGRES_TUPLES_OK);
    if (PQntuples(res.get()) == 0) {
        return false;
    }
    out = batchFromRow(res.get(), 0);
    return true;
}

std::vector<Batch> PgRepository::listBatches(int pharmacyId, int medicineId) {
    // FEFO order: the batch that expires first comes first.
    Result res = run(conn_,
                     "SELECT " + kBatchColumns + " FROM batch "
                     "WHERE pharmacy_id = $1 AND medicine_id = $2 "
                     "ORDER BY expiry_date, id",
                     {std::to_string(pharmacyId), std::to_string(medicineId)},
                     PGRES_TUPLES_OK);
    return batchesFrom(res.get());
}

void PgRepository::updateBatch(const Batch& b) {
    // version goes up by 1 on every change (used for conflict checks later).
    Result res = exec(conn_,
                      "UPDATE batch SET medicine_id = $1, pharmacy_id = $2, batch_code = $3, "
                      "expiry_date = $4, qty = $5, version = version + 1 "
                      "WHERE id = $6",
                      {std::to_string(b.medicineId()), std::to_string(b.pharmacyId()),
                       b.batchCode(), b.expiryDate().toString(),
                       std::to_string(b.qty()), std::to_string(b.id())});
    if (failed(res, PGRES_COMMAND_OK)) {
        throwBatchError(res.get(), conn_, b);
    }
    if (std::string(PQcmdTuples(res.get())) == "0") {
        throw RepositoryError("No batch with id " + std::to_string(b.id()));
    }
}

}  // namespace medflow
