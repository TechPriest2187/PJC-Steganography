#pragma once
#include <filesystem>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include "E.h"

auto bmp_24_32_lsb_decode(const std::filesystem::path& path) -> void {
    std::ifstream file(path, std::ios::binary);
    std::string message;

    // Reads the 4-byte pixel-data offset at file position 10:
    file.seekg(10, std::ios::beg);
    uint32_t pixelDataOffset;
    file.read(reinterpret_cast<char*>(&pixelDataOffset), 4);



    //---Getting the step of encoding--------
    uint32_t step;
    file.seekg(-4, std::ios::end);
    file.read(reinterpret_cast<char*>(&step), 4);
    file.seekg(pixelDataOffset, std::ios::beg);

    //---Decoding---------------------------
    char byte;
    char c = 0;
    int bitCount = 0;
    while (file.read(&byte, 1)) {
        c = (c << 1) | (byte & 1); // read LSB
        bitCount++;
        if (bitCount == 8) { // collected 8 bits -> full character
            if (c == '#'){break;}
            message.push_back(c);
            c = 0;
            bitCount = 0;
        }
        file.seekg(2, std::ios::cur);
        file.seekg(step*3, std::ios::cur);
    }
    std::cout << message << std::endl;
}


auto png_24_32_lsb_alpha_decode(const std::filesystem::path& path) -> void{
    std::string output;

    std::ifstream file_read(path, std::ios::in | std::ios::binary);

    //The beginning
    file_read.seekg(8, std::ios::beg);//Skips the PNG signature

    uint32_t width;
    uint32_t height;
    uint8_t bitDepth;
    uint8_t colorType;
    uint32_t ihdr_len_be;
    file_read.read((char*)&ihdr_len_be, 4);     // IHDR chunk data length (should be 13)
    file_read.ignore(4);                        // IHDR chunk type
    file_read.read((char*)&width, 4);
    file_read.read((char*)&height, 4);
    file_read.read((char*)&bitDepth, 1);
    file_read.read((char*)&colorType, 1);

    auto trueColorformat = colorType == 2 ? 3 : colorType == 6 ? 4 : 0;

    file_read.ignore(7);

    width = swapEndian(width);
    height = swapEndian(height);

    char checkIfIDAT[4];
    file_read.read((char*)&checkIfIDAT, 4);
    while (!signatureVerification("IDAT", checkIfIDAT, 4)) {//Finding IDAT chunk
        byteShift(checkIfIDAT); //Shifts one byte to the left
        file_read.read(&checkIfIDAT[3], 1); //Reads one new byte to the end
    }

    // 1) step back so we can read the 4-byte length
    file_read.seekg(-8, std::ios::cur);

    // 2) read big-endian length
    uint32_t len_be;
    file_read.read(reinterpret_cast<char*>(&len_be), 4);

    file_read.ignore(4);//After we got back to read the length and read the 4-byte length we skip the IDAT signature

    uint32_t idatLen = swapEndian(len_be); //Idatlen in little endian

    // 4) read the compressed IDAT bytes
    std::vector<Byte> idatData(idatLen);
    file_read.read(reinterpret_cast<char*>(idatData.data()), idatLen);

    // 5) decompress into raw scanline data
    uLongf rawSize = (width * 4 + 1) * height;           // filter byte + 4 channels per pixel  Is in bytes
    std::vector<Byte> rawData(rawSize);
    uLongf destLen = rawSize;

    //---Getting the step of encoding--------
    uint32_t step;
    file_read.seekg(-4, std::ios::end);
    file_read.read(reinterpret_cast<char*>(&step), 4);



    if (uncompress(rawData.data(), &destLen,idatData.data(), idatData.size()) != Z_OK) {
        std::cerr << "IDAT inflation failed\n";
    }

    rawData.resize(destLen);

    char character = 0;
    auto j = trueColorformat;
    while (true) {
        for (int i = 0; i < 8; i++) {
            if (j % (width * trueColorformat +1) ==0) j+=trueColorformat;
            character = (character << 1) | (rawData[j] & 0x1); //Extracting LSB from Apla byte
            j+=trueColorformat*step;
        }
        if (character == '#') {break;}
        output+=character;
    }

    // 6) recompress it
    uLongf compBound = compressBound(rawData.size());
    std::vector<Byte> compData(compBound);
    if (compress(compData.data(), &compBound,
                 rawData.data(), rawData.size()) != 0) {
        std::cerr << "IDAT deflation failed\n";
    }
    compData.resize(compBound);

    file_read.close();


    std::cout << output;
}

char getLastChar(std::vector<bool> bytes) {
    char c = 0;
    for (int i = bytes.size()-8; i < bytes.size(); i++) {
        c = (c << 1) | bytes[i];
    }
    std::cout << c;
    return c;
}

void gif_palette_decode(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::in | std::ios::binary);

    //Preparing the bitstream of our message
    auto messageInBits = std::vector<bool>();

    int charCounter = 0;
    auto decode = [&messageInBits, &file, &charCounter](int tableSize)-> bool {
        uint8_t buff;
        for (int i = 0; i < tableSize; i++) {
            file.read((char*)&buff, 1);
            messageInBits.push_back(buff & 0x1);
            charCounter++;

            if (charCounter == 8) {
                if (getLastChar(messageInBits) == '#') {return true;}
                charCounter = 0;
            }
        }
        return false;
    };

    file.seekg(10);//Skip signature and a part of logical screen descriptor
    uint8_t packedFields;
    file.read(reinterpret_cast<char*>(&packedFields), 1);
    file.seekg(2, std::ios::cur);

    if (packedFields & 0b10000000) {//Check if our gif has a global color table
        auto tableSize =3* int(std::pow(2, (packedFields & 0b00000111)+1));
        if (decode(tableSize)) return;//decode data
    }

    uint8_t byte = 0;
    while (true) {
        file.read(reinterpret_cast<char*>(&byte), 1);
        if (byte == 0x3B) break;//If we meet the tail, break from the loop

        if (byte == 0x21) {//It means some auxiliary extensions
            file.seekg(1, std::ios::cur);//Skip the precise signature of the extension
            while (true) {
                uint8_t len;
                file.read(reinterpret_cast<char*>(&len),1);
                if (len == 0) break;
                file.ignore(len);
            }
            continue;
        }

        //Getting local packed fields
        file.seekg(8, std::ios::cur);
        uint8_t localPackedFields;
        file.read(reinterpret_cast<char*>(&localPackedFields), 1);

        //If there is a local color table, we decode info from it
        if (localPackedFields & 0b10000000) {
            auto tableSize =3* int(std::pow(2, (localPackedFields & 0b00000111)+1));
            if (decode(tableSize)) break;
        }

        //skip image data
        file.ignore(1);
        while (true) {
            uint8_t len;
            file.read(reinterpret_cast<char*>(&len),1);
            if (!file || len == 0) break;
            file.ignore(len);
        }
    }

    file.close();
}