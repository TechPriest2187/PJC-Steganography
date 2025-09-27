#include <iostream>
#include <fstream>
#include <filesystem>
#include <C:\Users\Nazar\CLionProjects\PJC\I.h>
#include <map>
#include <regex>

#include "E.h"
#include "D.h"
#include "C.h"
#include "I.h"




auto main(int argс, char* args[]) -> int
{
    auto argv = std::vector<std::string>(args, args+argс);

    // for (int i = 0; i < argv.size(); i++) {
    //     std::cout << argv[i] << std::endl;
    // }

    if (argv[1] == "-i") {
        if (argс > 3){ std::cout << "Error: Too many arguments\n"; return 0;}

        if (regex_search(argv[2], std::regex(R"(\.bmp$)", std::regex_constants::icase)) && verifyBMP(argv[2], "")) {
            bmp_info(argv[2]);
        }else if (regex_search(argv[2], std::regex(R"(\.png$)", std::regex_constants::icase)) && verifyPNG(argv[2], "")) {
            png_info(argv[2]);
        }else if (regex_search(argv[2], std::regex(R"(\.gif$)", std::regex_constants::icase)) && verifyGIF(argv[2], "")) {
            gif_info(argv[2]);
        }else {
            std::cerr << "Error: Given file type unsupported\n";
        }
    }else if (argv[1] == "-e") {
        if (argс > 4){ std::cout << "Error: Too many arguments\n"; return 0;}

        if (regex_search(argv[2], std::regex(R"(\.bmp$)", std::regex_constants::icase)) && verifyBMP(argv[2], argv[3])) {
            bmp_24_32_lbs_encode(argv[2], argv[3]);
        }else if (regex_search(argv[2], std::regex(R"(\.png$)", std::regex_constants::icase)) && verifyPNG(argv[2], argv[3])) {
            png_24_32_lsb_alpha_encode(argv[3], argv[2]);
        }else if (regex_search(argv[2], std::regex(R"(\.gif$)", std::regex_constants::icase)) && verifyGIF(argv[2], argv[3])) {
            gif_palette_encode(argv[3], argv[2]);
        }else {
            std::cerr << "Error: Given file type unsupported\n";
        }
    }
    else if (argv[1] == "-d") {
        if (argс > 3){ std::cout << "Error: Too many arguments\n"; return 0;}

        if (regex_search(argv[2], std::regex(R"(\.bmp$)", std::regex_constants::icase)) && verifyBMP(argv[2], "")) {
            bmp_24_32_lsb_decode(argv[2]);
        }else if (regex_search(argv[2], std::regex(R"(\.png$)", std::regex_constants::icase)) && verifyPNG(argv[2], "")) {
            png_24_32_lsb_alpha_decode(argv[2]);
        }else if (regex_search(argv[2], std::regex(R"(\.gif$)", std::regex_constants::icase)) && verifyGIF(argv[2], "")) {
            gif_palette_decode(argv[2]);
        }else {
            std::cerr << "Error: Given file type unsupported\n";
        }
    }else if (argv[1] == "-c") {

        if (argс > 4){ std::cout << "Error: Too many arguments\n"; return 0;}

        if (regex_search(argv[2], std::regex(R"(\.bmp$)", std::regex_constants::icase)) && verifyBMP(argv[2], argv[3])) {
            std::cout << "File valid";
        }else if (regex_search(argv[2], std::regex(R"(\.png$)", std::regex_constants::icase)) && verifyPNG(argv[2], argv[3])) {
            std::cout << "File valid";
        }else if (regex_search(argv[2], std::regex(R"(\.gif$)", std::regex_constants::icase)) && verifyGIF(argv[2], argv[3])){
            std::cout << "File valid";
        }else {
            std::cerr << "Error: Given file type unsupported\n";
        }

    }else if (argv[1].empty() || argv[1] == "-h") {
        if (argс > 2){ std::cout << "Error: Too many arguments\n"; return 0;}

        std::cout << "tutorial";
    }else {
        std::cout << "Wrong first input parameter. Choose among those:\n -i \n -e \n -d \n -c \n -h";
    }
}
