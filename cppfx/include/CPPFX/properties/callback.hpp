#ifndef CPPFX_CALLBACK_H
#define CPPFX_CALLBACK_H

#include <functional>  // for function
#include <string>      // for string

#include "property.hpp"

/**
 *  @file
 *  @brief Contains Callback.
 */

namespace CPPFX {

/**
 * @class Callback
 * @brief Event handler
 * @details Arming and doing happen in the same frame, once. Arming an armed callback is a no-op. Callback handling is done by GUI.
 */
class Callback : public Property {
public:
    explicit Callback(Item* owner = nullptr, const std::string& ID = "") : Property("Callback", owner, ID), armed(false), slot(nullptr) {}

    /**
     *  @brief Arms the callback, preparing it for execution later.
     *  @details Does nothing if callback is not set.
     */
    void Arm();
    void Disarm(); ///< Disarms the callback
    /**
     *  @brief Checks whether the callback is armed.
     *  @returns true if armed
     */
    bool IsArmed() const;

    bool operator==(const Callback& other) const; ///< same slot, as far as Property::IsSameFunction can tell; being armed doesn't count

    /**
     *  @brief Tries to execute callback
     *  @details Does nothing if it's not set or armed.
     */
    void Do();
    void Clear(); ///< Unsets the callback, leaving it empty
    /**
     *  @brief Sets the callback.
     *  @param func function that callback will call
     */
    void Set(const std::function<void()>& func);
    /**
     *  @brief Returns current callback
     *  @returns Function its calling.
     */
    std::function<void()> Get() const;
    /**
     *  @brief Checks whether callback's function is set
     *  @returns true if set
     */
    bool IsSet() const;

private:
    bool armed; ///< whether it should be called
    std::function<void()> slot; ///< what it will do

    void Execute(); ///< helper for calling, copies the function for safety
};

}

#endif // CPPFX_CALLBACK_H
