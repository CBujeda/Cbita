CXX = g++
CXXFLAGS = -Wall -O2 -std=c++11

# Rutas a tus carpetas locales
INCLUDES = -I./include
LDFLAGS = -L./lib

# Librerías a enlazar (minisat y zlib)
LIBS = -lminisat -lz

TARGET = app
SRC = src/main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRC) -o $(TARGET) $(LDFLAGS) $(LIBS)

clean:
	rm -f $(TARGET)