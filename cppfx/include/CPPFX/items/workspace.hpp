#ifndef CPPFX_WORKSPACE_H
#define CPPFX_WORKSPACE_H

#include <string>  // for string

#include "../base_item.hpp"
#include "../bases/container.hpp"

/**
 *  @file
 *  @brief Contains Workspace.
 */

namespace CPPFX {

/**
 *  @class Workspace
 *  @brief A simple container that keeps items in bounds.
 *  @details If item is outside the workspace, it gets pushed back to the nearest side inside the area.
 */
class Workspace : public Container {
public:

    Workspace() : Item("Workspace"), Container("Workspace", 500.0f, 500.0f) {}

    void SetPositionsOfItems() override;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();
};

}

#endif // CPPFX_WORKSPACE_H
