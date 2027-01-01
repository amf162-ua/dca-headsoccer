#include "ResourcesManager.hpp"

#include <stdexcept>
#include <vector>

#ifndef GAME_INSTALL_DATA_DIR
#define GAME_INSTALL_DATA_DIR ""
#endif

namespace
{
    // Tamaño al que se dibujan los caracteres en la textura de la fuente. Es mayor que el
    // de cualquier texto del juego, para que al escalarlos no se vean borrosos.
    constexpr int FONT_BASE_SIZE = 96;

    // Caracteres que se cargan de cada fuente. LoadFont() solo carga los 95 de ASCII,
    // sin tildes ni ñ, así que pedimos Latin-1 completo (español, inglés...) y el euro.
    std::vector<int> fontCodepoints()
    {
        std::vector<int> codepoints;
        for (int codepoint = 32; codepoint <= 255; ++codepoint)
        {
            codepoints.push_back(codepoint);
        }
        codepoints.push_back(0x20AC); // €
        return codepoints;
    }

    // Busca un recurso en el directorio actual, en assets/, junto al ejecutable
    // y en la ruta de instalación. "kind" solo se usa en los mensajes de error.
    std::string resolveAssetPath(const std::string& assetFile, const std::string& kind)
    {
        if (assetFile.empty())
        {
            throw std::invalid_argument("La ruta de " + kind + " no puede estar vacía");
        }

        if (FileExists(assetFile.c_str()))
        {
            return assetFile;
        }

        const std::string assetRelativePath = "assets/" + assetFile;
        if (FileExists(assetRelativePath.c_str()))
        {
            return assetRelativePath;
        }

        const std::string applicationPath = std::string(GetApplicationDirectory()) +
                                            assetRelativePath;
        if (FileExists(applicationPath.c_str()))
        {
            return applicationPath;
        }

        const std::string installPath = std::string(GAME_INSTALL_DATA_DIR) +
                                        "/" + assetRelativePath;
        if (FileExists(installPath.c_str()))
        {
            return installPath;
        }

        throw std::runtime_error("No se pudo encontrar " + kind + ": " + assetFile);
    }
}

ResourcesManager& ResourcesManager::instance()
{
    // Variable static local: se crea una sola vez, la primera vez que se llama (singleton de Meyers).
    static ResourcesManager manager;
    return manager;
}

ResourcesManager::~ResourcesManager()
{
    // Si llegamos aqui la ventana ya esta cerrada y raylib no puede liberar nada en la GPU,
    // por eso solo vaciamos los mapas. Lo correcto es haber llamado antes a unloadAll().
    textures.clear();
    fonts.clear();
}

std::string ResourcesManager::findAsset(const std::string& assetFile, const std::string& kind)
{
    return resolveAssetPath(assetFile, kind);
}

const Font& ResourcesManager::getFont(const std::string& fontFile)
{
    // Si ya la tenemos en caché, no tocamos el disco
    auto cached = fonts.find(fontFile);
    if (cached != fonts.end())
    {
        return cached->second;
    }

    // Primera vez que se pide: la buscamos, la cargamos y la guardamos
    const std::string resolvedPath = resolveAssetPath(fontFile, "la fuente");
    std::vector<int> codepoints = fontCodepoints();
    Font font = ::LoadFontEx(resolvedPath.c_str(), FONT_BASE_SIZE,
                             codepoints.data(), static_cast<int>(codepoints.size()));
    if (!IsFontValid(font))
    {
        throw std::runtime_error("Raylib no pudo cargar la fuente: " + resolvedPath);
    }
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR); // Suaviza el texto al escalarlo

    return fonts.emplace(fontFile, font).first->second;
}

const Texture2D& ResourcesManager::getTexture(const std::string& textureFile)
{
    // Mismo funcionamiento que getFont
    auto cached = textures.find(textureFile);
    if (cached != textures.end())
    {
        return cached->second;
    }

    const std::string resolvedPath = resolveAssetPath(textureFile, "la textura");
    Texture2D texture = ::LoadTexture(resolvedPath.c_str());
    if (!IsTextureValid(texture))
    {
        throw std::runtime_error("Raylib no pudo cargar la textura: " + resolvedPath);
    }

    return textures.emplace(textureFile, texture).first->second;
}

const Texture2D& ResourcesManager::getPlayerTexture(int playerNumber)
{
    // Reutilizamos getTexture, asi el sprite del jugador tambien pasa por la caché
    if (playerNumber == 1)
    {
        return getTexture("sprites/player_1.png");
    }
    if (playerNumber == 2)
    {
        return getTexture("sprites/player_2.png");
    }

    throw std::invalid_argument("El numero de jugador debe ser 1 o 2");
}

const Texture2D& ResourcesManager::getPlayerSheet(int playerNumber)
{
    if (playerNumber != 1 && playerNumber != 2)
    {
        throw std::invalid_argument("El numero de jugador debe ser 1 o 2");
    }
    return getTexture("sprites/player_" + std::to_string(playerNumber) + "_sheet.png");
}

bool ResourcesManager::isTextureCached(const std::string& textureFile) const
{
    return textures.find(textureFile) != textures.end();
}

void ResourcesManager::unloadAll()
{
    // Liberamos de la GPU todo lo que hay en la caché y la dejamos vacia
    for (auto& [path, texture] : textures)
    {
        if (IsTextureValid(texture))
        {
            ::UnloadTexture(texture);
        }
    }
    for (auto& [path, font] : fonts)
    {
        if (IsFontValid(font))
        {
            ::UnloadFont(font);
        }
    }
    textures.clear();
    fonts.clear();
}
