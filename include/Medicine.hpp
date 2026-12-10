// Medicine.hpp
// MedFlow - Task 10 (Week 3): one medicine in the shared catalogue.
// Matches the "medicine" table (proposal section 11.1):
// id, name, strength, form, unit.
// Example: "Napa", "500 mg", "tablet", "strip".

#ifndef MEDFLOW_MEDICINE_HPP
#define MEDFLOW_MEDICINE_HPP

#include <string>
#include <utility>

namespace medflow {

class Medicine {
public:
    Medicine() = default;

    Medicine(int id, std::string name, std::string strength, std::string form, std::string unit)
        : id_(id),
          name_(std::move(name)),
          strength_(std::move(strength)),
          form_(std::move(form)),
          unit_(std::move(unit)) {}

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& strength() const { return strength_; }
    const std::string& form() const { return form_; }

    // The unit stock is counted in, e.g. "strip" or "bottle".
    const std::string& unit() const { return unit_; }

    // For the terminal, e.g. "Napa 500 mg tablet".
    std::string displayName() const { return name_ + " " + strength_ + " " + form_; }

    void setId(int id) { id_ = id; }
    void setName(const std::string& name) { name_ = name; }
    void setStrength(const std::string& strength) { strength_ = strength; }
    void setForm(const std::string& form) { form_ = form; }
    void setUnit(const std::string& unit) { unit_ = unit; }

private:
    int id_ = 0;  // 0 = not saved in the database yet
    std::string name_;
    std::string strength_;
    std::string form_;
    std::string unit_;
};

}  // namespace medflow

#endif  // MEDFLOW_MEDICINE_HPP
