	#include <stdio.h>
	#include <stdlib.h> // malloc and clearing screen
	#include <png.h>
	#include <string.h>
	#include<windows.h> // for sleep

	#define FRAMES 3285
	#define RESOLUTION 10800
	#define SCREEN_X 120
	#define SCREEN_Y 90

	/*
	notes:

	aspect ratio of the video is 4:3. In order to roughly translate this, since characters are around 2x taller than they are wide, the resolution of the canvas will
		be 120 characters by 45 (90/2). 

	reqires downloading libpng and visual studio

	MUST be ran from x64 Native Tools Command Prompt for VS 2022, unless you are able to set up libpng with a different compiler or downloaded a different version that
		requires something other than a x64 terminal

	run with: cl .\Main.c /MD /I"C:\vcpkg\installed\x64-windows\include" /link /LIBPATH:"C:\vcpkg\installed\x64-windows\lib" libpng16.lib zlib.lib && Main.exe 
		ps. It took me about 3 hours of wondering why the code kept exiting to figure out that i need to put the /MD there
	*/

	HANDLE hConsole; // cursor related stuff i stole from the internet just know that this and things that use it help stop flickering

	int main() {
		// http://www.libpng.org/pub/png/libpng-manual.txt
		char file[30];
		static char final_video[FRAMES][RESOLUTION]; // too large to fit in a normal char array so had to be made static

		char* gradient = " .:-=+*#%@@"; // doubled up the last character since the video doesnt technicall seem to hit a brightness of 255 at any point but I still want it to appear
		int gradient_size = 11;

		for (int f = 1; f < FRAMES; f++) {
			sprintf(file, "frames\\frame_%04d.png", f);

			FILE *fp = fopen(file, "rb");

			png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);

			png_infop info_ptr = png_create_info_struct(png_ptr);

			// disclaimer: There is a lot of error catching that I am skipping here because i am too cool for that (but it should really be there i'm just too lazy)

			png_init_io(png_ptr, fp); // allows me to start reading the images
			png_read_info(png_ptr, info_ptr);

			png_uint_32 width, height;
			int bit_depth, color_type;
			png_get_IHDR(png_ptr, info_ptr,
				&width,
				&height,
				&bit_depth,
				&color_type,
				NULL, // interlace type
				NULL, // compression type
				NULL  // filter method
			);

			png_set_rgb_to_gray(png_ptr, 1, -1, -1);

			png_bytep row_buffer = (png_bytep)malloc(SCREEN_X); // basically just to store each line of pixels (only set to SCREEN_X because in grayscale 1px = 1Byte)

			char frame_with_characters[RESOLUTION];

			int char_index = 0;
			for (int y = 0; y < height; y++) {
				png_read_row(png_ptr, row_buffer, NULL); // row of pixel brightness values since I converted the images to grayscale

				if (y % 2 == 0) { // make it not look stretched since characters are longer than they are wide
					for (int x = 0; x < width; x++) {
						unsigned char pixel_brightness = row_buffer[x];

	 					int index = (pixel_brightness * (gradient_size - 1)) / 255; // to find the appropriate character for specific brightness
	 					frame_with_characters[char_index] = gradient[index];

						char_index++;
					}
					frame_with_characters[char_index] = '\n';
					char_index++;
				}
			}

			frame_with_characters[char_index] = '\0';
			strcpy(final_video[f], frame_with_characters);

			// stuff to clear memory or something idk i just stole it off the docs
			free(row_buffer);

			fclose(fp);
			png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		}

		// :)
		hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency); // tps 

		LONGLONG TARGET_FRAME_TICKS = frequency.QuadPart / 15.0;

		LARGE_INTEGER next_frame_time;
		QueryPerformanceCounter(&next_frame_time);

		for (int f = 1; f < FRAMES; f++) {
			printf("%s", final_video[f]);
			COORD pos = {0, 0};
			SetConsoleCursorPosition(hConsole, pos);

			LARGE_INTEGER current_time;
	        QueryPerformanceCounter(&current_time);

	        LONGLONG time_to_wait_ticks = next_frame_time.QuadPart - current_time.QuadPart;

	        if (time_to_wait_ticks > 0) {
	            DWORD sleep_ms = (DWORD)((double)time_to_wait_ticks * 1000.0 / frequency.QuadPart);
	            if (sleep_ms > 0) {
	                Sleep(sleep_ms);
	            }
	        }

	        next_frame_time.QuadPart += TARGET_FRAME_TICKS; // 1 frame is always exactly 1 15th of a second
		}
	}