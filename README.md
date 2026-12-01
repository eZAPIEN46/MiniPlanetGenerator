# MiniPlanetGenerator

A real-time procedurally generated 3D planet visualizer, built in C++ using OpenGL

## Features

*Custom Wavefront OBJ loader* Parses vertex, normals, texture coordinates and face indices.

*3D Perlin Noise Generation*  Evaluates gradient noise to generate terrain

*Elevation Based Texturing* Computes textures based on terrain elevation to give a more proper representation of mountain ranges

## Technologies Used

**Language:** C++ 17

**Graphics API** OpenGL 3.3 Core Profile & GLSL 330

**WIndows and Input** GLFW 3

**Function Loader** GLAD

**Texture Loading** stb_image.h



# Installation instructions (Linux)

## Install g++, OpenGL headers, GLFW, GLM and X11

              sudo apt update
              sudo apt install build-essential g++ libgl1-mesa-dev libglfw3-dev libglm-dev libx11-dev libxrandr-dev libxi-dev libxinerama-dev libxcursor-dev    

## Clone the repository

        git clone [https://github.com/](https://github.com/)<your-username>/MiniPlanetGenerator.git
        cd MiniPlanetGenerator

## Compile! :D

    g++ -std=c++17 -O2 -I./include helloWindow.cpp modelReader.cpp perlinNoise.cpp glad.c -o MiniPlanetGenerator -lglfw -lGL -lX11 -lpthread -lXrandr -ldl   

#### Note

Please be sure to have glad and KHR  in your include path

## Execute

      ./MiniPlanetGenerator




