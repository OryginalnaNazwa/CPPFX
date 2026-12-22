#ifndef CPPFX_CHART_H
#define CPPFX_CHART_H

#include <cstddef>  // for size_t
#include <string>   // for string
#include <vector>   // for vector

#include "../base_item.hpp"
#include "../properties/font.hpp"

/**
 *  @file
 *  @brief Contains Chart.
 */

namespace CPPFX {

/**
 *  @class Chart
 *  @brief Base for charts and data analysis tools.
 *  @details Holds values, each with an optional label.
 */
class Chart : public virtual Item {
public:
    Font font{this, "font"}; ///< font of the labels and values

    /**
     *  @brief Adds a labelled value.
     *  @param label label of the value
     *  @param value value to be added
     */
    void AddElement(const std::string& label, double value);
    /**
     *  @brief Adds a value without a label.
     *  @details Stored with an empty label.
     *  @param value value to be added
     */
    void AddElement(double value);

    /**
     *  @brief Gets the value under a label.
     *  @param label label of the value
     *  @returns The value.
     *  @throws std::out_of_range if there's no such label
     */
    double GetElement(const std::string& label) const;
    /**
     *  @brief Gets the value at an index.
     *  @param index index of the value
     *  @returns The value.
     *  @throws std::out_of_range if the index is invalid
     */
    double GetElement(int index) const;

    /**
     *  @brief Replaces the value under a label.
     *  @param label label of the value
     *  @param newValue value to be set
     *  @throws std::out_of_range if there's no such label
     */
    void SetElement(const std::string& label, double newValue);
    /**
     *  @brief Replaces the value at an index.
     *  @param index index of the value
     *  @param newValue value to be set
     *  @throws std::out_of_range if the index is invalid
     */
    void SetElement(int index, double newValue);

    /**
     *  @brief Removes the value under a label, together with the label.
     *  @param label label of the value
     *  @throws std::out_of_range if there's no such label
     */
    void RemoveElement(const std::string& label);
    /**
     *  @brief Removes the value at an index, together with its label.
     *  @param index index of the value
     *  @throws std::out_of_range if the index is invalid
     */
    void RemoveElement(int index);

    /**
     *  @brief Gets the number of labels, empty ones included.
     *  @returns Number of labels.
     */
    size_t GetLabelsSize() const;
    /**
     *  @brief Gets the number of values.
     *  @returns Number of values.
     */
    size_t GetValuesSize() const;

    void GetProperties(std::vector<Property*>& out) override; ///< Item's, plus font

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

protected:
    /**
     *  @brief Constructor for derived charts.
     *  @details Sets font size to a quarter of the height.
     *  @param i fxID of the new item
     */
    explicit Chart(const std::string& i) : Item(i) { font.SetFontSize(height / 4.0f); }

    std::vector<std::string> labels; ///< labels, index-matched with values
    std::vector<double> values;      ///< values, index-matched with labels
};

}

#endif // CPPFX_CHART_H
