// Pharmacy.hpp
// MedFlow - Task 10 (Week 3): one pharmacy. Matches the "pharmacy" table
// (proposal section 11.1): id, name, zone, lead_time_days.

#ifndef MEDFLOW_PHARMACY_HPP
#define MEDFLOW_PHARMACY_HPP

#include <stdexcept>
#include <string>
#include <utility>

namespace medflow {

class Pharmacy {
public:
    Pharmacy() = default;

    Pharmacy(int id, std::string name, std::string zone, int leadTimeDays)
        : id_(id), name_(std::move(name)), zone_(std::move(zone)) {
        setLeadTimeDays(leadTimeDays);
    }

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& zone() const { return zone_; }

    // Days the supplier needs to deliver new stock (L in proposal 9.3).
    int leadTimeDays() const { return leadTimeDays_; }

    void setId(int id) { id_ = id; }
    void setName(const std::string& name) { name_ = name; }
    void setZone(const std::string& zone) { zone_ = zone; }

    void setLeadTimeDays(int days) {
        if (days < 0) {
            throw std::invalid_argument("Lead time cannot be negative");
        }
        leadTimeDays_ = days;
    }

private:
    int id_ = 0;  // 0 = not saved in the database yet
    std::string name_;
    std::string zone_;
    int leadTimeDays_ = 0;
};

}  // namespace medflow

#endif  // MEDFLOW_PHARMACY_HPP
