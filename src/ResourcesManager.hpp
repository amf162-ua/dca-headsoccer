#pragma once

#include <string>
#include <unordered_map>

extern "C" {
    #include <raylib.h>
}

/**
    Gestor de recursos del juego (texturas y fuentes). Es un singleton: solo hay UNA instancia
    y se pide con ResourcesManager::instance().
    Guarda lo que carga en una caché por ruta, asi cada fichero se lee del disco UNA sola vez
    aunque se jueguen varias partidas. Nadie libera los recursos por su cuenta, se liberan
    todos juntos con unloadAll() antes de cerrar la ventana.
*/
class ResourcesManager
{
public:
    static ResourcesManager& instance(); // Devuelve la unica instancia (se crea la primera vez que se pide).

    // No se puede copiar ni asignar: si no, habria dos gestores con dos cachés distintas.
    ResourcesManager(const ResourcesManager&) = delete;
    ResourcesManager& operator=(const ResourcesManager&) = delete;

    const Font& getFont(const std::string& fontFile);             // Si ya esta en caché la devuelve, si no la carga y la guarda.
    const Texture2D& getTexture(const std::string& textureFile);  // Igual que getFont pero para texturas.
    const Texture2D& getPlayerTexture(int playerNumber);          // Retrato del jugador 1 o 2 (lanza invalid_argument si no).
    const Texture2D& getPlayerSheet(int playerNumber);            // Hoja con todos sus fotogramas.

    bool isTextureCached(const std::string& textureFile) const; // Para comprobar la caché (lo usan los tests).
    static std::string findAsset(const std::string& assetFile, const std::string& kind); // Ruta real de un recurso (lanza runtime_error si no existe).
    void unloadAll(); // Libera todo de la GPU y vacía la caché. Llamar ANTES de CloseWindow().

private:
    ResourcesManager() = default; // Privado: solo se crea desde instance().
    ~ResourcesManager();          // Por si acaso no se ha llamado a unloadAll().

    std::unordered_map<std::string, Texture2D> textures; // Caché de texturas: ruta pedida -> textura.
    std::unordered_map<std::string, Font> fonts;          // Caché de fuentes:  ruta pedida -> fuente.
};
