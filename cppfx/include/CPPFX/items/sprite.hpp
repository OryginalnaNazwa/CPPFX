#ifndef CPPFX_SPRITE_H
#define CPPFX_SPRITE_H

#include <string>    // for string
#include <raylib.h>

#include "../base_item.hpp"

/**
 *  @file
 *  @brief Contains Sprite.
 */

namespace CPPFX {

/**
 *  @class Sprite
 *  @brief A 2D texture
 *  @details Wrapper over raylib's Texture2D. Colour is the tint over texture - defaults to WHITE for that reason.
 *  @see Texture2D
 */
class Sprite : public Item {
public:
    Sprite() : Item("Sprite") {colour.SetColour(WHITE);}

    ~Sprite() {
        if (textureHasBeenLoaded && ownsTexture) {::UnloadTexture(texture);}
    }

    /**
     *  @brief Draws the texture.
     *  @details Wrapper over DrawTextureEx
     *  @see raylib's %DrawTextureEx
     */
    void DrawMyself() const override;
    void DoFocusAction(float dt) override; ///< does nothing

    /**
     *  @brief Sets the file path for later loading.
     *  @param path path to the file; file name
     *  @throws std::invalid_argument if path is empty
     */
    void SetFilePath(const std::string& path);
    const std::string& GetFilePath() const; ///< path LoadTexture() will load from, empty if none is set
    void ClearFilePath(); ///< clears the stored path, doesn't unload the texture

    /**
     *  @brief Loads the texture from the stored path.
     *  @details Wrapper over raylib's LoadTexture. Assumes it's the primary source of the texture, responsible for its unloading.
     *  @see ::LoadTexture
     *  @throws std::runtime_error if the path is empty or if the texture did not load properly.
     */
    void LoadTexture();
    /**
     *  @brief Loads the texture from the parameter
     *  @details Wrapper over raylib's LoadTexture. Doesn't update the stored path. Assumes it's the primary source of the texture, responsible for its unloading.
     *  @param fileName path to the file
     *  @see ::LoadTexture
     *  @throws std::invalid_argument if fileName is empty
     *  @throws std::runtime_error if the texture did not load properly.
     */
    void LoadTexture(const std::string& fileName);
    /**
     *  @brief Unloads the texture
     *  @details Wrapper over raylib's UnloadTexture.
     *  @throws std::runtime_error if this Sprite doesn't own a texture - nothing loaded, or set with SetTexture.
     *  @see ::UnloadTexture()
     */
    void UnloadTexture();
    /**
     *  @brief Checks if the texture has loaded correctly.
     *  @details Wrapper over raylib's IsTextureValid.
     *  @returns true if is valid
     *  @see ::IsTextureValid()
     */
    bool IsTextureValid() const;

    /**
     *  @brief Sets the texture by another texture.
     *  @details Assumes the texture is stored elsewhere. Unload it there.
     *  @param texture new texture to be copied to this one.
     *  @throws std::invalid_argument if the new texture has not loaded properly.
     */
    void SetTexture(const Texture2D& texture);
    Texture2D GetTexture() const; ///< raylib's texture in use
    void ClearTexture(); ///< drops the texture, unloading it if this Sprite owns it. Does nothing if there's none

    /**
     *  @brief Changes dimensions to fit with those of the texture.
     *  @details Called automatically on loading or setting a texture, and on SetScale, while auto fitting is on.
     *  @throws std::runtime_error if there's no valid texture
     */
    void FitToTexture();
    /**
     *  @brief Turns automatic fitting to the texture's size on.
     *  @details Turned on by default.
     */
    void EnableAutoFitting();
    /**
     *  @brief Turns automatic fitting to the texture's size off.
     */
    void DisableAutoFitting();
    /**
     *  @brief Turns automatic fitting to the texture's size on or off.
     *  @details Turned on by default.
     *  @param value true for enabled auto fitting
     */
    void SetAutoFitting(bool value);
    /**
     *  @brief Checks whether auto fitting is on.
     *  @returns true if yes
     */
    bool IsAutoFitting() const;

    void SetRotation(float rotation); ///< in degrees
    float GetRotation() const; ///< in degrees

    /**
     *  @brief Sets the scale of the texture (shrinks or enlarges it).
     *  @param scale new scale
     *  @throws std::invalid_argument if scale is 0
     */
    void SetScale(float scale);
    float GetScale() const; ///< 1 is the original size

    /**
     *  @brief Moves the texture horizontally from the Sprite's x.
     *  @details Only the drawing moves, the Sprite itself stays.
     *  @param shift in pixels, positive goes right
     */
    void    SetXShift(float shift);
    float   GetXShift() const; ///< in pixels
    /**
     *  @brief Moves the texture vertically from the Sprite's y.
     *  @details Only the drawing moves, the Sprite itself stays.
     *  @param shift in pixels, positive goes down
     */
    void    SetYShift(float shift);
    float   GetYShift() const; ///< in pixels
    void    SetXYShift(float shift); ///< sets both shifts to the same value
    void    SetXYShift(Vector2 xyShift); ///< sets both shifts
    Vector2 GetXYShift() const; ///< both shifts

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    Texture2D texture{}; ///< zeroed if there's none
    std::string filePath; ///< path stored for LoadTexture
    float rotation = 0.0f; ///< in degrees
    float scale = 1.0f; ///< 1 is the original size
    float xShift = 0.0f; ///< Texture is drawn at Sprite's (x,y) (top-left corner) - use this to shift the drawing point from there
    float yShift = 0.0f; ///< same, vertically

    bool textureHasBeenLoaded = false; ///< whether there's a texture to draw
    bool ownsTexture = false; ///< whether this Sprite has to unload the texture
    bool autoFits = true; ///< whether dimensions follow the texture's
};

}

#endif // CPPFX_SPRITE_H
