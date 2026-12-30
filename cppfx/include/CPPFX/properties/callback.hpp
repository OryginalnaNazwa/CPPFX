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
    /**
     *  @brief Default constructor. Starts unset.
     *  @param owner item this callback belongs to
     *  @param ID name of the callback, e.g. "onClick"
     */
    explicit Callback(Item* owner = nullptr, const std::string& ID = "") : Property("Callback", owner, ID) {}

    /**
     *  @brief Sets the callback.
     *  @param func function that callback will call
     */
    void Set(const std::function<void()>& func);
    /**
     *  @brief Returns current callback
     *  @returns Function it's calling, empty if unset.
     */
    std::function<void()> Get() const;
    /**
     *  @brief Checks whether callback's function is set
     *  @returns true if set
     */
    bool IsSet() const;
    void Clear(); ///< Unsets the callback, leaving it empty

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

    /**
     *  @brief Tries to execute callback
     *  @details Disarms it first. Does nothing if it's not set or armed.
     */
    void Do();

    bool operator==(const Callback& other) const; ///< same slot, as far as Property::IsSameFunction can tell; being armed doesn't count

private:
    std::function<void()> slot; ///< what it will do
    bool armed = false; ///< whether it should be called

    void Execute(); ///< helper for calling, copies the function for safety
};

}

#endif // CPPFX_CALLBACK_H
