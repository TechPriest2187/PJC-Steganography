#pragma once
#include <cmath>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <zlib.h>


std::vector<int> stringToBitVector(const std::string& str) {
    std::vector<int> bitVector;
    for (uint8_t c : str) {
        for (int i = 7; i >= 0; --i) {
            bitVector.push_back((c >> i) & 1);
        }
    }
    return bitVector;
}


void bmp_24_32_lbs_encode(const std::filesystem::path& path, const std::string& message) {
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);

    //---Data preparation and data receiving--------------------------
    auto messageBits = stringToBitVector(message);

    // Reads the 4-byte pixel-data offset at file position 10:
    file.seekg(10, std::ios::beg);
    uint32_t pixelDataOffset;
    file.read(reinterpret_cast<char*>(&pixelDataOffset), 4);

    uint32_t width, height;
    file.ignore(4);
    file.read(reinterpret_cast<char*>(&width), 4); //Get the width
    file.read(reinterpret_cast<char*>(&height), 4); //And height

    auto const step =static_cast<int>((width * height) / messageBits.size());

    //---Encoding phase------------------------------------------
    file.seekp(pixelDataOffset, std::ios::beg);

    char byte;
    for (size_t i = 0; i < messageBits.size();i++) {
        file.read(&byte, 1); //Reads the byte

        // Modify LSB of color byte
        byte = (byte & 0xFE)       // clear LSB
             | (messageBits[i] & 1);

        file.seekp(-1, std::ios::cur);
        file.write(&byte, 1);
        file.seekp(2, std::ios::cur);

        file.seekp(step*3, std::ios::cur);
    }

    //Encoding the step into an additional META chunk
    file.seekp(0, std::ios::end);
    file.write(reinterpret_cast<const char*>(&step), 4);

    std::cout << "'" << message << "'" << " was successfully encoded." << std::endl;
}



bool signatureVerification(std::string actualSig, char givenSig[], int length) {
    for (int i = 0; i < length; i++) {
        if (actualSig[i] != givenSig[i]) {return false;}
    }
    return true;
}

void byteShift(char block[4]) {
    for (int i = 0; i < 3; i++) {
        block[i] = block[i+1];
    }
}

uint32_t swapEndian(uint32_t num) {
    return ((num >> 24) & 0x000000FF) |
           ((num >> 8) & 0x0000FF00) |
           ((num << 8) & 0x00FF0000) |
           ((num << 24) & 0xFF000000);
}

