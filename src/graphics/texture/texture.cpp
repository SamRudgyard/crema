#include "texture.hpp"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#endif
#include <stb_image.h>

#include "core/console/console.hpp"
#include "utils.hpp"

Texture::Texture(const TextureType& textureType)
    : Texture(getDefaultTexturePath(), textureType)
{
}

Texture::Texture(std::string texturePath, TextureType textureType)
    : path(texturePath), type(textureType)
{
    if (!doesFileExist(path.c_str())) {
        Console::get().error("[Texture::Texture] Texture file does not exist: '" + path + "'");
        return;
    }

    int textureWidthInt = 0;
    int textureHeightInt = 0;
    int nColourChannelsInt = 0;

    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path.c_str(), &textureWidthInt, &textureHeightInt, &nColourChannelsInt, 0);
    if (!data) {
        Console::get().error("[Texture::Texture] Texture file could not be loaded: '" + path + "'");
        return;
    }

    width = textureWidthInt;
    height = textureHeightInt;
    nColourChannels = nColourChannelsInt;
    pixelBuffer = std::shared_ptr<unsigned char>(data, stbi_image_free); // stbi_image_free is called when final reference is destroyed
}

const std::string& Texture::getTextureTypeAsString() const
{
    static const std::map<TextureType, std::string> textureTypeToString = {
        {TextureType::DIFFUSE, "diffuse"},
        {TextureType::SPECULAR, "specular"},
        {TextureType::NORMAL, "normal"}
    };

    auto it = textureTypeToString.find(type);
    if (it == textureTypeToString.end()) {
        Console::get().error("[Texture::getTextureTypeAsString] Unknown texture type!");
    }

    return it->second;
}

const bool Texture::operator==( const Texture& other ) const
{
    return path == other.getPath() && type == other.getType() && width == other.getWidth() && height == other.getHeight() && nColourChannels == other.getNumberColourChannels();
}


std::string Texture::getDefaultTexturePath()
{
    const std::string assetsDirectory = ASSETS_DIR;
    return assetsDirectory + "/default/default.png";
}