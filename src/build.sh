#!/bin/bash
mkdir -p ../bin
g++ -std=c++17 ayuda.cpp utils/exeInfo.cpp -o ../bin/ayuda
g++ gen.cpp utils/fileUtils.cpp -o ../bin/gen