void png_24_32_lsb_alpha_encode(const std::string& message, const std::filesystem::path& path) {
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);


    auto messageInBits = stringToBitVector(message);

    //The beginning
    file.seekg(8, std::ios::beg);//Skips the PNG signature

    uint32_t width;
    uint32_t height;
    uint8_t colorType;
    uint8_t bitDepth;
    file.seekg(8, std::ios::cur);         // IHDR chunk type and data length
    file.read((char*)&width, 4);
    file.read((char*)&height, 4);
    file.read((char*)&bitDepth, 1);
    file.read((char*)&colorType, 1);


    auto trueColorformat = colorType == 2 ? 3 : colorType == 6 ? 4 : 0;
    if (trueColorformat == 0) {std::cout << "Error: Not a true-color image"; return;}

    file.ignore(7);

    width = swapEndian(width);
    height = swapEndian(height);

    auto const step =static_cast<int>((width * height) / messageInBits.size());

    char checkIfIDAT[4];
    file.read((char*)&checkIfIDAT, 4);
    while (!signatureVerification("IDAT", checkIfIDAT, 4)) {//Finding IDAT chunk
        byteShift(checkIfIDAT); //Shifts one byte to the left
        file.read(&checkIfIDAT[3], 1); //Reads one new byte to the end
    }

    std::streampos dataPos = file.tellg();

    // 1) step back so we can read the 4-byte length
    file.seekg(-8, std::ios::cur);

    // 2) read big-endian length
    uint32_t len_be;
    file.read(reinterpret_cast<char*>(&len_be), 4);

    file.ignore(4);//After we got back to read the length and read the 4-byte length we skip the IDAT signature

    uint32_t idatLen = swapEndian(len_be); //Idatlen in little endian

    // 4) read the compressed IDAT bytes
    std::vector<Byte> idatData(idatLen);
    file.read(reinterpret_cast<char*>(idatData.data()), idatLen);

    // 5) decompress into raw scanline data
    uLongf rawSize = (width * 4 + 1) * height;           // filter byte + 4 channels per pixel  Is in bytes
    std::vector<Byte> rawData(rawSize);
    uLongf destLen = rawSize;

    if (uncompress(rawData.data(), &destLen,idatData.data(), idatData.size()) != Z_OK) {
        std::cerr << "IDAT inflation failed\n";
        return;
    }

    rawData.resize(destLen);

    auto j = trueColorformat;
    for (int i = 0; i < messageInBits.size(); i++) { //Encoding the data
        if (j % (width * trueColorformat +1) ==0) j+=trueColorformat;
        rawData[j] = (rawData[j] & 0xFE) | (messageInBits[i] & 1); //Alpha encoding
        j+=trueColorformat*step;
    }

    // 6) recompress it
    uLongf compBound = compressBound(rawData.size());
    std::vector<Byte> compData(compBound);
    if (compress(compData.data(), &compBound,
                 rawData.data(), rawData.size()) != Z_OK) {
        std::cerr << "IDAT deflation failed\n";
        return;
    }
    compData.resize(compBound);

    // overwrite the old IDAT payload
    file.seekp(dataPos, std::ios::beg);
    file.write(reinterpret_cast<char*>(compData.data()), compData.size());


    // --- recompute CRC over "IDAT" + compData ---
    const char idatType[4] = {'I','D','A','T'};
    uLong crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, reinterpret_cast<const Byte*>(idatType), 4);
    crc = crc32(crc, compData.data(), compData.size());

    // manual 4-byte swap to big-endian
    const uint32_t raw_crc = static_cast<uint32_t>(crc);
    const uint32_t crc_be = swapEndian(raw_crc);

    file.write(reinterpret_cast<const char*>(&crc_be), 4);

    //Encoding the step into an additional META chunk
    file.seekp(0, std::ios::end);
    file.write(reinterpret_cast<const char*>(&step), 4);

    file.close();

    std::cout << "'" << message << "'" << " was successfully encoded." << std::endl;
}

//------------------------------------||GIF||-----------------------------------------

void gif_palette_encode(const std::string& message, const std::filesystem::path& path) {
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);

    //Preparing the bitstream of our message
    auto messageInBits = stringToBitVector(message);

    int bitPos = 0;
    auto encode = [&bitPos, &messageInBits, &file](int tableSize)-> bool {
        uint8_t buff;
        for (int i = 0; i < tableSize && bitPos < messageInBits.size(); i++) {
            auto pos = file.tellg();
            file.read((char*)&buff, 1);
            buff = (buff & 0b11111110) | (messageInBits[bitPos++]);
            file.seekp(pos);
            file.write(reinterpret_cast<char*>(&buff), 1);

            if (bitPos+1 == messageInBits.size()) {return true;}
        }
        return false;
    };



    file.seekg(10);//Skip signature and a part of logical screen descriptor
    uint8_t packedFields;
    file.read(reinterpret_cast<char*>(&packedFields), 1);
    file.seekg(2, std::ios::cur);

    if (packedFields & 0b10000000) {//Check if our gif has a global color table
        auto tableSize =3* int(std::pow(2, (packedFields & 0b00000111)+1));
        if (encode(tableSize)) {
            std::cout << "'" << message << "'" << " was successfully encoded." << std::endl;
            return;
        }//Encode data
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

        //If there is a local color table, we encode info in it
        if (localPackedFields & 0b10000000) {
            auto tableSize =3* int(std::pow(2, (localPackedFields & 0b00000111)+1));
            if (encode(tableSize)) {
                std::cout << "'" << message << "'" << " was successfully encoded." << std::endl;
                break;
            }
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