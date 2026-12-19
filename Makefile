# Configuración del compilador y banderas base
CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Iinclude -Isrc -IDESIGNAR/include -IDESIGNAR/src -IDESIGNAR

# Detección de sistema operativo (Windows / MSYS2 vs macOS / Darwin vs Linux / WSL)
ifeq ($(OS),Windows_NT)
	DETECTED_OS := Windows
else
	UNAME_S := $(shell uname -s)
	ifneq ($(findstring MINGW,$(UNAME_S)),)
		DETECTED_OS := Windows
	else ifneq ($(findstring MSYS,$(UNAME_S)),)
		DETECTED_OS := Windows
	else ifneq ($(findstring CYGWIN,$(UNAME_S)),)
		DETECTED_OS := Windows
	else ifeq ($(UNAME_S),Darwin)
		DETECTED_OS := macOS
	else
		DETECTED_OS := Linux
	endif
endif

# Banderas de compilación y enlace según plataforma
ifeq ($(DETECTED_OS),Windows)
	TARGET = EternalFighters.exe
	LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
else ifeq ($(DETECTED_OS),macOS)
	TARGET = EternalFighters
	BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
	ifneq ($(BREW_PREFIX),)
		CXXFLAGS += -I$(BREW_PREFIX)/include
		LDFLAGS = -L$(BREW_PREFIX)/lib
	else
		CXXFLAGS += -I/opt/homebrew/include -I/usr/local/include
		LDFLAGS = -L/opt/homebrew/lib -L/usr/local/lib
	endif
	LDFLAGS += -lraylib \
	           -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo \
	           -framework CoreAudio -framework AudioToolbox
else
	TARGET = EternalFighters
	LDFLAGS = lib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11
endif

SRC = src/main.cpp \
      src/CombatSystem.cpp \
      src/LoadAssets.cpp \
      src/Mechanics.cpp \
      src/PlayerAndWeapons.cpp \
      src/enemyAI.cpp \
      src/hitbox.cpp \
      src/WeaponPickup.cpp \
      src/hud.cpp \
      src/menu.cpp \
      src/AudioManager.cpp \
      src/CameraStage.cpp \
      src/ParticleSystem.cpp \
      $(shell find DESIGNAR -name "*.cpp" -not -path "*/samples/*" -not -path "*/tests/*")

OBJ = $(SRC:.cpp=.o)

.PHONY: all run clean

# Regla principal
all: $(TARGET)

# Compilación del ejecutable enlazando todo
$(TARGET): $(OBJ)
	$(CXX) $(OBJ) $(LDFLAGS) -o $(TARGET)

# Regla genérica para compilar todos los .cpp (incluyendo DeSiGNAR)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compilar y ejecutar
run: all
	./$(TARGET)

# Limpieza de objetos y binario
clean:
	find src -name "*.o" -delete
	find DESIGNAR -name "*.o" -delete
	rm -f $(TARGET) EternalFighters.exe EternalFighters