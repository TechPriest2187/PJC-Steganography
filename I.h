#pragma once
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>



auto bmp_info(const std::filesystem::path& path)-> void {

        //Creating a binary stream of the file
        std::ifstream file(path, std::ios::binary);

        //Setting the reading cursor to the 18th position from the beginning of binary stream, this is where the info about height and width is stored due to the specification
        file.seekg(18, std::ios::beg);

        //Creating variables for width and height. Int_32 is a signed integer containing only 4 bytes(Specification assumes 4 bytes for width and height)
        int32_t width = 0;
        int32_t height = 0;

        file.read(reinterpret_cast<char*>(&width), 4);
        file.read(reinterpret_cast<char*>(&height), 4);

        const auto fileTime = std::filesystem::last_write_time(path);
        const auto systemTime = std::chrono::clock_cast<std::chrono::system_clock>(fileTime);
        const auto time = std::chrono::system_clock::to_time_t(systemTime);
        const std::tm* local_time = std::localtime(&time);

        file.close();

        std::cout << "Width: " << width << " " << "\nHeight: " << height<< "\nMemory usage: " << file_size(path) << "\nLast modification time: "<< std::asctime(local_time) << std::endl;
}


auto png_info(const std::filesystem::path& path)-> void {

        //Creating a binary stream of the file
        std::ifstream file(path, std::ios::binary);

        //Setting the reading cursor to the 18th position from the beginning of binary stream, this is where the info about height and width is stored due to the specification
        file.seekg(16, std::ios::beg);

        //Creating variables for width and height. Int_32 is a signed integer containing only 4 bytes(Specification assumes 4 bytes for width and height)
        uint32_t width = 0;
        uint32_t height = 0;

        file.read(reinterpret_cast<char*>(&width), 4);
        file.read(reinterpret_cast<char*>(&height), 4);

        if (std::endian::native != std::endian::big) { // Checks if system's endianness is not big. Because if it is, we don't have to swap bytes, if it is - we have to
                width = std::byteswap(width); //Byteswapping because of .png's big-endinness format, so converts big-endian to little-endian
                height = std::byteswap(height); //Byteswapping because of .png's big-endinness format, so converts big-endian to little-endian
        }


        const auto fileTime = std::filesystem::last_write_time(path);
        const auto systemTime = std::chrono::clock_cast<std::chrono::system_clock>(fileTime);
        const auto time = std::chrono::system_clock::to_time_t(systemTime);
        const std::tm* local_time = std::localtime(&time);

        file.close();

        std::cout << "Width: " << width << " " << "\nHeight: " << height<< "\nMemory usage: " << file_size(path) << "\nLast modification time: "<< std::asctime(local_time) << std::endl;
}

auto gif_info(const std::filesystem::path& path)-> void {
        std::ifstream file(path, std::ios::binary);

        file.seekg(6, std::ios::beg);

        uint32_t width = 0;
        uint32_t height = 0;

        file.read(reinterpret_cast<char*>(&width), 2);
        file.read(reinterpret_cast<char*>(&height), 2);

        const auto fileTime = std::filesystem::last_write_time(path);
        const auto systemTime = std::chrono::clock_cast<std::chrono::system_clock>(fileTime);
        const auto time = std::chrono::system_clock::to_time_t(systemTime);
        const std::tm* local_time = std::localtime(&time);

        file.close();

        std::cout << "Width: " << width << " " << "\nHeight: " << height<< "\nMemory usage: " << file_size(path) << "\nLast modification time: "<< std::asctime(local_time) << std::endl;
}