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

    Sprite() : Item("Sprite"), texture{}, filePath(""),
                rotation(0.0f), scale(1.0f), xShift(0.0f), yShift(0.0f),
                textureHasBeenLoaded(false), ownsTexture(false), autoFits(true) {colour.SetColour(WHITE);}

    ~Sprite() {
        if (textureHasBeenLoaded && ownsTexture) {::UnloadTexture(texture);}
    }

    /**
     *  @brief Draws the texture.
     *  @details Wrapper over DrawTextureEx
     *  @see ::DrawTextureEx
     */
    void DrawMyself() const override;
    void DoFocusAction(float dt) override;

    /**
     *  @brief Sets the file path for later loading.
     *  @param path path to the file; file name
     *  @throws std::invalid_argument if path is empty
     */
    void SetFilePath(const std::string& path);
    const std::string& GetFilePath() const;
    void ClearFilePath();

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

    void SetRotation(float rotation); ///< in degrees
    float GetRotation() const;

    /**
     *  @brief Sets the scale of the texture (shrinks or enlarges it).
     *  @param scale new scale
     *  @throws std::invalid_argument if scale is 0
     */
    void SetScale(float scale);
    float GetScale() const;

    /**
     *  @brief Sets the texture by another texture.
     *  @details Assumes the texture is stored elsewhere. Unload it there.
     *  @param texture new texture to be copied to this one.
     *  @throws std::invalid_argument if the new texture has not loaded properly.
     */
    void SetTexture(const Texture2D& texture);
    Texture2D GetTexture() const;
    void ClearTexture();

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

    void    SetXShift(float shift);
    float   GetXShift() const;
    void    SetYShift(float shift);
    float   GetYShift() const;
    void    SetXYShift(float shift);
    void    SetXYShift(Vector2 xyShift);
    Vector2 GetXYShift() const;

    /**
     *  @see Item::GetClassID()
     */
    static std::string GetClassID();

private:
    Texture2D texture;
    std::string filePath;
    float rotation;
    float scale;
    float xShift; ///< Texture is drawn at Sprite's (x,y) (top-left corner) - use this to shift the drawing point from there
    float yShift;

    bool textureHasBeenLoaded;
    bool ownsTexture;
    bool autoFits;
};

}

#endif // CPPFX_SPRITE_H
