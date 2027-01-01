# ==========================================
# VARIABLES PRINCIPALES
# ==========================================
TARGET := bin/head-soccer-clash

USE_CCACHE ?= 1
ifeq ($(USE_CCACHE),1)
    CCACHE := $(shell which ccache 2>/dev/null)
    ifneq ($(CCACHE),)
        CXX := ccache g++
    else
        CXX := g++
    endif
else
    CXX := g++
endif

CXXFLAGS := -Wall -Wextra -Wno-unused-parameter -std=c++17 -MMD -MP

# --- RAYLIB ---
# Igual que CMake (cmake/Dependencies.cmake): si no está, se descarga y compila la versión 5.5.
RAYLIB_VERSION ?= 5.5
RAYLIB_DIR     ?= vendor/raylib-$(RAYLIB_VERSION)
RAYLIB_SRC     := $(RAYLIB_DIR)/src
RAYLIB_LIB     := $(RAYLIB_SRC)/libraylib.a

# --- ENTT ---
# Solo cabeceras: se descarga pero no hay nada que compilar. Misma versión que en CMake.
ENTT_VERSION ?= 3.16.0
ENTT_DIR     ?= vendor/entt-$(ENTT_VERSION)
ENTT_INC     := $(ENTT_DIR)/single_include
ENTT_HEADER  := $(ENTT_INC)/entt/entt.hpp

INC_LOCAL := -isystem $(RAYLIB_SRC) -isystem $(ENTT_INC)
LDFLAGS   := $(RAYLIB_LIB) -lX11 -lm -lpthread -ldl -lrt

SRC_DIR   := src
BUILD_DIR := build
OBJ_DIR   := $(BUILD_DIR)/obj

# Carpeta donde "make dist" deja el paquete .deb
DIST_DIR := dist

# ==========================================
# RUTAS DE INSTALACIÓN (make install)
# ==========================================
# Siguen las convenciones GNU: se pueden cambiar desde la línea de comandos.
#   make install                                       -> instala en /usr/local (necesita sudo)
#   make install PREFIX=/usr DESTDIR=/tmp/prueba        -> instala dentro de una carpeta, sin tocar el sistema
# Las rutas coinciden con las de install() en CMakeLists.txt.
APP_NAME := head-soccer-clash
# Mismo nombre que el ejecutable de CMake y que Exec= del .desktop
BIN_NAME ?= $(APP_NAME)

PREFIX  ?= /usr/local
DESTDIR ?=

BINDIR  ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share/$(APP_NAME)
APPDIR  ?= $(PREFIX)/share/applications
ICONDIR ?= $(PREFIX)/share/icons/hicolor/scalable/apps

# Ficheros que se instalan (los opcionales solo si existen en el repositorio)
ASSETS_DIR   ?= assets
DESKTOP_FILE ?= packaging/$(APP_NAME).desktop
ICON_FILE    ?= packaging/$(APP_NAME).svg

# ResourcesManager busca los recursos instalados en $(DATADIR)/assets.
# OJO: la ruta queda fijada al compilar. Si cambias PREFIX, haz antes "make clean".
CXXFLAGS += -DGAME_INSTALL_DATA_DIR='"$(DATADIR)"'

