#pragma once;

#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <zlib.h>
#include <cstring>
#include "E.h"


bool verifyBMP(const std::string& path, const std::string& message) {
    bool isvalid = true;
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        std::cerr << "Error: cannot open file.\n";
        isvalid = false;
    }

    //Checking the signature
    char sig[2];
    file.read(reinterpret_cast<char*>(&sig), 2);
    if (!signatureVerification("BM", sig, 2)) {
        std::cerr << "Error: Signature not \"BM\", not a BMP file\n";
        isvalid=false;
    }

    //Getting pixel data offset
    file.seekg(8, std::ios::cur);
    uint32_t dataOffset = 0;
    file.read(reinterpret_cast<char*>(&dataOffset), 4);


    //Checking in the message fits
    file.seekg(4, std::ios::cur);//Skipping everything till width and height
    uint32_t width;
    uint32_t height;
    file.read(reinterpret_cast<char*>(&width), 4);
    file.read(reinterpret_cast<char*>(&height), 4);
    if (message.size() * 8 > width * height) {std::cerr << "Error: message is too long.\n";isvalid=false;}

    //Checking bit-depth
    file.seekg(2, std::ios::cur);
    uint16_t bitDepth;
    file.read(reinterpret_cast<char*>(&bitDepth), 2);
    if (!(bitDepth == 24) && !(bitDepth == 32)) {std::cerr << "Error: BMP bitdepth not supported.\n";isvalid=false;}

    //Checking for the absence of compression
    uint32_t compression;
    file.read(reinterpret_cast<char*>(&compression), 4);
    if (compression != 0 && compression != 3) {std::cerr << "Error: BMP compression not supported.\n";isvalid=false;}

    // All checks passed
    return isvalid;
}


//PNG check------------------------------------------------------------------




bool verifyPNG(const std::string& path, const std::string& message) {
    bool isvalid = true;
    static const uint8_t PNG_SIG[8] = {137,80,78,71,13,10,26,10};
    std::ifstream file(path, std::ios::binary);

    if (!file) {
        std::cerr << "Error: cannot open file.\n";
        isvalid = false;
    }

    uint8_t sig[8];
    file.read(reinterpret_cast<char*>(sig), 8);
    if (file.gcount() != 8 || std::memcmp(sig, PNG_SIG, 8) != 0) {
        std::cerr << "Error: bad PNG signature.\n";
        isvalid = false;
    }

    file.seekg(8, std::ios::cur);//Skipping IHDR signature and chunk length
    uint32_t width;
    uint32_t height;
    uint8_t bitDepth;
    uint8_t colorType;

    file.read((char*)&width, 4);
    file.read((char*)&height, 4);
    file.read((char*)&bitDepth, 1);
    if (bitDepth != 8) {std::cerr << "Error: Wrong bitdepth\n";isvalid = false;} //Return if unsuported bitDepth
    file.read((char*)&colorType, 1);
    if (colorType != 2 && colorType != 6) {std::cerr << "Error: Not a true-color image\n";isvalid = false;}

    file.ignore(7);

    width = swapEndian(width);
    height = swapEndian(height);

    //Checking if the message fits
    if (message.size()*8 > width * height) {std::cerr << "Error: message is too large for this image\n";isvalid = false;}

    //Checking if there is imagedata
    char checkIfIDAT[4];
    bool idatFound = false;
    int idatLength = 0;
    file.read((char*)&checkIfIDAT, 4);
    while (file) {//Finding IDAT chunk
        if (signatureVerification("IDAT", checkIfIDAT, 4)) {
            idatFound = true;
            file.seekg(-8, std::ios::cur);
            file.read((char*)&idatLength, 4);
            idatLength = swapEndian(idatLength);
            if (idatLength == 0) {std::cerr << "Error: IDAT is not valid.\n";isvalid = false;break;}
            file.seekg(4+idatLength, std::ios::cur);
            break;
        }
        byteShift(checkIfIDAT); //Shifts one byte to the left
        file.read(&checkIfIDAT[3], 1); //Reads one new byte to the end
    }
    if (!idatFound) {std::cerr << "Error: IDAT not found.\n";isvalid = false;}

    //Checking if there is IEND chunk
    char checkIfIEND[4];
    bool iendFound = false;
    file.read((char*)&checkIfIEND, 4);
    while (file) {
        if (signatureVerification("IEND", checkIfIEND, 4)) {iendFound = true;break;}
        byteShift(checkIfIEND);
        file.read(&checkIfIEND[3], 1);
    }
    if (!iendFound) {std::cerr << "Error: IEND not found.\n";isvalid = false;}

    return isvalid;
}


//-------------------------||GIF||---------------------------------



bool verifyGIF(const std::string& path, const std::string& message) {
    bool isvalid = true;

    auto read = [&isvalid](std::ifstream& file, auto target, int length) {
        if (!file.read(reinterpret_cast<char*>(target), length)) {
            std::cerr << "Error: cannot read from file.\n";isvalid = false;
        }
    };

    std::ifstream file(path, std::ios::binary);

    if (!file) {
        std::cerr << "Error: cannot open file.\n";
        isvalid = false;
    }

    //Checking the signature
    char gifSig[6];
    read(file, gifSig, 6);
    if (!signatureVerification("GIF87a", gifSig, 6) && !signatureVerification("GIF89a", gifSig, 6)) {
        std::cerr << "Error: bad GIF signature.\n";isvalid = false;
        isvalid = false;
    }

    //Cheking if color tables are and counting their capacity
    int colorTablesLength = 0;
    file.seekg(4, std::ios::cur);
    uint8_t packedFields = 0;
    read(file, &packedFields, 1);
    if (packedFields & 0b10000000) {//Check if our gif has a global color table
        colorTablesLength +=3* int(std::pow(2, (packedFields & 0b00000111)+1));
    }

    uint8_t byte = 0;
    while (true) {
        read(file, &byte, 1);
        if (byte == 0x3B) break;//If we meet the tail, break from the loop

        if (byte == 0x21) {//It means some auxiliary extensions
            file.seekg(1, std::ios::cur);//Skip the precise signature of the extension
            while (true) {
                uint8_t len;
                read(file, &len, 1);
                if (len == 0) break;
                file.ignore(len);
            }
            continue;
        }

        //Getting local packed fields
        file.seekg(8, std::ios::cur);
        uint8_t localPackedFields;
        read(file, &localPackedFields, 1);

        //If there is a local color table, we encode info in it
        if (localPackedFields & 0b10000000) {
            colorTablesLength += 3* int(std::pow(2, (localPackedFields & 0b00000111)+1));
        }

        //skip image data
        file.ignore(1);
        while (true) {
            uint8_t len;
            read(file, &len, 1);
            if (!file || len == 0) break;
            file.ignore(len);
        }
    }

    if (colorTablesLength < message.size()*8) {
        std::cerr << "Error: message too long.\n";isvalid = false;
    }

    return isvalid;
}