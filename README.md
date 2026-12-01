# LSB Image Steganography

## Overview
This project implements Image Steganography in C using the Least Significant Bit (LSB) technique. It hides secret text data inside BMP image files and retrieves the hidden data through decoding.

## Features
- Encode secret text files into BMP images.
- Decode and extract hidden text from encoded images.
- Uses Least Significant Bit (LSB) manipulation.
- Supports BMP image files.

## Technologies Used
- C Programming
- File Handling
- Bitwise Operations
- Image Steganography
- Linux

## Project Structure
- `main.c` – Main program and operation selection.
- `encode.c` – Encoding implementation.
- `decode.c` – Decoding implementation.
- `encode.h` – Encoding function declarations.
- `decode.h` – Decoding function declarations.
- `common.h` – Common definitions.
- `types.h` – Data types and status definitions.

## How to Compile
bash
gcc main.c encode.c decode.c -o a.out

## How to Run

### Encoding
bash
./a.out -e beautiful.bmp secret.txt stego.bmp


### Decoding
bash
./a.out -d stego.bmp output.txt


## About
This project demonstrates how secret text can be hidden within image data using bitwise manipulation and how the hidden information can be recovered through decoding.
