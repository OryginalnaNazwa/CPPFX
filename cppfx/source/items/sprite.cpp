#include "../../include/CPPFX/items/sprite.hpp"
#include "../../include/CPPFX/macros.hpp"
#include <stdexcept>  // for invalid_argument, runtime_error

using namespace CPPFX;

void Sprite::DrawMyself() const {
    if (!textureHasBeenLoaded) {
        return;
    }
    DrawTextureEx(texture, Vector2{xAnchor + xShift, yAnchor + yShift}, rotation, scale, colour.GetColour());
}

void Sprite::DoFocusAction(float /*dt*/) {
    return;
}

void Sprite::SetFilePath(const std::string& path) {
    if (path.empty()) {
        CPPFX_THROW(std::invalid_argument, "The file name is empty.");
    }
    filePath = path;
}

const std::string& Sprite::GetFilePath() const {
    return filePath;
}

void Sprite::ClearFilePath() {
    filePath = "";
}

void Sprite::LoadTexture() {
    if (filePath.empty()) {
        CPPFX_THROW(std::runtime_error, "No file path set.");
    }

    if (textureHasBeenLoaded && ownsTexture) {
        UnloadTexture();
    }

    texture = ::LoadTexture(filePath.c_str());

    if (!::IsTextureValid(texture)) {
        CPPFX_THROW(std::runtime_error, "Texture at " + filePath + " did not load correctly.");
    }
    textureHasBeenLoaded = true;
    ownsTexture = true;
    if (autoFits) FitToTexture();
}

void Sprite::LoadTexture(const std::string& fileName) {
    if (fileName.empty()) {
        CPPFX_THROW(std::invalid_argument, "The file name is empty.");
    }

    if (textureHasBeenLoaded && ownsTexture) {
        UnloadTexture();
    }

    texture = ::LoadTexture(fileName.c_str());

    if (!::IsTextureValid(texture)) {
        CPPFX_THROW(std::runtime_error, "Texture at " + fileName + " did not load correctly.");
    }
    textureHasBeenLoaded = true;
    ownsTexture = true;
    if (autoFits) FitToTexture();
}

void Sprite::UnloadTexture() {
    if (!ownsTexture) {
        CPPFX_THROW(std::runtime_error, "This sprite is not the owner of this texture!");
    }
    ::UnloadTexture(texture);
    textureHasBeenLoaded = false;
    ownsTexture = false;
}

bool Sprite::IsTextureValid() const {
    return ::IsTextureValid(texture);
}

void Sprite::SetTexture(const Texture2D& texture) {
    if (!::IsTextureValid(texture)) {
        CPPFX_THROW(std::invalid_argument, "New texture was not loaded correctly.");
    }
    if (textureHasBeenLoaded && ownsTexture) { UnloadTexture(); }
    this->texture = texture;
    textureHasBeenLoaded = true;
    ownsTexture = false;
    if (autoFits) FitToTexture();
}

Texture2D Sprite::GetTexture() const {
    return texture;
}

void Sprite::ClearTexture() {
    if (textureHasBeenLoaded && ownsTexture) { UnloadTexture(); }
    texture = {};
    textureHasBeenLoaded = false;
    ownsTexture = false;
}

void Sprite::FitToTexture() {
    if (!::IsTextureValid(texture)) {
        CPPFX_THROW(std::runtime_error, "No valid texture to fit to.");
    }

    SetWidth(texture.width * scale);
    SetHeight(texture.height * scale);
}

void Sprite::EnableAutoFitting() {
    autoFits = true;
}

void Sprite::DisableAutoFitting() {
    autoFits = false;
}

void Sprite::SetAutoFitting(bool value) {
    autoFits = value;
}

bool Sprite::IsAutoFitting() const {
    return autoFits;
}

void Sprite::SetRotation(float rotation) {
    this->rotation = rotation;
}

float Sprite::GetRotation() const {
    return rotation;
}

void Sprite::SetScale(float scale) {
    if (scale == 0.0f) {
        CPPFX_THROW(std::invalid_argument, "Scale cannot be 0.");
    }

    this->scale = scale;

    if (autoFits && textureHasBeenLoaded) FitToTexture();
}

float Sprite::GetScale() const {
    return scale;
}

void Sprite::SetXShift(float shift) {
    xShift = shift;
}

float Sprite::GetXShift() const {
    return xShift;
}

void Sprite::SetYShift(float shift) {
    yShift = shift;
}

float Sprite::GetYShift() const {
    return yShift;
}

void Sprite::SetXYShift(float shift) {
    SetXShift(shift);
    SetYShift(shift);
}

void Sprite::SetXYShift(Vector2 xyShift) {
    SetXShift(xyShift.x);
    SetYShift(xyShift.y);
}

Vector2 Sprite::GetXYShift() const {
    return Vector2{xShift, yShift};
}

std::string Sprite::GetClassID() {
    return "Sprite";
}
