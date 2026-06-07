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

const char ASCII_CHARS[] = "@#S%?*+;:,.";

Image* ResizeImage(Image* image, int new_width) {
	double ratio = (double)image->height / (double)image->width / 1.65;
	int new_height = (int)((double)new_width * ratio);
	
	Image resized_image;
	
	resized_image.image = malloc(new_width * new_height * image->channels);
	if (!resized_image.image) {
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
		resized_image.image, new_width, new_height, 0,
		layout
	);
	
	stbi_image_free(image->image);
	image->image = nullptr;
	
	resized_image.width = new_width;
	resized_image.height = new_height;
	resized_image.channels = image->channels;
	
	return &resized_image;
}

int Grayify(Image *image, int *luminance_data, int arraySize) {
	if (arraySize < image->width * image->height) return 1;
	
	int arr_idx = 0;
	
	for (int y = 0; y < image->height; ++y) {
		for (int x = 0; x < image->width; ++x) {
			int idx = (y * image->width + x) * image->channels;
			int L = (int)((double)image->image[idx] * 0.299 + (double)image->image[idx+1] * 0.587 + (double)image->image[idx+2] * 0.114);
			luminance_data[arr_idx++] = L;
		}
	}
	
	return 0;
}

int PixelsToAscii(int *pixels, char* characters, int pixelsSize, int strSize) {
	if (strSize < pixelsSize) return 1;
	
	for (int i = 0; i < pixelsSize; ++i) {
		int pixel = pixels[i];
		*characters++ = ASCII_CHARS[pixel / 25];
	}
	
	return 0;
}

int GenerateAscii(Image *image, int new_width) {
	Image resized_image = ResizeImage(image, new_width);
	if (resized_image == nullptr) return 1;
	int grayified_size = resized_image.width * resized_image.height;
	int *grayified = malloc(grayified_size * sizeof(int));
	if (!grayified) return 1;
	if (Grayify(image, grayified, grayified_size) != 0) return 1;
	
	char *new_image_data = malloc(grayified_size + 1);
	if (!new_image_data) return 1;
	
	PixelsToAscii(grayified, new_image_data, grayified_size, grayified_size + 1);
	
	char *ascii_image = malloc(grayified_size + resized_image.height + 1);
	if (!ascii_image) return 1;
	
	int idx = 0;
	for (int i = 0; i < grayified_size; ++i) {
		ascii_image[idx++] = new_image_data[i];
		if (idx % width == width - 1) {
			ascii_image[idx++] = '\n';
		}
	}
	
	printf("%s\n", ascii_image);
	
	free(ascii_image);
	free(new_image_data);
	free(grayified);
	return 0;
}

int main() {
	int width, height, channels;
	
	Image* image;
	image.image = stbi_load("image.jpg", &image.width, &image.height, &image.channels, 0);
	
	if (!image->image) {
		printf("Cannot load image.\n");
		return 1;
	}
	
	stbi_image_free(img);
	img = nullptr;
	
	return 0;
}
