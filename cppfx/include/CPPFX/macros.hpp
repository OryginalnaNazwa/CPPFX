#ifndef CPPFX_MACROS_H
#define CPPFX_MACROS_H

#include <iostream>  // for cerr
#include <string>    // for string
#include <raylib.h>  // for GRAY, DARKGRAY, LIGHTGRAY

/**
 *  @file
 *  @brief Contains British spelling hacks and THROW and WARN macros.
 */

/**
 *  @name Colour hacks
 *  @brief Hacky macros to make British spelling work
 *  @details raylib uses American spelling (e.g GRAY), but British English uses a different one (e.g GREY).
 *  These simple macros map British spelling to the American one for seamless use anywhere.
 *  For parity, Colour methods return the original raylib spellings, even if British are handled in input.
 *  @{
 */
#define GREY GRAY
#define DARKGREY DARKGRAY
#define LIGHTGREY LIGHTGRAY
/** @} */

/**
 *  @def CPPFX_WARN(msg)
 *  @brief Prints a warning to std::cerr, prefixed with "[CPPFX Warning]".
 *  @details Debug builds only; compiles to nothing under NDEBUG.
 *  @param msg streamed into std::cerr, so it can be a << chain
 */
#ifdef NDEBUG
#define CPPFX_WARN(msg) ((void)0)
#else
#define CPPFX_WARN(msg) std::cerr << "[CPPFX Warning] " << msg << "\n"
#endif

/**
 *  @brief Throws an exception within a widget.
 *  @details Creates an error message from widget type and widget ID.
 *           Needs fxID and ID in scope, so only works inside Item's member functions.
 *  @param ex exception type
 *  @param msg exception message
 */
#define CPPFX_THROW(ex, msg) throw ex(std::string("In ") + (this->fxID) + " " + (this->ID) + ": " + (msg))
/**
 *  @brief Throws an exception outside a widget.
 *  @details Creates an error message from given widget type and widget ID. Manual version of CPPFX_THROW for standardisation of exceptions. Used in properties.
 *  @param ex exception type
 *  @param fxID widget type
 *  @param ID widget ID
 *  @param msg exception message
 *  @see CPPFX_THROW
 */
#define CPPFX_THROW_NO_ITEM(ex, fxID, ID, msg) throw ex(std::string("In ") + (fxID) + " " + (ID) + ": " + (msg))
/**
 *  @brief Throws an exception in a property
 *  @details Creates an error message from the property's owner or itself
 *  @param ex exception type
 *  @param msg exception message
 */
#define CPPFX_THROW_PROPERTY(ex, msg) throw ex(this->Prefix() + (msg))

#endif // CPPFX_MACROS_H
