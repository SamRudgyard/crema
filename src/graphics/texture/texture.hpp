#pragma once

#include <map>
#include <string>
#include <memory>

/**
 * Supported texture types used in shaders.
 */
enum TextureType {
    DIFFUSE,
    SPECULAR,
    NORMAL
};

class Texture
{
public:
    Texture(const TextureType& textureType);

    Texture(std::string texturePath, TextureType textureType);

    const std::string& getPath() const { return path; }
    TextureType getType() const { return type; }
    const std::string& getTextureTypeAsString() const;
    const unsigned int getWidth() const { return width; };
    const unsigned int getHeight() const { return height; };
    const unsigned int getNumberColourChannels() const { return nColourChannels; }
    const unsigned char* getPixelBuffer() const { return pixelBuffer.get(); }

    const bool operator==( const Texture& other ) const;

private:
    std::string path;
    TextureType type;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int nColourChannels = 0;
    std::shared_ptr<unsigned char> pixelBuffer;

    // Textures will be named "diffuse0", "diffuse1", "specular0", "specular1", etc.
    std::map <TextureType, const char*> textureTypeToString = {
        {TextureType::DIFFUSE, "diffuse"},
        {TextureType::SPECULAR, "specular"},
        {TextureType::NORMAL, "normal"}
    };

    static std::string getDefaultTexturePath();
};
