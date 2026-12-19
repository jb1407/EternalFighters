# Configuración del compilador y banderas
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude -Isrc -IDESIGNAR/include -IDESIGNAR/src -IDESIGNAR

# Detección de sistema operativo (Windows / MSYS2 UCRT64 vs Linux / WSL)
ifeq ($(OS),Windows_NT)
	DETECTED_OS := Windows
else
	UNAME_S := $(shell uname -s)
	ifneq (,$(findstring MINGW,$(UNAME_S)))
		DETECTED_OS := Windows
	else ifneq (,$(findstring MSYS,$(UNAME_S)))
		DETECTED_OS := Windows
	else
		DETECTED_OS := Linux
	endif
endif

# Banderas de enlace según plataforma
ifeq ($(DETECTED_OS),Windows)
	TARGET = EternalFighters.exe
	LDFLAGS = -lraylib -lopengl32 -lgdi32 -lwinmm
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

# Regla principal
all: $(TARGET)

# Compilación del ejecutable enlazando todo
$(TARGET): $(OBJ)
	$(CXX) $(OBJ) $(LDFLAGS) -o $(TARGET)

# Regla genérica para compilar todos los .cpp (incluyendo los de la librería integrada)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Regla para compilar y ejecutar de un solo golpe
run: all
	./$(TARGET)

# Limpieza total de binarios y archivos objeto
clean:
	find src -name "*.o" -delete
	rm -f $(TARGET)