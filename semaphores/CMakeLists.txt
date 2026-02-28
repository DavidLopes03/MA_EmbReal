cmake_minimum_required(VERSION 3.20.0)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(Semaphores VERSION 0.1)

# On ajoute le fichier source (main.cpp)
target_sources(app PRIVATE src/main.cpp)