# --- GETTEXT ---
# Traducciones: po/<idioma>.po -> bin/locale/<idioma>/LC_MESSAGES/$(APP_NAME).mo
# Si msgfmt (paquete gettext) no está instalado, el juego se compila solo en español.
LOCALEDIR  ?= $(PREFIX)/share/locale
LOCALE_OUT := bin/locale
MSGFMT     := $(shell which msgfmt 2>/dev/null)
ifneq ($(MSGFMT),)
    MO_FILES := $(patsubst po/%.po,$(LOCALE_OUT)/%/LC_MESSAGES/$(APP_NAME).mo,$(wildcard po/*.po))
    CXXFLAGS += -DENABLE_GETTEXT -DGAME_INSTALL_LOCALE_DIR='"$(LOCALEDIR)"'
endif

# ==========================================
# DETECCIÓN AUTOMÁTICA DE CÓDIGO (.cpp)
# ==========================================
SRCS := $(shell find $(SRC_DIR) -type f -name '*.cpp')
OBJS := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)

INC_DIRS  := $(shell find $(SRC_DIR) -type d)
INC_FLAGS := $(addprefix -I,$(INC_DIRS)) $(INC_LOCAL)

# ==========================================
# REGLAS DEL MAKEFILE
# ==========================================
.PHONY: all clean info install uninstall dist

all: $(TARGET) $(MO_FILES)

# Regla de enlazado del ejecutable
$(TARGET): $(OBJS) $(RAYLIB_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

# Regla de compilación de objetos
# "| $(RAYLIB_LIB) $(ENTT_HEADER)" obliga a tener las cabeceras de raylib y EnTT antes de compilar, también con -jN
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(RAYLIB_LIB) $(ENTT_HEADER)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INC_FLAGS) -c $< -o $@

# Compila las traducciones
$(LOCALE_OUT)/%/LC_MESSAGES/$(APP_NAME).mo: po/%.po
	@mkdir -p $(dir $@)
	$(MSGFMT) --check -o $@ $<

# Descarga y compila raylib solo si no existe todavía
$(RAYLIB_LIB):
	git clone --depth 1 --branch $(RAYLIB_VERSION) https://github.com/raysan5/raylib.git $(RAYLIB_DIR)
	$(MAKE) -C $(RAYLIB_SRC) PLATFORM=PLATFORM_DESKTOP

# Descarga EnTT solo si no existe todavía
$(ENTT_HEADER):
	git clone --depth 1 --branch v$(ENTT_VERSION) https://github.com/skypjack/entt.git $(ENTT_DIR)

-include $(DEPS)

clean:
	rm -rf $(BUILD_DIR) bin/

# Instala el ejecutable y, si existen, los recursos, el .desktop y el icono.
# install -D crea las carpetas intermedias; -m fija los permisos.
install: $(TARGET) $(MO_FILES)
	install -Dm755 $(TARGET) "$(DESTDIR)$(BINDIR)/$(BIN_NAME)"
ifneq ($(wildcard $(ASSETS_DIR)),)
	mkdir -p "$(DESTDIR)$(DATADIR)/assets"
	cp -r $(ASSETS_DIR)/. "$(DESTDIR)$(DATADIR)/assets/"
	chmod -R u=rwX,go=rX "$(DESTDIR)$(DATADIR)"
endif
ifneq ($(MO_FILES),)
	mkdir -p "$(DESTDIR)$(LOCALEDIR)"
	cp -r $(LOCALE_OUT)/. "$(DESTDIR)$(LOCALEDIR)/"
	chmod 644 $(patsubst $(LOCALE_OUT)/%,"$(DESTDIR)$(LOCALEDIR)/%",$(MO_FILES))
endif
ifneq ($(wildcard $(DESKTOP_FILE)),)
	install -Dm644 $(DESKTOP_FILE) "$(DESTDIR)$(APPDIR)/$(APP_NAME).desktop"
endif
ifneq ($(wildcard $(ICON_FILE)),)
	install -Dm644 $(ICON_FILE) "$(DESTDIR)$(ICONDIR)/$(APP_NAME).svg"
endif

# Deshace lo que hace install, usando las mismas rutas.
uninstall:
	rm -f "$(DESTDIR)$(BINDIR)/$(BIN_NAME)"
	rm -rf "$(DESTDIR)$(DATADIR)"
	rm -f "$(DESTDIR)$(APPDIR)/$(APP_NAME).desktop"
	rm -f "$(DESTDIR)$(ICONDIR)/$(APP_NAME).svg"
	rm -f $(patsubst po/%.po,"$(DESTDIR)$(LOCALEDIR)/%/LC_MESSAGES/$(APP_NAME).mo",$(wildcard po/*.po))

# Genera el .deb con el empaquetado Debian del repositorio (carpeta debian/).
# La GitHub Action usa CPack (ver docs/EMPAQUETADO.md). No instala nada en el sistema.
# dpkg-buildpackage deja los ficheros en la carpeta padre, así que los movemos a dist/.
dist:
	dpkg-buildpackage -us -uc -b
	mkdir -p "$(DIST_DIR)"
	mv ../headsoccer_*.deb ../headsoccer_*.buildinfo ../headsoccer_*.changes "$(DIST_DIR)/"

info:
	@echo "Ficheros .cpp detectados:"
	@echo "$(SRCS)" | tr ' ' '\n'
	@echo "---------------------------------"
	@echo "Rutas de inclusión (-I):"
	@echo "$(INC_FLAGS)"
