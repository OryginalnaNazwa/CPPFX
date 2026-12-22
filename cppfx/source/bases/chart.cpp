#include "../../include/CPPFX/bases/chart.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <algorithm>  // for find
#include <iterator>   // for distance
#include <stdexcept>  // for out_of_range

using namespace CPPFX;

void Chart::AddElement(const std::string& label, double value) {
    labels.push_back(label);
    values.push_back(value);
}

void Chart::AddElement(double value) {
    values.push_back(value);
}

double Chart::GetElement(const std::string& label) const {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        return values[index];
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to get element");
}

double Chart::GetElement(int index) const {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot get element");
    } else return values[index];
}

void Chart::SetElement(const std::string& label, double newValue) {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        values[index] = newValue;
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to set element");
}

void Chart::SetElement(int index, double newValue) {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot set element");
    } else values[index] = newValue;
}

void Chart::RemoveElement(const std::string& label) {
    auto it = std::find(labels.begin(), labels.end(), label);
    if (it != labels.end()) {
        size_t index = std::distance(labels.begin(), it);
        values.erase(values.begin() + index);
        labels.erase(it);
    } else CPPFX_THROW(std::out_of_range, "There is no label " + label + " - unable to remove element");
}

void Chart::RemoveElement(int index) {
    if (index < 0 || size_t(index) >= values.size()) {
        CPPFX_THROW(std::out_of_range, "Invalid index - cannot remove element");
    } else {
        values.erase(values.begin() + index);
        if (size_t(index) < labels.size()) {
            labels.erase(labels.begin() + index);
        }
    }
}

size_t Chart::GetLabelsSize() const {
    return labels.size();
}

size_t Chart::GetValuesSize() const {
    return values.size();
}

void Chart::GetProperties(std::vector<Property*>& out) {
    Item::GetProperties(out);
    out.insert(out.end(), {&font});
}

std::string Chart::GetClassID() {
    return "Chart";
}
