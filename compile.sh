#!/bin/bash
gcc -O2 -pthread -Iinclude src/engine.c src/main.c -o rsa_factor -lm -lrt