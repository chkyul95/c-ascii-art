#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
	unsigned char *image;
	int width;
	int height;
	int channels;
} Image;

constexpr char ASCII_CHARS[] = "@#S%?*+;:,.";
constexpr int ASCII_CHARS_COUNT = sizeof(ASCII_CHARS) - 1;

Image* ResizeImage(Image* image, int new_width) {
	double ratio = (double)image->height / (double)image->width / 1.65;
	int new_height = (int)((double)new_width * ratio);
	
	Image *resized_image = malloc(sizeof(Image));
	if (!resized_image) return nullptr;
	
	resized_image->image = malloc(new_width * new_height * image->channels);
	if (!resized_image->image) {
		free(resized_image);
		return nullptr;
	}
	
	stbir_pixel_layout layout;
	if (image->channels == 3) {
		layout = STBIR_RGB;
	} else if (image->channels == 4) {
		layout = STBIR_RGBA;
	} else {
		layout = STBIR_1CHANNEL;
	}
	
	stbir_resize_uint8_linear(
		image->image, image->width, image->height, 0,
		resized_image->image, new_width, new_height, 0,
		layout
	);
	
	resized_image->width = new_width;
	resized_image->height = new_height;
	resized_image->channels = image->channels;
	
	return resized_image;
}

int Grayify(Image *image, int *luminance_data, int arraySize) {
	if (arraySize < image->width * image->height) return 1;
	
	int arr_idx = 0;
	
	for (int y = 0; y < image->height; ++y) {
		for (int x = 0; x < image->width; ++x) {
			int idx = (y * image->width + x) * image->channels;
			int L;
			if (image->channels >= 3) {
				L = (int)((double)image->image[idx] * 0.299 + (double)image->image[idx+1] * 0.587 + (double)image->image[idx+2] * 0.114);
			} else {
				L = image->image[idx];
			}
			luminance_data[arr_idx++] = L;
		}
	}
	
	return 0;
}

int PixelsToAscii(int *pixels, char* characters, int pixelsSize, int strSize) {
	if (strSize < pixelsSize) return 1;
	
	for (int i = 0; i < pixelsSize; ++i) {
		int char_idx = (int)((double)pixels[i] / 256.0 * ASCII_CHARS_COUNT);
		if (char_idx >= ASCII_CHARS_COUNT) char_idx = ASCII_CHARS_COUNT - 1;
		*characters++ = ASCII_CHARS[char_idx];
	}
	
	return 0;
}

int GenerateAscii(Image *image, int new_width) {
	Image *resized_image = ResizeImage(image, new_width);
	if (resized_image == nullptr) return 1;
	int total_pixels = resized_image->width * resized_image->height;
	int *gray = malloc(total_pixels * sizeof(int));
	if (!gray) {
		free(resized_image->image);
		free(resized_image);
		return 1;
	}
	if (Grayify(resized_image, gray, total_pixels) != 0) return 1;
	
	char *new_image_data = malloc(total_pixels + 1);
	if (!new_image_data) {
		free(gray);
		free(resized_image->image);
		free(resized_image);
		return 1;
	}
	
	PixelsToAscii(gray, new_image_data, total_pixels, total_pixels + 1);
	
	char *ascii_image = malloc(total_pixels + resized_image->height + 1);
	if (!ascii_image) {
		free(gray);
		free(new_image_data);
		free(resized_image->image);
		free(resized_image);
		return 1;
	}
	
	int idx = 0;
	for (int i = 0; i < total_pixels; ++i) {
		ascii_image[idx++] = new_image_data[i];
		if ((idx + 1) % resized_image->width == 0) {
			ascii_image[idx++] = '\n';
		}
	}
	ascii_image[idx] = '\0';
	
	printf("%s\n", ascii_image);
	
	free(resized_image->image);
	free(resized_image);
	free(ascii_image);
	free(new_image_data);
	free(gray);
	return 0;
}

int main() {
	int width, height, channels;
	
	Image image;
	image.image = stbi_load("image.jpg", &image.width, &image.height, &image.channels, 0);
	
	if (!image.image) {
		printf("Cannot load image.\n");
		return 1;
	}
	
	GenerateAscii(&image, 100);
	
	stbi_image_free(image.image);
	image.image = nullptr;
	
	return 0;
}
