# PJC-Steganography
A course project, regarding image steganography.
The functionality of this project pans over info encoding im 24/32-bit PNG/BMP and 87a/89a GIF files
The interface is console-based with flags, such as:
-i Gives general info about an image file
-c Expects 2 parameters: an imane and a text. Checks if the file is corrupted and in the message fits in the file
-e Expects 2 parameters: a file and a text, encodes the message in the file
-d Expects 2 parameters: a file and a text, decodes the text from the file
